//===-- PPCVLESizeReduction.cpp - Use 16-bit VLE instructions -------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// VLE code mixes 32-bit and 16-bit instructions (VLE Programming Environments
// Manual, Rev. 0, "VLEPEM" below, 1.2 and 2.2.1). The 16-bit se_ forms have
// narrow fields (VLEPEM Table A-1 and Table 3-2):
//  - RX, RY and RZ name GPR0-GPR7 and GPR24-GPR31; ARX and ARY name
//    GPR8-GPR23 (se_mtar, se_mfar).
//  - Most of them read and write the same register, RX.
//  - Immediates are OIM5 (1-32), UI5, UI7 or SD4 (a 4-bit displacement
//    scaled by the access size).
//  - se_cmp* and se_btsti set CR0 only.
// This pass runs after PPCVLEConversion, on VLE instructions and the Book E
// instructions VLE keeps, and replaces each instruction whose operands fit
// with its 16-bit form, as Thumb2SizeReduction and MicroMipsSizeReduction do
// for their targets. Some replacements need a register or CR0 to be dead
// afterwards, so each block is walked backwards with its live registers.
// Branch selection picks the BD8 branches se_b and se_bc afterwards, once
// block sizes are final.
//
// When optimizing for size, the pass also merges the saves and restores of
// r(N)-r31 into e_stmw and e_lmw (VLEPEM ch. 3) where that is shorter; frame
// offsets are final only after frame lowering, and e_stmw has an 8-bit
// displacement (D8).
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/PPCMCTargetDesc.h"
#include "MCTargetDesc/PPCPredicates.h"
#include "PPC.h"
#include "PPCInstrInfo.h"
#include "PPCSubtarget.h"
#include "llvm/ADT/Statistic.h"
#include "llvm/CodeGen/LiveRegUnits.h"
#include "llvm/CodeGen/MachineFunctionPass.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/CodeGen/MachineRegisterInfo.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/Debug.h"
#include "llvm/Support/MathExtras.h"

using namespace llvm;

#define DEBUG_TYPE "ppc-vle-size-reduction"

STATISTIC(NumReduced, "Number of VLE instructions replaced by 16-bit forms");
STATISTIC(NumFused, "Number of bit tests fused into se_btsti");
STATISTIC(NumMultiple, "Number of e_stmw and e_lmw for saved registers");
STATISTIC(NumFallThrough, "Number of branches to the next block removed");

static cl::opt<bool>
    EnableVLESizeReduction("ppc-vle-16bit-forms", cl::Hidden, cl::init(true),
                           cl::desc("Use 16-bit VLE instructions where the "
                                    "operands fit"));

namespace {

class PPCVLESizeReduction : public MachineFunctionPass {
public:
  static char ID;

  PPCVLESizeReduction() : MachineFunctionPass(ID) {}

  bool runOnMachineFunction(MachineFunction &MF) override;

  StringRef getPassName() const override {
    return "PowerPC VLE Size Reduction";
  }

  void getAnalysisUsage(AnalysisUsage &AU) const override {
    AU.setPreservesCFG();
    MachineFunctionPass::getAnalysisUsage(AU);
  }

  MachineFunctionProperties getRequiredProperties() const override {
    return MachineFunctionProperties().setNoVRegs();
  }

private:
  const PPCInstrInfo *TII = nullptr;
  const TargetRegisterInfo *TRI = nullptr;

  bool reduceBlock(MachineBasicBlock &MBB);
  bool mergeMultiple(MachineBasicBlock &MBB);
  bool removeFallThroughBranch(MachineBasicBlock &MBB);
  MachineInstr *reduce(MachineInstr &MI, const LiveRegUnits &LiveAfter,
                       bool CR0LiveOut);
  MachineInstr *reduceLoadStore(MachineInstr &MI, unsigned NewOpc,
                                unsigned Shift);
  MachineInstr *reduceMove(MachineInstr &MI, const MachineOperand &Dst,
                           Register Src, bool KillSrc);
  MachineInstr *reduceLoadImm(MachineInstr &MI, uint32_t Value);
  MachineInstr *reduceAddImm(MachineInstr &MI);
  MachineInstr *reduceRotate(MachineInstr &MI);
  MachineInstr *reduceAndImm(MachineInstr &MI, uint32_t Value,
                             const LiveRegUnits &LiveAfter);
  MachineInstr *reduceCompareImm(MachineInstr &MI, int64_t Value, bool Signed,
                                 bool CR0LiveOut);
  MachineInstr *fuseBitTest(MachineInstr &MI, const LiveRegUnits &LiveAfter);
  MachineInstr *reduceTiedRR(MachineInstr &MI, unsigned NewOpc,
                             bool Commutable);

  MachineInstr *replace(MachineInstr &MI, unsigned NewOpc,
                        ArrayRef<MachineOperand> Ops,
                        MachineInstr *InsertBefore = nullptr);
};

} // end anonymous namespace

char PPCVLESizeReduction::ID = 0;

INITIALIZE_PASS(PPCVLESizeReduction, DEBUG_TYPE, "PowerPC VLE Size Reduction",
                false, false)

