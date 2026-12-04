//===-- PPCVLEPrepare.cpp - Prepare Book E instructions for VLE -----------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Code generation for the Variable-Length Encoding (VLE) selects Book E
// instructions, and PPCVLEConversion rewrites them as VLE instructions after
// register allocation. Some Book E instructions have no VLE equivalent that
// takes the same operands, and rewriting them after register allocation would
// need a scratch register or an extra copy. This pass, which runs on SSA form
// just before register allocation, rewrites those (VLE Programming
// Environments Manual, Rev. 0, "VLEPEM" below, ch. 3):
//  - Compares whose immediate has no SCI8 encoding: e_cmp16i and e_cmpl16i
//    hold a 16-bit immediate but always set CR0, so the result is copied out
//    of CR0.
//  - addic, addic., subfic and twi whose immediate has no SCI8 encoding:
//    VLE has only the SCI8 forms (or, for twi, no form), so the immediate is
//    loaded into a register for addc, addc., subfc or tw.
//  - addis, mulli, ori, oris, andi. and andis. whose immediate has no SCI8
//    encoding, or is a symbol: VLE has the two-operand forms e_add2is,
//    e_mull2i, e_or2i, e_or2is, e_and2i. and e_and2is., which update their
//    register. Tying the operands here lets the register allocator avoid the
//    copy.
//  - ori and addi of a lis that together build a constant in the 20-bit
//    signed range of e_li: one e_li replaces the pair, and the lis goes once
//    nothing else uses it.
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/PPCMCTargetDesc.h"
#include "PPC.h"
#include "PPCInstrInfo.h"
#include "PPCSubtarget.h"
#include "llvm/ADT/Statistic.h"
#include "llvm/CodeGen/MachineFunctionPass.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/CodeGen/MachineRegisterInfo.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/MathExtras.h"

using namespace llvm;

#define DEBUG_TYPE "ppc-vle-prepare"

STATISTIC(NumRewritten, "Number of Book E instructions rewritten for VLE");
STATISTIC(NumLoadImm20, "Number of lis pairs replaced by e_li");

static cl::opt<bool>
    EnableVLELoadImm20("ppc-vle-li20", cl::Hidden, cl::init(true),
                       cl::desc("Build 20-bit constants with one e_li"));

namespace {

class PPCVLEPrepare : public MachineFunctionPass {
public:
  static char ID;

  PPCVLEPrepare() : MachineFunctionPass(ID) {}

  bool runOnMachineFunction(MachineFunction &MF) override;

  StringRef getPassName() const override { return "PowerPC VLE Preparation"; }

  void getAnalysisUsage(AnalysisUsage &AU) const override {
    AU.setPreservesCFG();
    MachineFunctionPass::getAnalysisUsage(AU);
  }

  MachineFunctionProperties getRequiredProperties() const override {
    return MachineFunctionProperties().setIsSSA();
  }

private:
  const PPCInstrInfo *TII = nullptr;
  MachineRegisterInfo *MRI = nullptr;

  bool rewrite(MachineInstr &MI);
  Register loadImm(MachineInstr &MI, int64_t Imm);
  bool rewriteCompare(MachineInstr &MI, unsigned CR0Opc, bool Signed);
  bool rewriteWithRegister(MachineInstr &MI, unsigned RegOpc);
  bool rewriteTied(MachineInstr &MI, unsigned TiedOpc, unsigned Shift,
                   bool Signed);
  bool rewriteLoadImm20(MachineInstr &MI);
};

} // end anonymous namespace

char PPCVLEPrepare::ID = 0;

INITIALIZE_PASS(PPCVLEPrepare, DEBUG_TYPE, "PowerPC VLE Preparation", false,
                false)

FunctionPass *llvm::createPPCVLEPreparePass() { return new PPCVLEPrepare(); }

static bool isSCI8(uint32_t Value) {
  return PPC::encodeVLESCI8(Value).has_value();
}

/// Return true if operand \p OpNo of \p MI is an immediate that, sign- or
/// zero-extended from 16 bits and shifted left by \p Shift, has no SCI8
/// encoding (VLEPEM 3.2, Table 3-2).
static bool needsWideImm(const MachineInstr &MI, unsigned OpNo, unsigned Shift,
                         bool Signed) {
  const MachineOperand &MO = MI.getOperand(OpNo);
  if (!MO.isImm())
    return false;
  int64_t Imm = Signed ? SignExtend64<16>(MO.getImm()) : MO.getImm() & 0xFFFF;
  return !isSCI8(static_cast<uint32_t>(Imm << Shift));
}

