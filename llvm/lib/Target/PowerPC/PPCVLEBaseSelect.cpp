//===-- PPCVLEBaseSelect.cpp - Choose base registers for VLE --------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// The 16-bit VLE loads and stores se_lbz, se_lhz, se_lwz, se_stb, se_sth and
// se_stw take an SD4 displacement: 0-15 units of the access size, so 0-15,
// 0-30 or 0-60 bytes (VLE Programming Environments Manual, Rev. 0, "VLEPEM"
// below, Table A-1 and the se_ instruction pages in ch. 3). Instruction
// selection splits a constant address into lis of its high half and a 16-bit
// displacement, so a peripheral register at 0xFFEC4000 is read with
// e_lwz rD,16384(rB), rB = 0xFFEC0000, which no 16-bit form encodes, and two
// lis of the same value (65516 and -20) can coexist.
//
// This pass runs on SSA form before register allocation and before
// PPCVLEPrepare. It groups the D-form loads and stores by the root of their
// base address: all constant addresses of the function form one group, and
// bases computed by adding constants to the same register form another. Then:
//  1. An access whose displacement leaves the SD4 range moves to another base
//     of its group whose definition dominates it and whose value brings the
//     displacement into range.
//  2. New bases base+D are built where they pay off: D brings the most
//     accesses into the SD4 range, and the two bytes each saves must exceed
//     the instruction or two that build the base.
//  3. The accesses of a constant base move to another constant base that
//     dominates them when that leaves the first base without uses, so each
//     peripheral base is built once.
// The accesses become 16-bit only in PPCVLESizeReduction, after register
// allocation, and only if their registers end up in r0-r7 or r24-r31. This
// pass only pays off when that pass runs, so -ppc-vle-size-reduction=false
// disables it too.
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/PPCMCTargetDesc.h"
#include "PPC.h"
#include "PPCInstrInfo.h"
#include "PPCSubtarget.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/DenseSet.h"
#include "llvm/ADT/MapVector.h"
#include "llvm/ADT/PostOrderIterator.h"
#include "llvm/ADT/SmallPtrSet.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/ADT/Statistic.h"
#include "llvm/CodeGen/MachineDominators.h"
#include "llvm/CodeGen/MachineFunctionPass.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/CodeGen/MachineLoopInfo.h"
#include "llvm/CodeGen/MachineRegisterInfo.h"
#include "llvm/InitializePasses.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/Debug.h"
#include "llvm/Support/MathExtras.h"

using namespace llvm;

#define DEBUG_TYPE "ppc-vle-base-select"

STATISTIC(NumReused, "Number of VLE accesses moved to an existing base");
STATISTIC(NumRebased, "Number of VLE accesses moved to a new base");
STATISTIC(NumHoisted, "Number of constant bases moved up for VLE accesses");
STATISTIC(NumNewBases, "Number of bases built for VLE accesses");
STATISTIC(NumMerged, "Number of constant bases merged into another");
STATISTIC(NumErased, "Number of base instructions erased");

static cl::opt<bool>
    EnableVLEBaseSelect("ppc-vle-sd4-bases", cl::Hidden, cl::init(true),
                        cl::desc("Choose base registers so that VLE loads "
                                 "and stores fit the 16-bit forms"));

// Do not search for bases in groups larger than this (compile time).
static cl::opt<unsigned> MaxGroupSize("ppc-vle-sd4-bases-max-group", cl::Hidden,
                                      cl::init(2048));

namespace {

/// Bytes saved by one access that takes its 16-bit form.
constexpr int AccessSaving = 2;
/// Bytes of a 32-bit instruction that builds a base.
constexpr int InstrCost = 4;
/// Bytes of keeping a base that cannot be rematerialized across a call: a
/// callee-saved register costs a save and a restore.
constexpr int CallCost = 8;

/// A register holding Root + Off, modulo 2^32. A null Root means the
/// register holds the constant Off.
struct BaseValue {
  Register Root;
  uint32_t Off = 0;
};

/// A register that holds a known BaseValue, and its definition.
struct Base {
  Register Reg;
  uint32_t Off;
  MachineInstr *Def;
};

/// A D-form load or store: (data, displacement, base).
struct Access {
  MachineInstr *MI;
  /// The access size, which scales SD4, or 0 if there is no 16-bit form.
  unsigned Scale;
  /// The Off of the base plus the displacement.
  uint32_t Addr;
};

/// Where a new base is built, and from what.
struct BasePlan {
  enum Kind { None, Reuse, AddImm, OrImm, LoadImm, LoadImmShifted, LoadPair };
  Kind K = None;
  const Base *Src = nullptr;
  int Cost = 0;
};

class PPCVLEBaseSelect : public MachineFunctionPass {
public:
  static char ID;