FunctionPass *llvm::createPPCVLESizeReductionPass() {
  return new PPCVLESizeReduction();
}

bool llvm::isPPCVLESizeReductionEnabled() { return EnableVLESizeReduction; }

/// Return true if the RX, RY and RZ fields can name \p Reg (GPR0-GPR7 and
/// GPR24-GPR31; VLEPEM Table A-1).
static bool isRX(Register Reg) { return PPC::VLEGPRCRegClass.contains(Reg); }

/// Return true if the ARX and ARY fields can name \p Reg (GPR8-GPR23).
static bool isARX(Register Reg) {
  return PPC::VLEAltGPRCRegClass.contains(Reg);
}

static bool isRX(const MachineOperand &MO) {
  return MO.isReg() && isRX(MO.getReg());
}

/// The UI5 operand of se_bclri, se_bgeni, se_bseti and se_btsti numbers bits
/// from the most significant end (VLEPEM ch. 3).
static unsigned bitNumber(uint32_t SingleBit) {
  return 31 - Log2_32(SingleBit);
}

/// The mask of e_rlwinm with \p MB and \p ME (VLEPEM ch. 3, MASK).
static uint32_t rotateMask(unsigned MB, unsigned ME) {
  uint32_t FromMB = 0xFFFFFFFFu >> MB;
  uint32_t ToME = 0xFFFFFFFFu << (31 - ME);
  return MB <= ME ? (FromMB & ToME) : (FromMB | ToME);
}

static MachineOperand defOf(Register Reg, const MachineOperand &Old) {
  MachineOperand MO = MachineOperand::CreateReg(Reg, /*isDef=*/true);
  MO.setIsDead(Old.isDead());
  return MO;
}

static MachineOperand useOf(Register Reg, bool Kill) {
  return MachineOperand::CreateReg(Reg, /*isDef=*/false, /*isImp=*/false, Kill);
}

// Build NewOpc in place of MI with the explicit operands Ops. MI's flags and
// memory operands carry over, and so do the implicit operands that MI's
// description does not list (those added by earlier passes).
MachineInstr *PPCVLESizeReduction::replace(MachineInstr &MI, unsigned NewOpc,
                                           ArrayRef<MachineOperand> Ops,
                                           MachineInstr *InsertBefore) {
  MachineBasicBlock &MBB = *MI.getParent();
  MachineInstrBuilder MIB = BuildMI(MBB, InsertBefore ? *InsertBefore : MI,
                                    MI.getDebugLoc(), TII->get(NewOpc));
  for (const MachineOperand &MO : Ops)
    MIB.add(MO);
  const MCInstrDesc &OldDesc = MI.getDesc();
  for (const MachineOperand &MO : MI.implicit_operands()) {
    if (MO.isReg() &&
        (is_contained(OldDesc.implicit_defs(), MO.getReg().id()) ||
         is_contained(OldDesc.implicit_uses(), MO.getReg().id())))
      continue;
    MIB.add(MO);
  }
  MIB.setMIFlags(MI.getFlags());
  MIB.cloneMemRefs(MI);
  LLVM_DEBUG(dbgs() << "  -> " << *MIB);
  MI.eraseFromParent();
  ++NumReduced;
  return MIB;
}

// e_lbz, e_lhz, e_lwz, e_stb, e_sth and e_stw with an SD4 displacement: 0-15
// bytes, halfwords or words from GPR(RX) (VLEPEM 2.4.1 and Table 3-2). The
// D form reads 0 for RA = 0, but the SD4 form reads GPR0 (VLEPEM ch. 3,
// se_lwz), so the literal zero (PPC::ZERO) stays 32-bit; it is not in RX.
MachineInstr *PPCVLESizeReduction::reduceLoadStore(MachineInstr &MI,
                                                   unsigned NewOpc,
                                                   unsigned Shift) {
  const MachineOperand &Data = MI.getOperand(0);
  const MachineOperand &Disp = MI.getOperand(1);
  const MachineOperand &Base = MI.getOperand(2);
  if (!isRX(Data) || !isRX(Base) || !Disp.isImm())
    return nullptr;
  int64_t D = Disp.getImm();
  if (D < 0 || D > (15 << Shift) || (D & ((1 << Shift) - 1)))
    return nullptr;
  // The operands are in the same order (data, displacement, base).
  LLVM_DEBUG(dbgs() << "  -> " << TII->getName(NewOpc) << "\n");
  MI.setDesc(TII->get(NewOpc));
  ++NumReduced;
  return &MI;
}

// Copies: se_mr between two RX registers, se_mtar into GPR8-GPR23 and se_mfar
// out of them (VLEPEM ch. 3).
MachineInstr *PPCVLESizeReduction::reduceMove(MachineInstr &MI,
                                              const MachineOperand &Dst,
                                              Register S, bool KillSrc) {
  Register D = Dst.getReg();
  unsigned NewOpc;
  if (isRX(D) && isRX(S))
    NewOpc = PPC::SE_MR;
  else if (isARX(D) && isRX(S))
    NewOpc = PPC::SE_MTAR;
  else if (isRX(D) && isARX(S))
    NewOpc = PPC::SE_MFAR;
  else
    return nullptr;
  return replace(MI, NewOpc, {defOf(D, Dst), useOf(S, KillSrc)});
}