Register PPCVLEPrepare::loadImm(MachineInstr &MI, int64_t Imm) {
  Register Reg = MRI->createVirtualRegister(&PPC::GPRCRegClass);
  BuildMI(*MI.getParent(), MI, MI.getDebugLoc(), TII->get(PPC::LI), Reg)
      .addImm(Imm);
  return Reg;
}

// cmpwi and cmplwi: e_cmpi and e_cmpli take an SCI8 immediate and set any of
// CR0-CR3; e_cmp16i and e_cmpl16i take a 16-bit immediate and set CR0.
bool PPCVLEPrepare::rewriteCompare(MachineInstr &MI, unsigned CR0Opc,
                                   bool Signed) {
  if (!needsWideImm(MI, 2, 0, Signed))
    return false;
  Register CR = MI.getOperand(0).getReg();
  int64_t Imm = MI.getOperand(2).getImm();
  MachineBasicBlock &MBB = *MI.getParent();
  const DebugLoc &DL = MI.getDebugLoc();
  BuildMI(MBB, MI, DL, TII->get(CR0Opc))
      .add(MI.getOperand(1))
      .addImm(Signed ? SignExtend64<16>(Imm) : Imm & 0xFFFF);
  BuildMI(MBB, MI, DL, TII->get(TargetOpcode::COPY), CR).addReg(PPC::CR0);
  MI.eraseFromParent();
  return true;
}

// addic, addic., subfic and twi: load the immediate into a register and use
// the register form, which VLE keeps (VLEPEM 2.4.4, 2.4.5).
bool PPCVLEPrepare::rewriteWithRegister(MachineInstr &MI, unsigned RegOpc) {
  unsigned ImmOpNo = 2;
  if (!needsWideImm(MI, ImmOpNo, 0, /*Signed=*/true))
    return false;
  Register Imm = loadImm(MI, SignExtend64<16>(MI.getOperand(ImmOpNo).getImm()));
  MachineInstrBuilder MIB =
      BuildMI(*MI.getParent(), MI, MI.getDebugLoc(), TII->get(RegOpc));
  for (unsigned I = 0; I < ImmOpNo; ++I)
    MIB.add(MI.getOperand(I));
  MIB.addReg(Imm);
  MI.eraseFromParent();
  return true;
}

// addis, mulli, ori, oris, andi. and andis.: the two-operand VLE forms update
// their register, so tie the source to the result.
bool PPCVLEPrepare::rewriteTied(MachineInstr &MI, unsigned TiedOpc,
                                unsigned Shift, bool Signed) {
  const MachineOperand &ImmOp = MI.getOperand(2);
  if (ImmOp.isImm() && !needsWideImm(MI, 2, Shift, Signed))
    return false;
  // The two-address pass needs a virtual register as the tied source.
  MachineBasicBlock &MBB = *MI.getParent();
  const DebugLoc &DL = MI.getDebugLoc();
  MachineOperand Src = MI.getOperand(1);
  if (Src.getReg().isPhysical()) {
    Register Copy = MRI->createVirtualRegister(&PPC::GPRCRegClass);
    BuildMI(MBB, MI, DL, TII->get(TargetOpcode::COPY), Copy).add(Src);
    Src = MachineOperand::CreateReg(Copy, /*isDef=*/false);
  } else {
    MRI->constrainRegClass(Src.getReg(), &PPC::GPRCRegClass);
  }
  MachineInstrBuilder MIB =
      BuildMI(MBB, MI, DL, TII->get(TiedOpc)).add(MI.getOperand(0)).add(Src);
  if (ImmOp.isImm())
    MIB.addImm(Signed ? SignExtend64<16>(ImmOp.getImm())
                      : ImmOp.getImm() & 0xFFFF);
  else
    MIB.add(ImmOp);
  MI.eraseFromParent();
  return true;
}