  PPCVLEBaseSelect() : MachineFunctionPass(ID) {}

  bool runOnMachineFunction(MachineFunction &MF) override;

  StringRef getPassName() const override {
    return "PowerPC VLE Base Selection";
  }

  void getAnalysisUsage(AnalysisUsage &AU) const override {
    AU.setPreservesCFG();
    AU.addRequired<MachineDominatorTreeWrapperPass>();
    AU.addPreserved<MachineDominatorTreeWrapperPass>();
    AU.addRequired<MachineLoopInfoWrapperPass>();
    AU.addPreserved<MachineLoopInfoWrapperPass>();
    MachineFunctionPass::getAnalysisUsage(AU);
  }

  MachineFunctionProperties getRequiredProperties() const override {
    return MachineFunctionProperties().setIsSSA();
  }

private:
  const PPCInstrInfo *TII = nullptr;
  MachineRegisterInfo *MRI = nullptr;
  MachineDominatorTree *MDT = nullptr;
  MachineLoopInfo *MLI = nullptr;

  /// The known values of virtual registers.
  DenseMap<Register, BaseValue> Values;
  /// The position of each instruction in its block.
  DenseMap<const MachineInstr *, unsigned> Order;
  /// The registers with a known value, per root, in reverse post-order.
  MapVector<Register, SmallVector<Base, 8>> Bases;
  /// The accesses, per root of their base.
  MapVector<Register, SmallVector<Access, 16>> Groups;
  DenseMap<const MachineInstr *, Access *> AccessOf;
  /// Blocks that contain a call.
  DenseSet<const MachineBasicBlock *> CallBlocks;
  /// Registers whose uses moved; their definitions may now be dead.
  SmallVector<Register, 16> Released;
  /// Constant bases emptied by mergeConstantBases.
  DenseSet<Register> Merged;
  /// The ADDIs this pass built.
  SmallVector<MachineInstr *, 8> NewAdds;

  BaseValue valueOf(Register Reg) const;
  std::optional<BaseValue> evaluate(const MachineInstr &MI) const;
  void analyze(MachineFunction &MF);
  void addBase(Register Reg, BaseValue V, MachineInstr *Def);
  void renumber(MachineBasicBlock &MBB);

  bool dominates(const MachineInstr *Def, const MachineInstr *MI) const;
  bool dominates(const MachineInstr *Def, const MachineBasicBlock *MBB,
                 MachineBasicBlock::iterator I) const;
  bool mayCrossCall(const MachineBasicBlock *MBB, MachineBasicBlock::iterator I,
                    ArrayRef<const MachineInstr *> Uses) const;
  bool loopHasCall(const MachineLoop *L) const;
  bool canBeBase(Register Reg, const MachineInstr &MI) const;
  bool hoistConstantBase(const Base &B, MachineInstr *Before);
  void rewrite(Access &A, Register NewBase, int64_t Disp);

  bool reuseBases(Register Root, MutableArrayRef<Access> Group);
  bool addBases(Register Root, MutableArrayRef<Access> Group);
  bool mergeConstantBases();
  BasePlan planBase(Register Root, uint32_t Value, MachineBasicBlock *MBB,
                    MachineBasicBlock::iterator I,
                    ArrayRef<const MachineInstr *> Uses) const;
  std::pair<Register, MachineInstr *>
  buildBase(const BasePlan &Plan, uint32_t Value, MachineBasicBlock &MBB,
            MachineBasicBlock::iterator I, const DebugLoc &DL);
  void eraseDeadBases();
};

} // end anonymous namespace

char PPCVLEBaseSelect::ID = 0;

INITIALIZE_PASS_BEGIN(PPCVLEBaseSelect, DEBUG_TYPE,
                      "PowerPC VLE Base Selection", false, false)
INITIALIZE_PASS_DEPENDENCY(MachineDominatorTreeWrapperPass)
INITIALIZE_PASS_DEPENDENCY(MachineLoopInfoWrapperPass)
INITIALIZE_PASS_END(PPCVLEBaseSelect, DEBUG_TYPE, "PowerPC VLE Base Selection",
                    false, false)

FunctionPass *llvm::createPPCVLEBaseSelectPass() {
  return new PPCVLEBaseSelect();
}