// Constants: se_li for 0-127 (UI7), se_bgeni for one set bit and se_bmaski
// for low-order ones, including all ones (VLEPEM ch. 3).
MachineInstr *PPCVLESizeReduction::reduceLoadImm(MachineInstr &MI,
                                                 uint32_t Value) {
  const MachineOperand &Dst = MI.getOperand(0);
  if (!isRX(Dst))
    return nullptr;
  Register D = Dst.getReg();
  if (Value <= 127)
    return replace(MI, PPC::SE_LI,
                   {defOf(D, Dst), MachineOperand::CreateImm(Value)});
  if (isPowerOf2_32(Value))
    return replace(
        MI, PPC::SE_BGENI,
        {defOf(D, Dst), MachineOperand::CreateImm(bitNumber(Value))});
  if (Value == 0xFFFFFFFFu || isMask_32(Value))
    return replace(
        MI, PPC::SE_BMASKI,
        {defOf(D, Dst), MachineOperand::CreateImm(
                            Value == 0xFFFFFFFFu ? 0 : llvm::popcount(Value))});
  return nullptr;
}

// e_add16i and e_addi with the same source and result: se_addi for 1-32 and
// se_subi for -1 to -32 (OIM5). Adding 0 is a copy.
MachineInstr *PPCVLESizeReduction::reduceAddImm(MachineInstr &MI) {
  const MachineOperand &Dst = MI.getOperand(0);
  const MachineOperand &Src = MI.getOperand(1);
  const MachineOperand &ImmOp = MI.getOperand(2);
  if (!ImmOp.isImm())
    return nullptr;
  int64_t Imm = ImmOp.getImm();
  if (Imm == 0)
    return reduceMove(MI, Dst, Src.getReg(), Src.isKill());
  if (Dst.getReg() != Src.getReg() || !isRX(Dst) || Imm < -32 || Imm > 32)
    return nullptr;
  Register D = Dst.getReg();
  return replace(MI, Imm > 0 ? PPC::SE_ADDI : PPC::SE_SUBI,
                 {defOf(D, Dst), useOf(D, Src.isKill()),
                  MachineOperand::CreateImm(Imm > 0 ? Imm : -Imm)});
}

// e_rlwinm with the same source and result (VLEPEM ch. 3):
//  - SH = 0: se_extzb and se_extzh for the low byte and halfword, se_bclri
//    for a mask with one 0 bit, se_andi for a mask of at most 5 low bits.
//  - slwi and srwi: se_slwi and se_srwi.
MachineInstr *PPCVLESizeReduction::reduceRotate(MachineInstr &MI) {
  const MachineOperand &Dst = MI.getOperand(0);
  const MachineOperand &Src = MI.getOperand(1);
  if (Dst.getReg() != Src.getReg() || !isRX(Dst) || !MI.getOperand(2).isImm())
    return nullptr;
  unsigned SH = MI.getOperand(2).getImm();
  unsigned MB = MI.getOperand(3).getImm();
  unsigned ME = MI.getOperand(4).getImm();
  Register D = Dst.getReg();
  MachineOperand Def = defOf(D, Dst), Use = useOf(D, Src.isKill());
  if (SH == 0) {
    uint32_t Mask = rotateMask(MB, ME);
    if (Mask == 0xFF)
      return replace(MI, PPC::SE_EXTZB, {Def, Use});
    if (Mask == 0xFFFF)
      return replace(MI, PPC::SE_EXTZH, {Def, Use});
    if (isPowerOf2_32(~Mask))
      return replace(MI, PPC::SE_BCLRI,
                     {Def, Use, MachineOperand::CreateImm(bitNumber(~Mask))});
    if (Mask <= 31)
      return replace(MI, PPC::SE_ANDI,
                     {Def, Use, MachineOperand::CreateImm(Mask)});
    return nullptr;
  }
  if (MB == 0 && ME == 31 - SH)
    return replace(MI, PPC::SE_SLWI, {Def, Use, MachineOperand::CreateImm(SH)});
  if (ME == 31 && SH == 32 - MB)
    return replace(MI, PPC::SE_SRWI, {Def, Use, MachineOperand::CreateImm(MB)});
  return nullptr;
}