// ori and addi of a lis: e_li holds a 20-bit signed immediate (VLEPEM ch. 3,
// e_li, LI20), so one instruction builds the constants from -524288 to 524287
// that otherwise take lis and ori.
bool PPCVLEPrepare::rewriteLoadImm20(MachineInstr &MI) {
  if (!EnableVLELoadImm20)
    return false;
  const MachineOperand &Src = MI.getOperand(1);
  const MachineOperand &ImmOp = MI.getOperand(2);
  if (!Src.isReg() || !Src.getReg().isVirtual() || !ImmOp.isImm())
    return false;
  MachineInstr *Hi = MRI->getUniqueVRegDef(Src.getReg());
  if (!Hi || Hi->getOpcode() != PPC::LIS || !Hi->getOperand(1).isImm())
    return false;
  uint32_t Value = uint32_t(Hi->getOperand(1).getImm()) << 16;
  if (MI.getOpcode() == PPC::ORI)
    Value |= ImmOp.getImm() & 0xFFFF;
  else
    Value += uint32_t(SignExtend64<16>(ImmOp.getImm()));
  int64_t Imm = int32_t(Value);
  if (!isInt<20>(Imm))
    return false;
  // Within 16 bits, li (e_li, or se_li later) does it.
  BuildMI(*MI.getParent(), MI, MI.getDebugLoc(),
          TII->get(isInt<16>(Imm) ? PPC::LI : PPC::E_LI),
          MI.getOperand(0).getReg())
      .addImm(Imm);
  MI.eraseFromParent();
  Register HiReg = Hi->getOperand(0).getReg();
  if (MRI->use_nodbg_empty(HiReg)) {
    MRI->markUsesInDebugValueAsUndef(HiReg);
    Hi->eraseFromParent();
  } else {
    MRI->clearKillFlags(HiReg);
  }
  ++NumLoadImm20;
  return true;
}

bool PPCVLEPrepare::rewrite(MachineInstr &MI) {
  switch (MI.getOpcode()) {
  default:
    return false;
  case PPC::CMPWI:
    return rewriteCompare(MI, PPC::E_CMP16I, /*Signed=*/true);
  case PPC::CMPLWI:
    return rewriteCompare(MI, PPC::E_CMPL16I, /*Signed=*/false);
  case PPC::ADDIC:
    return rewriteWithRegister(MI, PPC::ADDC);
  case PPC::ADDIC_rec:
    return rewriteWithRegister(MI, PPC::ADDC_rec);
  case PPC::SUBFIC:
    return rewriteWithRegister(MI, PPC::SUBFC);
  case PPC::TWI: {
    // twi TO, RA, SI has no VLE form at all.
    Register Imm = loadImm(MI, SignExtend64<16>(MI.getOperand(2).getImm()));
    BuildMI(*MI.getParent(), MI, MI.getDebugLoc(), TII->get(PPC::TW))
        .add(MI.getOperand(0))
        .add(MI.getOperand(1))
        .addReg(Imm);
    MI.eraseFromParent();
    return true;
  }
  case PPC::ADDIS:
    // addis from the literal zero (lis) becomes e_lis later.
    if (MI.getOperand(1).getReg() == PPC::ZERO)
      return false;
    return rewriteTied(MI, PPC::E_ADD2IS, 16, /*Signed=*/true);
  case PPC::MULLI:
    return rewriteTied(MI, PPC::E_MULL2I, 0, /*Signed=*/true);
  case PPC::ADDI:
    return rewriteLoadImm20(MI);
  case PPC::ORI:
    return rewriteLoadImm20(MI) ||
           rewriteTied(MI, PPC::E_OR2I, 0, /*Signed=*/false);
  case PPC::ORIS:
    return rewriteTied(MI, PPC::E_OR2IS, 16, /*Signed=*/false);
  case PPC::ANDI_rec:
    return rewriteTied(MI, PPC::E_AND2I_rec, 0, /*Signed=*/false);
  case PPC::ANDIS_rec:
    return rewriteTied(MI, PPC::E_AND2IS_rec, 16, /*Signed=*/false);
  }
}

bool PPCVLEPrepare::runOnMachineFunction(MachineFunction &MF) {
  const PPCSubtarget &Subtarget = MF.getSubtarget<PPCSubtarget>();
  // Not skippable: PPCVLEConversion relies on it.
  if (!Subtarget.hasVLE())
    return false;
  TII = Subtarget.getInstrInfo();
  MRI = &MF.getRegInfo();

  bool Changed = false;
  for (MachineBasicBlock &MBB : MF)
    for (MachineInstr &MI : make_early_inc_range(MBB))
      if (rewrite(MI)) {
        Changed = true;
        ++NumRewritten;
      }
  return Changed;
}