/// The access size of the D-form load or store \p Opc, which scales the SD4
/// field of its 16-bit form [VLEPEM Table A-1]; 0 for e_lha, which has no
/// 16-bit form; std::nullopt for anything else.
static std::optional<unsigned> accessScale(unsigned Opc) {
  switch (Opc) {
  case PPC::LBZ:
  case PPC::STB:
    return 1;
  case PPC::LHZ:
  case PPC::STH:
    return 2;
  case PPC::LWZ:
  case PPC::STW:
  case PPC::SPELWZ:
  case PPC::SPESTW:
    return 4;
  case PPC::LHA:
    return 0;
  default:
    return std::nullopt;
  }
}

/// Return true if the 16-bit form of an access of \p Scale bytes encodes the
/// displacement \p Disp (SD4: 0-15 units of the access size).
static bool fitsSD4(int64_t Disp, unsigned Scale) {
  return Scale && Disp >= 0 && Disp <= 15 * int64_t(Scale) && Disp % Scale == 0;
}

/// The signed distance from \p B to \p A, modulo 2^32.
static int64_t distance(uint32_t A, uint32_t B) { return int32_t(A - B); }

static int64_t displacement(const Access &A) {
  return A.MI->getOperand(1).getImm();
}

static bool fitsNow(const Access &A) {
  return fitsSD4(displacement(A), A.Scale);
}

/// Return true if the register class of \p Reg can hold a base address.
static bool isGPR(const MachineRegisterInfo &MRI, Register Reg) {
  const TargetRegisterClass *RC = MRI.getRegClassOrNull(Reg);
  return RC && (PPC::GPRCRegClass.hasSubClassEq(RC) ||
                PPC::GPRC_NOR0RegClass.hasSubClassEq(RC));
}

/// Return true if the register allocator can rematerialize \p MI instead of
/// keeping its value live (PPCInstrInfo::isReMaterializableImpl).
static bool isRematerializable(const MachineInstr &MI) {
  return MI.getOpcode() == PPC::LI || MI.getOpcode() == PPC::LIS;
}

BaseValue PPCVLEBaseSelect::valueOf(Register Reg) const {
  auto It = Values.find(Reg);
  if (It != Values.end())
    return It->second;
  return {Reg, 0};
}

std::optional<BaseValue>
PPCVLEBaseSelect::evaluate(const MachineInstr &MI) const {
  if (MI.getNumOperands() < 2 || !MI.getOperand(0).isReg() ||
      !MI.getOperand(0).isDef() || !MI.getOperand(0).getReg().isVirtual() ||
      !isGPR(*MRI, MI.getOperand(0).getReg()))
    return std::nullopt;
  auto Source = [&](unsigned OpNo) -> std::optional<BaseValue> {
    const MachineOperand &MO = MI.getOperand(OpNo);
    if (!MO.isReg() || !MO.getReg().isVirtual() || MO.getSubReg() ||
        !isGPR(*MRI, MO.getReg()))
      return std::nullopt;
    return valueOf(MO.getReg());
  };
  unsigned Shift = 0;
  switch (MI.getOpcode()) {
  default:
    return std::nullopt;
  case PPC::LI:
    if (!MI.getOperand(1).isImm())
      return std::nullopt;
    return BaseValue{Register(),
                     uint32_t(SignExtend64<16>(MI.getOperand(1).getImm()))};
  case PPC::LIS:
    if (!MI.getOperand(1).isImm())
      return std::nullopt;
    return BaseValue{Register(), uint32_t(MI.getOperand(1).getImm()) << 16};
  case PPC::ADDIS:
    Shift = 16;
    [[fallthrough]];
  case PPC::ADDI: {
    if (!MI.getOperand(2).isImm())
      return std::nullopt;
    uint32_t Imm = uint32_t(SignExtend64<16>(MI.getOperand(2).getImm()))
                   << Shift;
    if (MI.getOperand(1).isReg() && MI.getOperand(1).getReg() == PPC::ZERO)
      return BaseValue{Register(), Imm};
    std::optional<BaseValue> V = Source(1);
    if (!V)
      return std::nullopt;
    return BaseValue{V->Root, V->Off + Imm};
  }
  case PPC::ORIS:
    Shift = 16;
    [[fallthrough]];
  case PPC::ORI: {
    std::optional<BaseValue> V = Source(1);
    if (!MI.getOperand(2).isImm() || !V || V->Root)
      return std::nullopt;
    return BaseValue{
        Register(),
        V->Off | (uint32_t(MI.getOperand(2).getImm() & 0xFFFF) << Shift)};
  }
  case TargetOpcode::COPY:
    return Source(1);
  }
}