// e_andi., e_and2i. and e_and2is. (VLEPEM ch. 3). The Book E andi. and
// andis. that they come from always set CR0.
//  - With CR0 dead and the same source and result, the AND alone is
//    se_extzb, se_extzh, se_bclri or se_andi.
//  - With the result dead and one bit in the mask, only CR0 matters: se_btsti
//    sets EQ if the bit is clear, GT if it is set, LT to 0 and copies SO.
//    The AND gives the same CR0 unless the bit is the sign bit, which makes
//    the result negative (LT instead of GT).
MachineInstr *PPCVLESizeReduction::reduceAndImm(MachineInstr &MI,
                                                uint32_t Value,
                                                const LiveRegUnits &LiveAfter) {
  bool Tied = MI.getOpcode() != PPC::E_ANDI_rec;
  const MachineOperand &Dst = MI.getOperand(0);
  const MachineOperand &Src = MI.getOperand(1);
  Register D = Dst.getReg();
  if (LiveAfter.available(PPC::CR0)) {
    if (D != Src.getReg() || !isRX(D))
      return nullptr;
    MachineOperand Def = defOf(D, Dst), Use = useOf(D, Src.isKill());
    if (Value == 0xFF)
      return replace(MI, PPC::SE_EXTZB, {Def, Use});
    if (Value == 0xFFFF)
      return replace(MI, PPC::SE_EXTZH, {Def, Use});
    if (isPowerOf2_32(~Value))
      return replace(MI, PPC::SE_BCLRI,
                     {Def, Use, MachineOperand::CreateImm(bitNumber(~Value))});
    if (Value <= 31)
      return replace(MI, PPC::SE_ANDI,
                     {Def, Use, MachineOperand::CreateImm(Value)});
    return nullptr;
  }
  Register S = Tied ? D : Src.getReg();
  if (LiveAfter.available(D) && isRX(S) && isPowerOf2_32(Value) &&
      Value != 0x80000000u)
    return replace(
        MI, PPC::SE_BTSTI,
        {useOf(S, Src.isKill()), MachineOperand::CreateImm(bitNumber(Value))});
  return nullptr;
}

// Return true if, from MI on, CR0 is read only through its EQ bit until it is
// set again (or the block ends with CR0 dead).
static bool onlyEQRead(MachineBasicBlock::iterator I,
                       MachineBasicBlock::iterator E, bool CR0LiveOut,
                       const TargetRegisterInfo *TRI) {
  for (; I != E; ++I) {
    bool Reads = false;
    for (const MachineOperand &MO : I->operands()) {
      if (!MO.isReg() || !MO.readsReg() || !MO.getReg().isPhysical() ||
          !TRI->regsOverlap(MO.getReg(), PPC::CR0))
        continue;
      Reads = true;
      if (MO.getReg() == PPC::CR0EQ)
        continue;
      // e_bc on a CR field with an EQ or NE predicate.
      if (MO.getReg() == PPC::CR0 &&
          (I->getOpcode() == PPC::E_BCC || I->getOpcode() == PPC::E_CTRL_DEP)) {
        auto Pred = static_cast<PPC::Predicate>(I->getOperand(0).getImm());
        auto Cond =
            static_cast<PPC::Predicate>(PPC::getPredicateCondition(Pred));
        if (Cond == PPC::PRED_EQ || Cond == PPC::PRED_NE)
          continue;
      }
      return false;
    }
    if (I->isDebugInstr() || Reads)
      continue;
    if (I->modifiesRegister(PPC::CR0, TRI))
      return I->definesRegister(PPC::CR0, TRI) &&
             !I->readsRegister(PPC::CR0, TRI);
  }
  return !CR0LiveOut;
}

// Compares with CR0 (VLEPEM ch. 3): se_cmpi for 0-31 (UI5, signed compare),
// se_cmpli for 1-32 (OIM5, unsigned compare). An unsigned compare with 0
// whose EQ bit alone is read is se_cmpi with 0: both set EQ the same way and
// copy SO.
MachineInstr *PPCVLESizeReduction::reduceCompareImm(MachineInstr &MI,
                                                    int64_t Value, bool Signed,
                                                    bool CR0LiveOut) {
  bool HasBF = MI.getOpcode() == PPC::E_CMPI || MI.getOpcode() == PPC::E_CMPLI;
  if (HasBF && MI.getOperand(0).getReg() != PPC::CR0)
    return nullptr;
  const MachineOperand &Src = MI.getOperand(HasBF ? 1 : 0);
  if (!isRX(Src))
    return nullptr;
  MachineOperand Use = useOf(Src.getReg(), Src.isKill());
  if (Signed && Value >= 0 && Value <= 31)
    return replace(MI, PPC::SE_CMPI, {Use, MachineOperand::CreateImm(Value)});
  if (!Signed && Value >= 1 && Value <= 32)
    return replace(MI, PPC::SE_CMPLI, {Use, MachineOperand::CreateImm(Value)});
  if (!Signed && Value == 0 &&
      onlyEQRead(std::next(MI.getIterator()), MI.getParent()->end(), CR0LiveOut,
                 TRI))
    return replace(MI, PPC::SE_CMPI, {Use, MachineOperand::CreateImm(0)});
  return nullptr;
}