void PPCVLEBaseSelect::addBase(Register Reg, BaseValue V, MachineInstr *Def) {
  Values[Reg] = V;
  Bases[V.Root].push_back({Reg, V.Off, Def});
}

void PPCVLEBaseSelect::renumber(MachineBasicBlock &MBB) {
  unsigned N = 0;
  for (const MachineInstr &MI : MBB)
    Order[&MI] = N++;
}

void PPCVLEBaseSelect::analyze(MachineFunction &MF) {
  // Visit definitions before their uses (SSA), except through PHIs, which
  // start new roots.
  ReversePostOrderTraversal<MachineFunction *> RPOT(&MF);
  for (MachineBasicBlock *MBB : RPOT) {
    renumber(*MBB);
    for (MachineInstr &MI : *MBB) {
      if (MI.isCall())
        CallBlocks.insert(MBB);
      if (std::optional<BaseValue> V = evaluate(MI))
        addBase(MI.getOperand(0).getReg(), *V, &MI);
      std::optional<unsigned> Scale = accessScale(MI.getOpcode());
      if (!Scale || MI.getNumOperands() < 3 || !MI.getOperand(1).isImm() ||
          !MI.getOperand(2).isReg() || !MI.getOperand(2).getReg().isVirtual())
        continue;
      BaseValue V = valueOf(MI.getOperand(2).getReg());
      if (V.Root && !Values.count(V.Root)) {
        // A root register is a base of its own group.
        MachineInstr *Def = MRI->getVRegDef(V.Root);
        if (!Def || !isGPR(*MRI, V.Root))
          continue;
        addBase(V.Root, V, Def);
      }
      Groups[V.Root].push_back(
          {&MI, *Scale, V.Off + uint32_t(MI.getOperand(1).getImm())});
    }
  }
  for (auto &[Root, Group] : Groups)
    for (Access &A : Group)
      AccessOf[A.MI] = &A;
}

bool PPCVLEBaseSelect::dominates(const MachineInstr *Def,
                                 const MachineInstr *MI) const {
  if (Def->getParent() != MI->getParent())
    return MDT->dominates(Def->getParent(), MI->getParent());
  return Order.lookup(Def) < Order.lookup(MI);
}

bool PPCVLEBaseSelect::dominates(const MachineInstr *Def,
                                 const MachineBasicBlock *MBB,
                                 MachineBasicBlock::iterator I) const {
  if (Def->getParent() != MBB)
    return MDT->dominates(Def->getParent(), MBB);
  return I == MBB->end() || Order.lookup(Def) < Order.lookup(&*I);
}

/// Return true if a call may execute between \p I in \p MBB and one of
/// \p Uses, all of which \p MBB dominates.
bool PPCVLEBaseSelect::mayCrossCall(const MachineBasicBlock *MBB,
                                    MachineBasicBlock::iterator I,
                                    ArrayRef<const MachineInstr *> Uses) const {
  if (!any_of(CallBlocks, [&](const MachineBasicBlock *B) {
        return MDT->dominates(MBB, B);
      }))
    return false;
  SmallVector<const MachineBasicBlock *, 8> Work;
  DenseSet<const MachineBasicBlock *> Seen;
  for (const MachineInstr *Use : Uses) {
    const MachineBasicBlock *UseBB = Use->getParent();
    if (UseBB == MBB && I != MBB->end() &&
        Order.lookup(&*I) <= Order.lookup(Use)) {
      for (auto J = I; &*J != Use; ++J)
        if (J->isCall())
          return true;
      continue;
    }
    // The use is in another block, or in a loop through MBB: look at the
    // rest of MBB, the start of the use's block and every block in between.
    for (auto J = I; J != MBB->end(); ++J)
      if (J->isCall())
        return true;
    for (const MachineInstr &MI : *UseBB) {
      if (&MI == Use)
        break;
      if (MI.isCall())
        return true;
    }
    append_range(Work, UseBB->predecessors());
  }
  while (!Work.empty()) {
    const MachineBasicBlock *B = Work.pop_back_val();
    if (B == MBB || !Seen.insert(B).second)
      continue;
    if (CallBlocks.count(B))
      return true;
    append_range(Work, B->predecessors());
  }
  return false;
}

bool PPCVLEBaseSelect::loopHasCall(const MachineLoop *L) const {
  return any_of(L->blocks(), [&](const MachineBasicBlock *B) {
    return CallBlocks.count(B);
  });
}