// A single-bit e_rlwinm whose result is only compared with 0 tests one bit of
// its source: result bit MB is source bit MB + SH (mod 32). The compare sets
// CR0 as se_btsti does unless the bit is the sign bit of the result and the
// compare is signed (VLEPEM ch. 3, e_rlwinm, e_cmpi, se_btsti).
// PPCVLEConversion emits the pair for rlwinm.; Book E code compares explicitly.
MachineInstr *PPCVLESizeReduction::fuseBitTest(MachineInstr &MI,
                                               const LiveRegUnits &LiveAfter) {
  unsigned Opc = MI.getOpcode();
  bool HasBF = Opc == PPC::E_CMPI || Opc == PPC::E_CMPLI;
  bool Signed = Opc == PPC::E_CMPI || Opc == PPC::E_CMP16I;
  if (HasBF && MI.getOperand(0).getReg() != PPC::CR0)
    return nullptr;
  const MachineOperand &Cmp = MI.getOperand(HasBF ? 1 : 0);
  const MachineOperand &ImmOp = MI.getOperand(HasBF ? 2 : 1);
  if (!ImmOp.isImm() || ImmOp.getImm() != 0 ||
      !LiveAfter.available(Cmp.getReg()))
    return nullptr;

  MachineBasicBlock::iterator Prev = MI.getIterator();
  MachineBasicBlock &MBB = *MI.getParent();
  do {
    if (Prev == MBB.begin())
      return nullptr;
    --Prev;
  } while (Prev->isDebugInstr());
  if (Prev->getOpcode() != PPC::E_RLWINM ||
      Prev->getOperand(0).getReg() != Cmp.getReg() ||
      !Prev->getOperand(2).isImm())
    return nullptr;
  const MachineOperand &Src = Prev->getOperand(1);
  unsigned SH = Prev->getOperand(2).getImm();
  unsigned MB = Prev->getOperand(3).getImm();
  unsigned ME = Prev->getOperand(4).getImm();
  if (MB != ME || !isRX(Src) || (Signed && MB == 0))
    return nullptr;
  MachineInstr &Rotate = *Prev;
  MachineInstr *New = replace(MI, PPC::SE_BTSTI,
                              {useOf(Src.getReg(), Src.isKill()),
                               MachineOperand::CreateImm((MB + SH) & 31)},
                              &Rotate);
  Rotate.eraseFromParent();
  ++NumFused;
  return New;
}

// Book E two-operand-capable instructions (primary opcode 31, kept in VLE)
// whose result is one of their sources: se_add, se_mullw, se_and[.], se_or,
// se_andc, se_slw, se_srw and se_sraw compute GPR(RX) <- GPR(RX) op GPR(RY)
// (VLEPEM ch. 3). For a commutative operation the result may be either source.
MachineInstr *PPCVLESizeReduction::reduceTiedRR(MachineInstr &MI,
                                                unsigned NewOpc,
                                                bool Commutable) {
  const MachineOperand &Dst = MI.getOperand(0);
  const MachineOperand &A = MI.getOperand(1);
  const MachineOperand &B = MI.getOperand(2);
  if (!isRX(Dst) || !isRX(A) || !isRX(B))
    return nullptr;
  Register D = Dst.getReg();
  if (A.getReg() == D)
    return replace(
        MI, NewOpc,
        {defOf(D, Dst), useOf(D, A.isKill()), useOf(B.getReg(), B.isKill())});
  if (Commutable && B.getReg() == D)
    return replace(
        MI, NewOpc,
        {defOf(D, Dst), useOf(D, B.isKill()), useOf(A.getReg(), A.isKill())});
  return nullptr;
}