/// Return true if \p Reg can be the base register of \p MI.
bool PPCVLEBaseSelect::canBeBase(Register Reg, const MachineInstr &MI) const {
  const TargetRegisterClass *RC = TII->getRegClass(MI.getDesc(), 2);
  return RC && MRI->getTargetRegisterInfo()->getCommonSubClass(
                   RC, MRI->getRegClass(Reg));
}

void PPCVLEBaseSelect::rewrite(Access &A, Register NewBase, int64_t Disp) {
  MachineInstr &MI = *A.MI;
  MachineOperand &BaseOp = MI.getOperand(2);
  LLVM_DEBUG(dbgs() << "  " << MI);
  Released.push_back(BaseOp.getReg());
  MRI->constrainRegClass(NewBase, TII->getRegClass(MI.getDesc(), 2));
  BaseOp.setReg(NewBase);
  BaseOp.setIsKill(false);
  MI.getOperand(1).setImm(Disp);
  MRI->clearKillFlags(NewBase);
  LLVM_DEBUG(dbgs() << "    -> " << MI);
}

/// Move the instructions that build the constant base \p B and follow
/// \p Before in its block to just before \p Before, so that \p B dominates
/// it. Return false, changing nothing, if that is not possible.
bool PPCVLEBaseSelect::hoistConstantBase(const Base &B, MachineInstr *Before) {
  MachineBasicBlock *MBB = Before->getParent();
  if (B.Def->getParent() != MBB)
    return false;
  SmallVector<MachineInstr *, 4> Chain;
  SmallVector<MachineInstr *, 4> Work = {B.Def};
  while (!Work.empty()) {
    MachineInstr *MI = Work.pop_back_val();
    if (dominates(MI, Before) || is_contained(Chain, MI))
      continue;
    std::optional<BaseValue> V = evaluate(*MI);
    if (MI->getParent() != MBB || !V || V->Root || Chain.size() == 4)
      return false;
    Chain.push_back(MI);
    for (const MachineOperand &MO : MI->uses())
      if (MO.isReg() && MO.getReg().isVirtual())
        Work.push_back(MRI->getVRegDef(MO.getReg()));
  }
  // Do not stretch a base that must stay in a register across a call.
  for (auto I = Before->getIterator(); &*I != B.Def; ++I)
    if (I->isCall())
      return false;
  sort(Chain, [&](const MachineInstr *L, const MachineInstr *R) {
    return Order.lookup(L) < Order.lookup(R);
  });
  for (MachineInstr *MI : Chain) {
    LLVM_DEBUG(dbgs() << "  hoisting " << *MI);
    MBB->splice(Before->getIterator(), MBB, MI->getIterator());
  }
  renumber(*MBB);
  ++NumHoisted;
  return true;
}

/// Step 1: move accesses to existing bases that bring them into SD4 range,
/// hoisting a constant base defined later in the same block if needed.
bool PPCVLEBaseSelect::reuseBases(Register Root,
                                  MutableArrayRef<Access> Group) {
  auto It = Bases.find(Root);
  if (It == Bases.end() || Group.size() > MaxGroupSize)
    return false;
  bool Changed = false;
  for (Access &A : Group) {
    if (!A.Scale || fitsNow(A))
      continue;
    const Base *Found = nullptr;
    bool Hoist = false;
    for (const Base &B : It->second) {
      if (!fitsSD4(distance(A.Addr, B.Off), A.Scale) ||
          !canBeBase(B.Reg, *A.MI))
        continue;
      if (!dominates(B.Def, A.MI)) {
        // Remember a constant base that could move up; keep looking for one
        // that needs no move.
        if (!Root && !Found && B.Def->getParent() == A.MI->getParent()) {
          Found = &B;
          Hoist = true;
        }
        continue;
      }
      // A base the register allocator cannot rematerialize would need a
      // callee-saved register to live across a call.
      if (!isRematerializable(*B.Def) &&
          mayCrossCall(B.Def->getParent(), std::next(B.Def->getIterator()),
                       {A.MI}))
        continue;
      Found = &B;
      Hoist = false;
      break;
    }
    if (!Found || (Hoist && !hoistConstantBase(*Found, A.MI)))
      continue;
    rewrite(A, Found->Reg, distance(A.Addr, Found->Off));
    ++NumReused;
    Changed = true;
  }
  return Changed;
}

/// Choose how to build a base holding \p Value (Root + Value) at \p I in
/// \p MBB for \p Uses, and what it costs.
BasePlan PPCVLEBaseSelect::planBase(Register Root, uint32_t Value,
                                    MachineBasicBlock *MBB,
                                    MachineBasicBlock::iterator I,
                                    ArrayRef<const MachineInstr *> Uses) const {
  bool CrossesCall = mayCrossCall(MBB, I, Uses);
  BasePlan Best;
  auto Consider = [&](BasePlan P) {
    if (Best.K == BasePlan::None || P.Cost < Best.Cost)
      Best = P;
  };
  // From another base: addi (e_add16i), or ori on a lis value (e_or2i, or
  // se_bseti for a single bit).
  auto It = Bases.find(Root);
  if (It != Bases.end()) {
    for (const Base &B : It->second) {
      if (Merged.count(B.Reg) || !dominates(B.Def, MBB, I))
        continue;
      int64_t Delta = distance(Value, B.Off);
      if (Delta == 0) {
        Consider({BasePlan::Reuse, &B,
                  !isRematerializable(*B.Def) && CrossesCall ? CallCost : 0});
        continue;
      }
      int Cost = InstrCost + (CrossesCall ? CallCost : 0);
      if (isInt<16>(Delta))
        Consider({BasePlan::AddImm, &B, Cost});
      else if (!Root && (B.Off & 0xFFFF) == 0 && isUInt<16>(Delta))
        Consider({BasePlan::OrImm, &B, Cost});
    }
  }
  // From nothing, for a constant.
  if (!Root) {
    if ((Value & 0xFFFF) == 0)
      Consider({BasePlan::LoadImmShifted, nullptr, InstrCost});
    else if (isInt<16>(int32_t(Value)))
      Consider({BasePlan::LoadImm, nullptr, InstrCost});
    else if (isInt<20>(int32_t(Value)))
      // PPCVLEPrepare turns lis+ori into e_li, which can be rematerialized.
      Consider({BasePlan::LoadPair, nullptr, InstrCost});
    else
      Consider({BasePlan::LoadPair, nullptr,
                2 * InstrCost + (CrossesCall ? CallCost : 0)});
  }
  return Best;
}

/// Build the base that \p Plan describes before \p I in \p MBB.
std::pair<Register, MachineInstr *>
PPCVLEBaseSelect::buildBase(const BasePlan &Plan, uint32_t Value,
                            MachineBasicBlock &MBB,
                            MachineBasicBlock::iterator I, const DebugLoc &DL) {
  if (Plan.K == BasePlan::Reuse)
    return {Plan.Src->Reg, Plan.Src->Def};
  Register Reg = MRI->createVirtualRegister(&PPC::GPRC_and_GPRC_NOR0RegClass);
  MachineInstr *Def = nullptr;
  switch (Plan.K) {
  case BasePlan::None:
  case BasePlan::Reuse:
    llvm_unreachable("no base to build");
  case BasePlan::AddImm:
    MRI->constrainRegClass(Plan.Src->Reg, &PPC::GPRC_and_GPRC_NOR0RegClass);
    Def = BuildMI(MBB, I, DL, TII->get(PPC::ADDI), Reg)
              .addReg(Plan.Src->Reg)
              .addImm(distance(Value, Plan.Src->Off));
    NewAdds.push_back(Def);
    break;
  case BasePlan::OrImm:
    Def = BuildMI(MBB, I, DL, TII->get(PPC::ORI), Reg)
              .addReg(Plan.Src->Reg)
              .addImm(distance(Value, Plan.Src->Off));
    break;
  case BasePlan::LoadImm:
    Def = BuildMI(MBB, I, DL, TII->get(PPC::LI), Reg)
              .addImm(SignExtend64<16>(Value));
    break;
  case BasePlan::LoadImmShifted:
    Def = BuildMI(MBB, I, DL, TII->get(PPC::LIS), Reg)
              .addImm(SignExtend64<16>(Value >> 16));
    break;
  case BasePlan::LoadPair: {
    Register Hi = MRI->createVirtualRegister(&PPC::GPRCRegClass);
    BuildMI(MBB, I, DL, TII->get(PPC::LIS), Hi)
        .addImm(SignExtend64<16>(Value >> 16));
    Def = BuildMI(MBB, I, DL, TII->get(PPC::ORI), Reg)
              .addReg(Hi)
              .addImm(Value & 0xFFFF);
    break;
  }
  }
  LLVM_DEBUG(dbgs() << "  new base: " << *Def);
  ++NumNewBases;
  return {Reg, Def};
}