/// Replace \p MI by a 16-bit form if one fits. \p LiveAfter holds the
/// registers live after MI. Return the first replacement instruction, or
/// nullptr if MI is unchanged.
MachineInstr *PPCVLESizeReduction::reduce(MachineInstr &MI,
                                          const LiveRegUnits &LiveAfter,
                                          bool CR0LiveOut) {
  switch (MI.getOpcode()) {
  default:
    return nullptr;

  // Loads and stores (SD4 form).
  case PPC::E_LBZ:
    return reduceLoadStore(MI, PPC::SE_LBZ, 0);
  case PPC::E_LHZ:
    return reduceLoadStore(MI, PPC::SE_LHZ, 1);
  case PPC::E_LWZ:
    return reduceLoadStore(MI, PPC::SE_LWZ, 2);
  case PPC::E_STB:
    return reduceLoadStore(MI, PPC::SE_STB, 0);
  case PPC::E_STH:
    return reduceLoadStore(MI, PPC::SE_STH, 1);
  case PPC::E_STW:
    return reduceLoadStore(MI, PPC::SE_STW, 2);

  // Constants.
  case PPC::E_LI:
    if (!MI.getOperand(1).isImm())
      return nullptr;
    return reduceLoadImm(MI, static_cast<uint32_t>(MI.getOperand(1).getImm()));
  case PPC::E_LIS:
    if (!MI.getOperand(1).isImm())
      return nullptr;
    return reduceLoadImm(MI, static_cast<uint32_t>(MI.getOperand(1).getImm())
                                 << 16);

  // Copies (or rA, rS, rS) and or with the result in a source.
  case PPC::OR:
    if (MI.getOperand(1).getReg() == MI.getOperand(2).getReg())
      return reduceMove(MI, MI.getOperand(0), MI.getOperand(1).getReg(),
                        MI.getOperand(1).isKill() || MI.getOperand(2).isKill());
    return reduceTiedRR(MI, PPC::SE_OR, /*Commutable=*/true);

  case PPC::E_ADD16I:
  case PPC::E_ADDI:
    return reduceAddImm(MI);

  // Bit set: e_ori, e_or2i and e_or2is with one bit (se_bseti).
  case PPC::E_ORI:
  case PPC::E_OR2I:
  case PPC::E_OR2IS: {
    const MachineOperand &Dst = MI.getOperand(0);
    const MachineOperand &Src = MI.getOperand(1);
    const MachineOperand &ImmOp = MI.getOperand(2);
    if (!ImmOp.isImm() || Dst.getReg() != Src.getReg() || !isRX(Dst))
      return nullptr;
    uint32_t Value = static_cast<uint32_t>(ImmOp.getImm());
    if (MI.getOpcode() != PPC::E_ORI)
      Value = (Value & 0xFFFF) << (MI.getOpcode() == PPC::E_OR2IS ? 16 : 0);
    if (!isPowerOf2_32(Value))
      return nullptr;
    Register D = Dst.getReg();
    return replace(MI, PPC::SE_BSETI,
                   {defOf(D, Dst), useOf(D, Src.isKill()),
                    MachineOperand::CreateImm(bitNumber(Value))});
  }

  case PPC::E_RLWINM:
    return reduceRotate(MI);

  case PPC::E_ANDI_rec:
  case PPC::E_AND2I_rec:
  case PPC::E_AND2IS_rec: {
    const MachineOperand &ImmOp = MI.getOperand(2);
    if (!ImmOp.isImm())
      return nullptr;
    uint32_t Value = static_cast<uint32_t>(ImmOp.getImm());
    if (MI.getOpcode() != PPC::E_ANDI_rec)
      Value = (Value & 0xFFFF)
              << (MI.getOpcode() == PPC::E_AND2IS_rec ? 16 : 0);
    return reduceAndImm(MI, Value, LiveAfter);
  }

  // Compares with CR0.
  case PPC::E_CMPI:
  case PPC::E_CMPLI:
  case PPC::E_CMP16I:
  case PPC::E_CMPL16I: {
    if (MachineInstr *New = fuseBitTest(MI, LiveAfter))
      return New;
    unsigned Opc = MI.getOpcode();
    bool HasBF = Opc == PPC::E_CMPI || Opc == PPC::E_CMPLI;
    const MachineOperand &ImmOp = MI.getOperand(HasBF ? 2 : 1);
    if (!ImmOp.isImm())
      return nullptr;
    int64_t Imm = ImmOp.getImm();
    bool Signed = Opc == PPC::E_CMPI || Opc == PPC::E_CMP16I;
    int64_t Value = Opc == PPC::E_CMPI      ? Imm
                    : Opc == PPC::E_CMP16I  ? SignExtend64<16>(Imm)
                    : Opc == PPC::E_CMPL16I ? (Imm & 0xFFFF)
                                            : (Imm & 0xFFFFFFFF);
    return reduceCompareImm(MI, Value, Signed, CR0LiveOut);
  }
  case PPC::CMPW:
  case PPC::CMPLW: {
    const MachineOperand &A = MI.getOperand(1);
    const MachineOperand &B = MI.getOperand(2);
    if (MI.getOperand(0).getReg() != PPC::CR0 || !isRX(A) || !isRX(B))
      return nullptr;
    return replace(
        MI, MI.getOpcode() == PPC::CMPW ? PPC::SE_CMP : PPC::SE_CMPL,
        {useOf(A.getReg(), A.isKill()), useOf(B.getReg(), B.isKill())});
  }

  // Two-operand forms.
  case PPC::ADD4:
    return reduceTiedRR(MI, PPC::SE_ADD, /*Commutable=*/true);
  case PPC::MULLW:
    return reduceTiedRR(MI, PPC::SE_MULLW, /*Commutable=*/true);
  case PPC::AND:
    return reduceTiedRR(MI, PPC::SE_AND, /*Commutable=*/true);
  case PPC::AND_rec:
    return reduceTiedRR(MI, PPC::SE_AND_rec, /*Commutable=*/true);
  case PPC::ANDC:
    return reduceTiedRR(MI, PPC::SE_ANDC, /*Commutable=*/false);
  case PPC::SLW:
    return reduceTiedRR(MI, PPC::SE_SLW, /*Commutable=*/false);
  case PPC::SRW:
    return reduceTiedRR(MI, PPC::SE_SRW, /*Commutable=*/false);
  case PPC::SRAW:
    return reduceTiedRR(MI, PPC::SE_SRAW, /*Commutable=*/false);
  // subf rT, rA, rB is rB - rA: se_sub rB, rA (RX - RY) or se_subf rA, rB
  // (RY - RX).
  case PPC::SUBF: {
    const MachineOperand &Dst = MI.getOperand(0);
    const MachineOperand &A = MI.getOperand(1);
    const MachineOperand &B = MI.getOperand(2);
    if (!isRX(Dst) || !isRX(A) || !isRX(B))
      return nullptr;
    Register D = Dst.getReg();
    if (B.getReg() == D)
      return replace(
          MI, PPC::SE_SUB,
          {defOf(D, Dst), useOf(D, B.isKill()), useOf(A.getReg(), A.isKill())});
    if (A.getReg() == D)
      return replace(
          MI, PPC::SE_SUBF,
          {defOf(D, Dst), useOf(D, A.isKill()), useOf(B.getReg(), B.isKill())});
    return nullptr;
  }

  // One-operand forms with the result in the source: se_neg, se_not,
  // se_extsb, se_extsh; se_srawi sets CA as srawi does.
  case PPC::NEG:
  case PPC::NOR:
  case PPC::EXTSB:
  case PPC::EXTSH:
  case PPC::SRAWI: {
    unsigned Opc = MI.getOpcode();
    const MachineOperand &Dst = MI.getOperand(0);
    const MachineOperand &Src = MI.getOperand(1);
    if (Dst.getReg() != Src.getReg() || !isRX(Dst) ||
        (Opc == PPC::NOR && MI.getOperand(2).getReg() != Src.getReg()))
      return nullptr;
    Register D = Dst.getReg();
    bool Kill = Src.isKill() || (Opc == PPC::NOR && MI.getOperand(2).isKill());
    SmallVector<MachineOperand, 3> Ops = {defOf(D, Dst), useOf(D, Kill)};
    unsigned NewOpc = Opc == PPC::NEG     ? PPC::SE_NEG
                      : Opc == PPC::NOR   ? PPC::SE_NOT
                      : Opc == PPC::EXTSB ? PPC::SE_EXTSB
                      : Opc == PPC::EXTSH ? PPC::SE_EXTSH
                                          : PPC::SE_SRAWI;
    if (Opc == PPC::SRAWI)
      Ops.push_back(MI.getOperand(2));
    return replace(MI, NewOpc, Ops);
  }

  // LR and CTR moves: se_mflr, se_mtlr, se_mfctr, se_mtctr.
  case PPC::MFLR:
  case PPC::MFCTR:
  case PPC::MTLR:
  case PPC::MTCTR:
  case PPC::MTCTRloop: {
    const MachineOperand &Reg = MI.getOperand(0);
    if (!isRX(Reg))
      return nullptr;
    unsigned Opc = MI.getOpcode();
    unsigned NewOpc = Opc == PPC::MFLR    ? PPC::SE_MFLR
                      : Opc == PPC::MFCTR ? PPC::SE_MFCTR
                      : Opc == PPC::MTLR  ? PPC::SE_MTLR
                                          : PPC::SE_MTCTR;
    MachineOperand Op = Reg.isDef() ? defOf(Reg.getReg(), Reg)
                                    : useOf(Reg.getReg(), Reg.isKill());
    return replace(MI, NewOpc, {Op});
  }
  }
}

/// The size of e_stw or e_lwz of \p Reg at \p Offset from r1 once reduced.
static unsigned reducedSize(Register Reg, int64_t Offset) {
  return isRX(Reg) && Offset >= 0 && Offset <= 60 && Offset % 4 == 0 ? 2 : 4;
}

// Replace the saves (e_stw) or restores (e_lwz) of r(N)-r31 to consecutive
// words at r1 + D by e_stmw or e_lmw r(N), D(r1), which store and load
// GPR(N) through GPR(31) in that order (VLEPEM ch. 3). The accesses must be
// adjacent, apart from other r1-relative accesses of the same kind to other
// registers, which stay. e_stmw goes where the first save was and e_lmw where
// the last restore was, so no register is read before it is saved or after
// it is restored.
bool PPCVLESizeReduction::mergeMultiple(MachineBasicBlock &MBB) {
  bool Changed = false;
  for (MachineBasicBlock::iterator I = MBB.begin(), E = MBB.end(); I != E;) {
    unsigned Opc = I->getOpcode();
    if (Opc != PPC::E_STW && Opc != PPC::E_LWZ) {
      ++I;
      continue;
    }
    // Collect the run of r1-relative accesses with this opcode.
    SmallVector<MachineInstr *, 32> Run;
    MachineBasicBlock::iterator J = I;
    for (; J != E; ++J) {
      if (J->isDebugInstr() || J->isCFIInstruction())
        continue;
      if (J->getOpcode() != Opc || !J->getOperand(1).isImm() ||
          J->getOperand(2).getReg() != PPC::R1 || J->hasOrderedMemoryRef())
        break;
      Run.push_back(&*J);
    }
    if (Run.empty()) {
      ++I;
      continue;
    }
    I = J;

    // The nonvolatile registers r(N)-r31 among them (r13 is the small-data
    // pointer and reserved).
    MachineInstr *ByReg[32] = {};
    unsigned First = 32;
    for (MachineInstr *MI : Run) {
      Register Reg = MI->getOperand(0).getReg();
      if (!PPC::GPRCRegClass.contains(Reg))
        continue;
      unsigned N = TRI->getEncodingValue(Reg);
      if (N < 14)
        continue;
      if (ByReg[N]) {
        First = 32;
        break;
      }
      ByReg[N] = MI;
      First = std::min(First, N);
    }
    if (First > 29)
      continue;
    int64_t Base = ByReg[First]->getOperand(1).getImm();
    unsigned Bytes = 0;
    bool Consecutive = isInt<8>(Base);
    for (unsigned N = First; N <= 31 && Consecutive; ++N) {
      Consecutive = ByReg[N] &&
                    ByReg[N]->getOperand(1).getImm() == Base + 4 * (N - First);
      if (Consecutive)
        Bytes += reducedSize(ByReg[N]->getOperand(0).getReg(),
                             ByReg[N]->getOperand(1).getImm());
    }
    if (!Consecutive || Bytes <= 4)
      continue;

    bool IsStore = Opc == PPC::E_STW;
    MachineInstr *Pos = nullptr;
    for (MachineInstr *MI : Run)
      if (is_contained(ArrayRef(ByReg + First, ByReg + 32), MI) &&
          (!IsStore || !Pos))
        Pos = MI;
    Register FirstReg = ByReg[First]->getOperand(0).getReg();
    MachineInstrBuilder MIB =
        BuildMI(MBB, Pos, Pos->getDebugLoc(),
                TII->get(IsStore ? PPC::E_STMW : PPC::E_LMW))
            .setMIFlags(Pos->getFlags());
    const MachineOperand &FirstOp = ByReg[First]->getOperand(0);
    if (IsStore)
      MIB.addReg(FirstReg, getKillRegState(FirstOp.isKill()));
    else
      MIB.addReg(FirstReg, RegState::Define);
    MIB.addImm(Base).addReg(PPC::R1);
    SmallVector<const MachineInstr *, 32> Merged;
    for (unsigned N = First; N <= 31; ++N) {
      const MachineOperand &RegOp = ByReg[N]->getOperand(0);
      if (N != First)
        MIB.addReg(RegOp.getReg(), IsStore ? (RegState::Implicit |
                                              getKillRegState(RegOp.isKill()))
                                           : (RegState::ImplicitDefine));
      Merged.push_back(ByReg[N]);
    }
    MIB.cloneMergedMemRefs(Merged);
    LLVM_DEBUG(dbgs() << "VLE size reduction: merged " << Merged.size()
                      << " accesses into " << *MIB);
    for (unsigned N = First; N <= 31; ++N)
      ByReg[N]->eraseFromParent();
    ++NumMultiple;
    Changed = true;
  }
  return Changed;
}