/// Step 2: build new bases where the accesses they bring into SD4 range save
/// more than the base costs.
bool PPCVLEBaseSelect::addBases(Register Root, MutableArrayRef<Access> Group) {
  SmallVector<Access *, 16> Open;
  for (Access &A : Group)
    if (A.Scale && !fitsNow(A))
      Open.push_back(&A);
  if (Open.size() > MaxGroupSize)
    return false;
  // New bases of a register root may leave loops that do not define it.
  const MachineBasicBlock *RootBB = nullptr;
  if (Root) {
    if (!Values.count(Root))
      return false;
    RootBB = MRI->getVRegDef(Root)->getParent();
  }
  bool Changed = false;
  while (Open.size() * AccessSaving > InstrCost) {
    // An access fits SD4 from base W exactly when W = Addr - k * Scale with
    // k in 0-15, so count the accesses each candidate W brings into range.
    DenseMap<uint32_t, unsigned> Count;
    for (const Access *A : Open)
      for (unsigned K = 0; K < 16; ++K)
        ++Count[A->Addr - K * A->Scale];
    // Prefer the value that covers the most accesses; then, for constants,
    // one that lis and a single-bit ori build (e_lis + se_bseti); then the
    // highest, which gives the smallest displacements.
    auto Rank = [&](uint32_t W, unsigned N) {
      uint32_t Low = W & 0xFFFF;
      bool Cheap = !Root && (Low == 0 || isPowerOf2_32(Low));
      return std::make_tuple(N, Cheap, W);
    };
    uint32_t W = 0;
    unsigned N = 0;
    for (auto [Value, NumFit] : Count)
      if (Rank(Value, NumFit) > Rank(W, N)) {
        W = Value;
        N = NumFit;
      }
    if (int(N) * AccessSaving <= InstrCost)
      break;

    SmallVector<Access *, 16> Covered, Rest;
    SmallVector<MachineInstr *, 16> Uses;
    for (Access *A : Open) {
      if (fitsSD4(distance(A->Addr, W), A->Scale)) {
        Covered.push_back(A);
        Uses.push_back(A->MI);
      } else {
        Rest.push_back(A);
      }
    }
    Open = std::move(Rest);

    // Build the base in the nearest block that dominates the accesses,
    // outside loops without calls that do not define the root.
    MachineBasicBlock *MBB = Uses.front()->getParent();
    for (MachineInstr *MI : Uses)
      MBB = MDT->findNearestCommonDominator(MBB, MI->getParent());
    while (MachineLoop *L = MLI->getLoopFor(MBB)) {
      if ((RootBB && L->contains(RootBB)) || loopHasCall(L))
        break;
      MachineDomTreeNode *IDom = MDT->getNode(L->getHeader())->getIDom();
      if (!IDom)
        break;
      MBB = IDom->getBlock();
    }
    MachineInstr *First = nullptr;
    for (MachineInstr *MI : Uses)
      if (MI->getParent() == MBB &&
          (!First || Order.lookup(MI) < Order.lookup(First)))
        First = MI;
    MachineBasicBlock::iterator I =
        First ? First->getIterator() : MBB->getFirstTerminator();

    BasePlan Plan = planBase(Root, W, MBB, I, Uses);
    int Saving = int(Covered.size()) * AccessSaving;
    if (Plan.K == BasePlan::None || Saving <= Plan.Cost)
      continue;
    LLVM_DEBUG(dbgs() << "Base " << printReg(Root) << "+" << W << " for "
                      << Covered.size() << " accesses, cost " << Plan.Cost
                      << "\n");
    auto [Reg, Def] =
        buildBase(Plan, W, *MBB, I, First ? First->getDebugLoc() : DebugLoc());
    if (Plan.K != BasePlan::Reuse) {
      renumber(*MBB);
      addBase(Reg, {Root, W}, Def);
    }
    for (Access *A : Covered) {
      rewrite(*A, Reg, distance(A->Addr, W));
      ++NumRebased;
    }
    Changed = true;
  }
  return Changed;
}