// Remove an unconditional branch to the block that follows. Instruction
// selection keeps these at -O0, where no later pass cleans them up.
bool PPCVLESizeReduction::removeFallThroughBranch(MachineBasicBlock &MBB) {
  MachineBasicBlock::iterator I = MBB.getLastNonDebugInstr();
  if (I == MBB.end() || I->getOpcode() != PPC::E_B ||
      !I->getOperand(0).isMBB() ||
      !MBB.isLayoutSuccessor(I->getOperand(0).getMBB()))
    return false;
  I->eraseFromParent();
  ++NumFallThrough;
  return true;
}

bool PPCVLESizeReduction::reduceBlock(MachineBasicBlock &MBB) {
  // Without live-in lists (MIR without tracksRegLiveness), take every
  // register as live out of the block.
  LiveRegUnits LiveUnits(*TRI);
  if (MBB.getParent()->getRegInfo().tracksLiveness())
    LiveUnits.addLiveOuts(MBB);
  else
    LiveUnits.addUnits(BitVector(TRI->getNumRegUnits(), true));
  bool CR0LiveOut = !LiveUnits.available(PPC::CR0);
  bool Changed = false;
  MachineBasicBlock::iterator I = MBB.end();
  while (I != MBB.begin()) {
    --I;
    if (I->isDebugInstr())
      continue;
    if (!I->isInlineAsm() && !I->isBundled()) {
      LLVM_DEBUG(dbgs() << "VLE size reduction: " << *I);
      if (MachineInstr *New = reduce(*I, LiveUnits, CR0LiveOut)) {
        I = New->getIterator();
        Changed = true;
      }
    }
    LiveUnits.stepBackward(*I);
  }
  return Changed;
}

bool PPCVLESizeReduction::runOnMachineFunction(MachineFunction &MF) {
  const PPCSubtarget &Subtarget = MF.getSubtarget<PPCSubtarget>();
  if (!Subtarget.hasVLE() || !EnableVLESizeReduction)
    return false;
  TII = Subtarget.getInstrInfo();
  TRI = Subtarget.getRegisterInfo();

  bool Changed = false;
  bool OptSize = MF.getFunction().hasOptSize();
  for (MachineBasicBlock &MBB : MF) {
    if (OptSize)
      Changed |= mergeMultiple(MBB);
    Changed |= reduceBlock(MBB);
    Changed |= removeFallThroughBranch(MBB);
  }
  return Changed;
}