/// Step 3: move every access of a constant base to other constant bases that
/// dominate them, keeping those in SD4 range that were, so that the first
/// base can be erased.
bool PPCVLEBaseSelect::mergeConstantBases() {
  auto It = Bases.find(Register());
  if (It == Bases.end() || It->second.size() > MaxGroupSize)
    return false;
  ArrayRef<Base> Constants = It->second;
  bool Changed = false;
  // Visit later definitions first, so that bases move to dominating ones.
  for (const Base &U : reverse(Constants)) {
    if (MRI->use_nodbg_empty(U.Reg))
      continue;
    SmallVector<std::pair<Access *, const Base *>, 8> Moves;
    bool CanMove = true;
    for (MachineOperand &MO : MRI->use_nodbg_operands(U.Reg)) {
      Access *A = AccessOf.lookup(MO.getParent());
      if (!A || MO.getOperandNo() != 2) {
        CanMove = false;
        break;
      }
      // Prefer a base in which the access fits, then the latest one, which
      // stays live for the shortest time.
      bool MustFit = fitsNow(*A);
      const Base *To = nullptr;
      bool ToFits = false;
      for (const Base &V : reverse(Constants)) {
        if (V.Reg == U.Reg || Merged.count(V.Reg))
          continue;
        int64_t Disp = distance(A->Addr, V.Off);
        bool Fits = fitsSD4(Disp, A->Scale);
        if (!isInt<16>(Disp) || (MustFit && !Fits) ||
            !dominates(V.Def, A->MI) || !canBeBase(V.Reg, *A->MI) ||
            (!isRematerializable(*V.Def) &&
             mayCrossCall(V.Def->getParent(), std::next(V.Def->getIterator()),
                          {A->MI})))
          continue;
        if (!To || (Fits && !ToFits)) {
          To = &V;
          ToFits = Fits;
        }
        if (ToFits)
          break;
      }
      if (!To) {
        CanMove = false;
        break;
      }
      Moves.push_back({A, To});
    }
    if (!CanMove)
      continue;
    LLVM_DEBUG(dbgs() << "Merging base " << printReg(U.Reg) << "\n");
    for (auto [A, To] : Moves)
      rewrite(*A, To->Reg, distance(A->Addr, To->Off));
    Merged.insert(U.Reg);
    ++NumMerged;
    Changed = true;
  }
  return Changed;
}

/// Erase the base computations left without uses.
void PPCVLEBaseSelect::eraseDeadBases() {
  SmallVector<Register, 16> Work(Released.begin(), Released.end());
  SmallPtrSet<const MachineInstr *, 16> Erased;
  while (!Work.empty()) {
    Register Reg = Work.pop_back_val();
    if (!Reg.isVirtual() || !MRI->use_nodbg_empty(Reg))
      continue;
    MachineInstr *Def = MRI->getVRegDef(Reg);
    // Only the instructions evaluate() understands; a root may be a load.
    if (!Def || !Values.count(Reg) || Values.lookup(Reg).Root == Reg ||
        !evaluate(*Def))
      continue;
    for (const MachineOperand &MO : Def->uses())
      if (MO.isReg() && MO.getReg().isVirtual())
        Work.push_back(MO.getReg());
    LLVM_DEBUG(dbgs() << "Erasing " << *Def);
    MRI->markUsesInDebugValueAsUndef(Reg);
    Order.erase(Def);
    Erased.insert(Def);
    Def->eraseFromParent();
    ++NumErased;
  }
  // An addi of a single bit to a lis value that has no other use is an ori,
  // which PPCVLESizeReduction can turn into se_bseti.
  for (MachineInstr *MI : NewAdds) {
    if (Erased.count(MI))
      continue;
    Register Src = MI->getOperand(1).getReg();
    int64_t Imm = MI->getOperand(2).getImm();
    BaseValue V = valueOf(Src);
    if (!V.Root && (V.Off & 0xFFFF) == 0 && Imm > 0 && isPowerOf2_64(Imm) &&
        MRI->hasOneNonDBGUse(Src))
      MI->setDesc(TII->get(PPC::ORI));
  }
}

bool PPCVLEBaseSelect::runOnMachineFunction(MachineFunction &MF) {
  if (!EnableVLEBaseSelect || skipFunction(MF.getFunction()))
    return false;
  const PPCSubtarget &Subtarget = MF.getSubtarget<PPCSubtarget>();
  // The accesses only get shorter in PPCVLESizeReduction.
  if (!Subtarget.hasVLE() || !isPPCVLESizeReductionEnabled())
    return false;
  TII = Subtarget.getInstrInfo();
  MRI = &MF.getRegInfo();
  MDT = &getAnalysis<MachineDominatorTreeWrapperPass>().getDomTree();
  MLI = &getAnalysis<MachineLoopInfoWrapperPass>().getLI();
  Values.clear();
  Order.clear();
  Bases.clear();
  Groups.clear();
  AccessOf.clear();
  CallBlocks.clear();
  Released.clear();
  Merged.clear();
  NewAdds.clear();

  LLVM_DEBUG(dbgs() << "VLE base selection: " << MF.getName() << "\n");
  analyze(MF);
  bool Changed = false;
  for (auto &[Root, Group] : Groups) {
    Changed |= reuseBases(Root, Group);
    Changed |= addBases(Root, Group);
  }
  Changed |= mergeConstantBases();
  if (Changed)
    eraseDeadBases();
  return Changed;
}
