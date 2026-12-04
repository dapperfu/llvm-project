//===-- PPCVLEConversion.cpp - Convert Book E instructions to VLE ---------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Code generation for the Variable-Length Encoding (VLE) works on Book E
// instructions until this pass, which runs after register allocation and the
// other late passes, just before branch selection. The pass rewrites each
// Book E instruction that VLE does not keep into VLE instructions (VLE
// Programming Environments Manual, Rev. 0, "VLEPEM" below):
//  - When the VLE instruction has the same operation and operands (D-form
//    loads and stores, rotates, CR logical instructions, branches), only the
//    opcode changes.
//  - When the VLE immediate field holds only part of the Book E immediate,
//    the pass expands the instruction into VLE instructions that need no
//    scratch register, such as two SCI8 e_ori.
// Most instructions with primary opcode 31 keep their encoding in VLE
// (VLEPEM 2.2.1) and are left alone. So are the instructions that the pass
// cannot convert; the asm printer rejects those.
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/PPCMCTargetDesc.h"
#include "MCTargetDesc/PPCPredicates.h"
#include "PPC.h"
#include "PPCInstrInfo.h"
#include "PPCSubtarget.h"
#include "llvm/ADT/Statistic.h"
#include "llvm/CodeGen/MachineFunctionPass.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/Support/Debug.h"
#include "llvm/Support/MathExtras.h"

using namespace llvm;

#define DEBUG_TYPE "ppc-vle-conversion"

STATISTIC(NumConverted, "Number of Book E instructions converted to VLE");
STATISTIC(NumExpanded, "Number of Book E instructions expanded into two");

namespace {

class PPCVLEConversion : public MachineFunctionPass {
public:
  static char ID;

  PPCVLEConversion() : MachineFunctionPass(ID) {}

  bool runOnMachineFunction(MachineFunction &MF) override;

  StringRef getPassName() const override { return "PowerPC VLE Conversion"; }

  void getAnalysisUsage(AnalysisUsage &AU) const override {
    AU.setPreservesCFG();
    MachineFunctionPass::getAnalysisUsage(AU);
  }

  MachineFunctionProperties getRequiredProperties() const override {
    return MachineFunctionProperties().setNoVRegs();
  }

private:
  const PPCInstrInfo *TII = nullptr;

  bool convert(MachineInstr &MI);
  bool convertUpdateForm(MachineInstr &MI, unsigned NewOpc);
  bool convertLogicalImm(MachineInstr &MI, unsigned SCI8Opc, unsigned TiedOpc,
                         unsigned Shift, bool CanSplit);
  bool convertCompareImm(MachineInstr &MI, unsigned SCI8Opc, unsigned CR0Opc,
                         bool Signed);

  MachineInstrBuilder buildBefore(MachineInstr &MI, unsigned Opc) {
    return BuildMI(*MI.getParent(), MI, MI.getDebugLoc(), TII->get(Opc))
        .setMIFlags(MI.getFlags());
  }
  void buildCopy(MachineInstr &MI, Register Dst, Register Src) {
    buildBefore(MI, PPC::OR)
        .addReg(Dst, RegState::Define)
        .addReg(Src)
        .addReg(Src);
  }
};

} // end anonymous namespace

char PPCVLEConversion::ID = 0;

INITIALIZE_PASS(PPCVLEConversion, DEBUG_TYPE, "PowerPC VLE Conversion", false,
                false)

FunctionPass *llvm::createPPCVLEConversionPass() {
  return new PPCVLEConversion();
}

/// Return the VLE opcode that takes the same operands as the Book E opcode
/// \p Opc, or 0 if there is none.
static unsigned getVLEOpcodeSameOperands(unsigned Opc) {
  switch (Opc) {
  default:
    return 0;
  // D-form loads and stores (VLEPEM 2.4.1; e_lbz, e_lha, e_lhz, e_lwz, e_stb,
  // e_sth and e_stw keep the D-form layout). The SPE variants load and store
  // single-precision values in GPRs.
  case PPC::LBZ:
    return PPC::E_LBZ;
  case PPC::LHA:
    return PPC::E_LHA;
  case PPC::LHZ:
    return PPC::E_LHZ;
  case PPC::LWZ:
  case PPC::SPELWZ:
    return PPC::E_LWZ;
  case PPC::STB:
    return PPC::E_STB;
  case PPC::STH:
    return PPC::E_STH;
  case PPC::STW:
  case PPC::SPESTW:
    return PPC::E_STW;
  // Rotates (e_rlwinm, e_rlwimi: M form with the Book E fields).
  case PPC::RLWINM:
    return PPC::E_RLWINM;
  case PPC::RLWIMI:
    return PPC::E_RLWIMI;
  // CR logical instructions (e_cr*, e_mcrf: XL form, any CR bit or field).
  case PPC::CRAND:
    return PPC::E_CRAND;
  case PPC::CRANDC:
    return PPC::E_CRANDC;
  case PPC::CREQV:
    return PPC::E_CREQV;
  case PPC::CRNAND:
    return PPC::E_CRNAND;
  case PPC::CRNOR:
    return PPC::E_CRNOR;
  case PPC::CROR:
    return PPC::E_CROR;
  case PPC::CRORC:
    return PPC::E_CRORC;
  case PPC::CRXOR:
    return PPC::E_CRXOR;
  case PPC::MCRF:
    return PPC::E_MCRF;
  // Unconditional branches and calls (e_b, e_bl: BD24) and branches to LR and
  // CTR (se_blr[l], se_bctr[l]; VLEPEM 2.3.2).
  case PPC::B:
  case PPC::TAILB:
    return PPC::E_B;
  case PPC::BL:
  case PPC::BL_RM:
    return PPC::E_BL;
  case PPC::BLR:
    return PPC::SE_BLR;
  case PPC::BLRL:
    return PPC::SE_BLRL;
  case PPC::BCTR:
  case PPC::TAILBCTR:
    return PPC::SE_BCTR;
  case PPC::BCTRL:
  case PPC::BCTRL_RM:
    return PPC::SE_BCTRL;
  // se_isync has the semantics of isync (VLEPEM 2.5.1).
  case PPC::ISYNC:
    return PPC::SE_ISYNC;
  // VLE has no mftb; the time base is read with mfspr (Power ISA 2.07B, Book
  // III-E, Table 134).
  case PPC::MFTB:
    return PPC::MFSPR;
  }
}

/// Return true if \p Reg is a CR field that the BF32 and BI32 fields can name
/// (CR0-CR3; VLEPEM 2.3.2 and Table A-1).
static bool isVLECRField(Register Reg) {
  return PPC::VLECRRCRegClass.contains(Reg);
}

/// Return true if \p Reg is a CR bit that the BI32 field can name.
static bool isVLECRBit(Register Reg) {
  return PPC::VLECRBITRCRegClass.contains(Reg);
}

static bool isSCI8(uint32_t Value) {
  return PPC::encodeVLESCI8(Value).has_value();
}

// The D8 update forms hold an 8-bit displacement (VLEPEM A.2, D8 form). For a
// larger one, do the access with the D form and then update the base. The two
// steps are not atomic, so the stack pointer, whose update must not leave a
// window below the back chain, is never split; frame lowering keeps its
// displacement in range.
bool PPCVLEConversion::convertUpdateForm(MachineInstr &MI, unsigned NewOpc) {
  // Loads: RT, EA, D, RA. Stores: EA, RS, D, RA.
  const MachineOperand &Disp = MI.getOperand(2);
  Register Base = MI.getOperand(3).getReg();
  if (Disp.isImm() && isInt<8>(Disp.getImm())) {
    MI.setDesc(TII->get(NewOpc));
    return true;
  }
  if (Base == PPC::R1)
    return false;

  unsigned DFormOpc;
  bool IsLoad = MI.mayLoad();
  switch (NewOpc) {
  default:
    llvm_unreachable("Unexpected update form");
  case PPC::E_LBZU:
    DFormOpc = PPC::E_LBZ;
    break;
  case PPC::E_LHZU:
    DFormOpc = PPC::E_LHZ;
    break;
  case PPC::E_LHAU:
    DFormOpc = PPC::E_LHA;
    break;
  case PPC::E_LWZU:
    DFormOpc = PPC::E_LWZ;
    break;
  case PPC::E_STBU:
    DFormOpc = PPC::E_STB;
    break;
  case PPC::E_STHU:
    DFormOpc = PPC::E_STH;
    break;
  case PPC::E_STWU:
    DFormOpc = PPC::E_STW;
    break;
  }
  Register Data = MI.getOperand(IsLoad ? 0 : 1).getReg();
  buildBefore(MI, DFormOpc)
      .addReg(Data, getDefRegState(IsLoad))
      .add(Disp)
      .addReg(Base)
      .cloneMemRefs(MI);
  buildBefore(MI, PPC::E_ADD16I)
      .addReg(Base, RegState::Define)
      .addReg(Base)
      .add(Disp);
  MI.eraseFromParent();
  ++NumExpanded;
  return true;
}

// ori, oris, xori, xoris, andi. and andis. take a 16-bit unsigned immediate
// shifted left by \p Shift. VLE has the SCI8 forms e_ori, e_xori and e_andi.,
// and two-operand forms e_or2i, e_or2is, e_and2i. and e_and2is., which update
// their register (VLEPEM ch. 3). In order of preference:
//  1. The SCI8 form, when the immediate has an SCI8 encoding.
//  2. The two-operand form \p TiedOpc when source and result are the same
//     register. xor has none.
//  3. For or and xor (\p CanSplit), two SCI8 forms, one per immediate byte.
//  4. The two-operand form after a copy.
bool PPCVLEConversion::convertLogicalImm(MachineInstr &MI, unsigned SCI8Opc,
                                         unsigned TiedOpc, unsigned Shift,
                                         bool CanSplit) {
  Register Dst = MI.getOperand(0).getReg();
  Register Src = MI.getOperand(1).getReg();
  const MachineOperand &ImmOp = MI.getOperand(2);

  if (ImmOp.isImm()) {
    uint32_t Imm = static_cast<uint32_t>(ImmOp.getImm() & 0xFFFF);
    uint32_t Value = Imm << Shift;
    if (isSCI8(Value)) {
      buildBefore(MI, SCI8Opc)
          .addReg(Dst, RegState::Define)
          .addReg(Src)
          .addImm(Value);
      MI.eraseFromParent();
      return true;
    }
    if (CanSplit && !(TiedOpc && Dst == Src)) {
      buildBefore(MI, SCI8Opc)
          .addReg(Dst, RegState::Define)
          .addReg(Src)
          .addImm((Imm & 0xFF00) << Shift);
      buildBefore(MI, SCI8Opc)
          .addReg(Dst, RegState::Define)
          .addReg(Dst)
          .addImm((Imm & 0x00FF) << Shift);
      MI.eraseFromParent();
      ++NumExpanded;
      return true;
    }
  }
  if (!TiedOpc)
    return false;

  if (Dst != Src) {
    buildCopy(MI, Dst, Src);
    ++NumExpanded;
  }
  MachineInstrBuilder MIB =
      buildBefore(MI, TiedOpc).addReg(Dst, RegState::Define).addReg(Dst);
  if (ImmOp.isImm())
    MIB.addImm(ImmOp.getImm() & 0xFFFF);
  else
    MIB.add(ImmOp);
  MI.eraseFromParent();
  return true;
}

// cmpwi and cmplwi become e_cmpi and e_cmpli, whose SCI8 immediate reaches
// CR0-CR3, or e_cmp16i and e_cmpl16i, whose 16-bit immediate reaches only CR0
// (VLEPEM ch. 3).
bool PPCVLEConversion::convertCompareImm(MachineInstr &MI, unsigned SCI8Opc,
                                         unsigned CR0Opc, bool Signed) {
  Register CR = MI.getOperand(0).getReg();
  Register Src = MI.getOperand(1).getReg();
  const MachineOperand &ImmOp = MI.getOperand(2);
  if (!ImmOp.isImm() || !isVLECRField(CR))
    return false;

  int64_t Imm = ImmOp.getImm();
  uint32_t Value = Signed ? static_cast<uint32_t>(SignExtend64<16>(Imm))
                          : static_cast<uint32_t>(Imm & 0xFFFF);
  if (isSCI8(Value)) {
    buildBefore(MI, SCI8Opc)
        .addReg(CR, RegState::Define)
        .addReg(Src)
        .addImm(Signed ? SignExtend64<32>(Value) : Value);
  } else if (CR == PPC::CR0) {
    buildBefore(MI, CR0Opc)
        .addReg(Src)
        .addImm(Signed ? SignExtend64<16>(Imm) : Imm & 0xFFFF);
  } else {
    return false;
  }
  MI.eraseFromParent();
  return true;
}

bool PPCVLEConversion::convert(MachineInstr &MI) {
  unsigned Opc = MI.getOpcode();
  if (unsigned NewOpc = getVLEOpcodeSameOperands(Opc)) {
    MI.setDesc(TII->get(NewOpc));
    return true;
  }

  switch (Opc) {
  default:
    return false;

  // Update forms (D8; VLEPEM 2.4.1).
  case PPC::LBZU:
    return convertUpdateForm(MI, PPC::E_LBZU);
  case PPC::LHZU:
    return convertUpdateForm(MI, PPC::E_LHZU);
  case PPC::LHAU:
    return convertUpdateForm(MI, PPC::E_LHAU);
  case PPC::LWZU:
    return convertUpdateForm(MI, PPC::E_LWZU);
  case PPC::STBU:
    return convertUpdateForm(MI, PPC::E_STBU);
  case PPC::STHU:
    return convertUpdateForm(MI, PPC::E_STHU);
  case PPC::STWU:
    return convertUpdateForm(MI, PPC::E_STWU);

  // Load and store multiple (e_lmw, e_stmw: D8).
  case PPC::LMW:
  case PPC::STMW: {
    const MachineOperand &Disp = MI.getOperand(1);
    if (!Disp.isImm() || !isInt<8>(Disp.getImm()))
      return false;
    MI.setDesc(TII->get(Opc == PPC::LMW ? PPC::E_LMW : PPC::E_STMW));
    return true;
  }

  // li: e_li has a 20-bit signed immediate (LI20). The relocations of
  // e_li's split field are not defined for symbols with @l, so li of a
  // symbol becomes e_li 0 and an e_add16i, whose D field takes them
  // (VLEPIM Rev. 1, Table 2-4).
  case PPC::LI: {
    if (MI.getOperand(1).isImm()) {
      MI.setDesc(TII->get(PPC::E_LI));
      return true;
    }
    Register Dst = MI.getOperand(0).getReg();
    buildBefore(MI, PPC::E_LI).addReg(Dst, RegState::Define).addImm(0);
    buildBefore(MI, PPC::E_ADD16I)
        .addReg(Dst, RegState::Define)
        .addReg(Dst)
        .add(MI.getOperand(1));
    MI.eraseFromParent();
    ++NumExpanded;
    return true;
  }

  // lis: e_lis has the 16-bit immediate of the I16L form.
  case PPC::LIS: {
    MachineOperand &ImmOp = MI.getOperand(1);
    if (ImmOp.isImm())
      ImmOp.setImm(ImmOp.getImm() & 0xFFFF);
    MI.setDesc(TII->get(PPC::E_LIS));
    return true;
  }

  // addi: e_add16i (D form, 16-bit signed immediate). Unlike addi, e_add16i
  // reads GPR0 when RA = 0, so addi from the literal zero becomes e_li.
  case PPC::ADDI:
  case PPC::LA:
    if (MI.getOperand(1).getReg() == PPC::ZERO) {
      // Small data: e_add16i rD, 0, sym@sda21 takes R_PPC_VLE_SDA21, whose
      // RA field the linker sets to r13, r2 or, for .PPC.EMB.sdata0, makes
      // the instruction e_li (VLEPIM Rev. 1, Table 2-4).
      if (MI.getOperand(2).getTargetFlags() == PPCII::MO_SDA21) {
        buildBefore(MI, PPC::E_ADD16I)
            .add(MI.getOperand(0))
            .addReg(PPC::R0, RegState::Undef)
            .add(MI.getOperand(2));
        MI.eraseFromParent();
        return true;
      }
      if (!MI.getOperand(2).isImm())
        return false;
      buildBefore(MI, PPC::E_LI)
          .add(MI.getOperand(0))
          .addImm(MI.getOperand(2).getImm());
      MI.eraseFromParent();
      return true;
    }
    MI.setDesc(TII->get(PPC::E_ADD16I));
    return true;

  // addis: e_addi when the shifted immediate has an SCI8 encoding; otherwise
  // e_add2is, which adds to its register. From the literal zero, e_lis.
  case PPC::ADDIS: {
    Register Dst = MI.getOperand(0).getReg();
    Register Src = MI.getOperand(1).getReg();
    MachineOperand ImmOp = MI.getOperand(2);
    if (ImmOp.isImm())
      ImmOp.setImm(SignExtend64<16>(ImmOp.getImm()));
    if (Src == PPC::ZERO) {
      if (ImmOp.isImm())
        ImmOp.setImm(ImmOp.getImm() & 0xFFFF);
      buildBefore(MI, PPC::E_LIS).addReg(Dst, RegState::Define).add(ImmOp);
    } else if (ImmOp.isImm() &&
               isSCI8(static_cast<uint32_t>(ImmOp.getImm() << 16))) {
      buildBefore(MI, PPC::E_ADDI)
          .addReg(Dst, RegState::Define)
          .addReg(Src)
          .addImm(SignExtend64<32>(ImmOp.getImm() << 16));
    } else {
      if (Dst != Src) {
        buildCopy(MI, Dst, Src);
        ++NumExpanded;
      }
      buildBefore(MI, PPC::E_ADD2IS)
          .addReg(Dst, RegState::Define)
          .addReg(Dst)
          .add(ImmOp);
    }
    MI.eraseFromParent();
    return true;
  }

  // addic[.] and subfic: only the SCI8 forms e_addic[.] and e_subfic exist.
  case PPC::ADDIC:
  case PPC::ADDIC_rec:
  case PPC::SUBFIC: {
    const MachineOperand &ImmOp = MI.getOperand(2);
    if (!ImmOp.isImm() ||
        !isSCI8(static_cast<uint32_t>(SignExtend64<16>(ImmOp.getImm()))))
      return false;
    MI.getOperand(2).setImm(SignExtend64<16>(ImmOp.getImm()));
    MI.setDesc(TII->get(Opc == PPC::ADDIC       ? PPC::E_ADDIC
                        : Opc == PPC::ADDIC_rec ? PPC::E_ADDIC_rec
                                                : PPC::E_SUBFIC));
    return true;
  }

  // mulli: e_mulli (SCI8) or e_mull2i (16-bit signed, updates its register).
  case PPC::MULLI: {
    Register Dst = MI.getOperand(0).getReg();
    Register Src = MI.getOperand(1).getReg();
    const MachineOperand &ImmOp = MI.getOperand(2);
    if (!ImmOp.isImm())
      return false;
    int64_t Imm = SignExtend64<16>(ImmOp.getImm());
    if (isSCI8(static_cast<uint32_t>(Imm))) {
      buildBefore(MI, PPC::E_MULLI)
          .addReg(Dst, RegState::Define)
          .addReg(Src)
          .addImm(Imm);
    } else {
      if (Dst != Src) {
        buildCopy(MI, Dst, Src);
        ++NumExpanded;
      }
      buildBefore(MI, PPC::E_MULL2I)
          .addReg(Dst, RegState::Define)
          .addReg(Dst)
          .addImm(Imm);
    }
    MI.eraseFromParent();
    return true;
  }

  case PPC::ORI:
    return convertLogicalImm(MI, PPC::E_ORI, PPC::E_OR2I, 0, true);
  case PPC::ORIS:
    return convertLogicalImm(MI, PPC::E_ORI, PPC::E_OR2IS, 16, true);
  case PPC::XORI:
    return convertLogicalImm(MI, PPC::E_XORI, 0, 0, true);
  case PPC::XORIS:
    return convertLogicalImm(MI, PPC::E_XORI, 0, 16, true);
  case PPC::ANDI_rec:
    return convertLogicalImm(MI, PPC::E_ANDI_rec, PPC::E_AND2I_rec, 0, false);
  case PPC::ANDIS_rec:
    return convertLogicalImm(MI, PPC::E_ANDI_rec, PPC::E_AND2IS_rec, 16, false);

  // nop is ori 0,0,0; the VLE no-op e_nop is e_ori 0,0,0 (VLEPIM Rev. 1,
  // Table A-23).
  case PPC::NOP:
    buildBefore(MI, PPC::E_ORI)
        .addReg(PPC::R0, RegState::Define)
        .addReg(PPC::R0)
        .addImm(0);
    MI.eraseFromParent();
    return true;

  case PPC::CMPWI:
    return convertCompareImm(MI, PPC::E_CMPI, PPC::E_CMP16I, /*Signed=*/true);
  case PPC::CMPLWI:
    return convertCompareImm(MI, PPC::E_CMPLI, PPC::E_CMPL16I,
                             /*Signed=*/false);

  // rlwinm.: e_rlwinm has no record form. e_cmpi CR0 with 0 sets CR0 as the
  // record form does: LT, GT and EQ from the signed result, SO from XER.
  case PPC::RLWINM_rec: {
    Register Dst = MI.getOperand(0).getReg();
    buildBefore(MI, PPC::E_RLWINM)
        .addReg(Dst, RegState::Define)
        .add(MI.getOperand(1))
        .add(MI.getOperand(2))
        .add(MI.getOperand(3))
        .add(MI.getOperand(4));
    buildBefore(MI, PPC::E_CMPI)
        .addReg(PPC::CR0, RegState::Define)
        .addReg(Dst)
        .addImm(0);
    MI.eraseFromParent();
    ++NumExpanded;
    return true;
  }

  // rlwimi.: e_rlwimi and a compare of the result with 0, as for rlwinm.
  case PPC::RLWIMI_rec: {
    Register Dst = MI.getOperand(0).getReg();
    buildBefore(MI, PPC::E_RLWIMI)
        .addReg(Dst, RegState::Define)
        .add(MI.getOperand(1))
        .add(MI.getOperand(2))
        .add(MI.getOperand(3))
        .add(MI.getOperand(4))
        .add(MI.getOperand(5));
    buildBefore(MI, PPC::E_CMPI)
        .addReg(PPC::CR0, RegState::Define)
        .addReg(Dst)
        .addImm(0);
    MI.eraseFromParent();
    ++NumExpanded;
    return true;
  }

  // rlwnm[.]: e_rlw rotates by a register without a mask, so apply the mask
  // with e_rlwinm. For the record form, compare the result with 0.
  case PPC::RLWNM_rec: {
    Register Dst = MI.getOperand(0).getReg();
    buildBefore(MI, PPC::E_RLW)
        .addReg(Dst, RegState::Define)
        .add(MI.getOperand(1))
        .add(MI.getOperand(2));
    buildBefore(MI, PPC::E_RLWINM)
        .addReg(Dst, RegState::Define)
        .addReg(Dst)
        .addImm(0)
        .add(MI.getOperand(3))
        .add(MI.getOperand(4));
    buildBefore(MI, PPC::E_CMPI)
        .addReg(PPC::CR0, RegState::Define)
        .addReg(Dst)
        .addImm(0);
    MI.eraseFromParent();
    ++NumExpanded;
    return true;
  }
  case PPC::RLWNM: {
    Register Dst = MI.getOperand(0).getReg();
    int64_t MB = MI.getOperand(3).getImm();
    int64_t ME = MI.getOperand(4).getImm();
    buildBefore(MI, PPC::E_RLW)
        .addReg(Dst, RegState::Define)
        .add(MI.getOperand(1))
        .add(MI.getOperand(2));
    if (MB != 0 || ME != 31) {
      buildBefore(MI, PPC::E_RLWINM)
          .addReg(Dst, RegState::Define)
          .addReg(Dst)
          .addImm(0)
          .addImm(MB)
          .addImm(ME);
      ++NumExpanded;
    }
    MI.eraseFromParent();
    return true;
  }

  // CR bit set, clear and not, and the CR6 (bit 6) set and clear used for
  // variadic calls, as e_creqv, e_crxor and e_crnor.
  case PPC::CRSET:
  case PPC::CRUNSET:
  case PPC::CR6SET:
  case PPC::CR6UNSET: {
    bool IsSet = Opc == PPC::CRSET || Opc == PPC::CR6SET;
    Register Bit = (Opc == PPC::CRSET || Opc == PPC::CRUNSET)
                       ? MI.getOperand(0).getReg()
                       : Register(PPC::CR1EQ);
    buildBefore(MI, IsSet ? PPC::E_CREQV : PPC::E_CRXOR)
        .addReg(Bit, RegState::Define)
        .addReg(Bit, RegState::Undef)
        .addReg(Bit, RegState::Undef);
    MI.eraseFromParent();
    return true;
  }
  case PPC::CRNOT:
    buildBefore(MI, PPC::E_CRNOR)
        .add(MI.getOperand(0))
        .add(MI.getOperand(1))
        .add(MI.getOperand(1));
    MI.eraseFromParent();
    return true;

  // Conditional branches: e_bc with BI32 in CR0-CR3 and BO32 false, true or
  // a CTR test without a condition (VLEPEM 2.3.2, Table 2-5). There are no
  // branch hints. An immediate target counts words in Book E and halfwords
  // in VLE.
  case PPC::BCC: {
    Register CR = MI.getOperand(1).getReg();
    if (!isVLECRField(CR))
      return false;
    auto Pred = static_cast<PPC::Predicate>(MI.getOperand(0).getImm());
    MachineOperand Target = MI.getOperand(2);
    if (Target.isImm())
      Target.setImm(Target.getImm() * 2);
    buildBefore(MI, PPC::E_BCC)
        .addImm(PPC::getPredicate(PPC::getPredicateCondition(Pred),
                                  PPC::BR_NO_HINT))
        .addReg(CR)
        .add(Target);
    MI.eraseFromParent();
    return true;
  }
  // CTRL_DEP is a BCC that is not a terminator.
  case PPC::CTRL_DEP: {
    Register CR = MI.getOperand(1).getReg();
    if (!isVLECRField(CR) || !MI.getOperand(2).isImm())
      return false;
    auto Pred = static_cast<PPC::Predicate>(MI.getOperand(0).getImm());
    buildBefore(MI, PPC::E_CTRL_DEP)
        .addImm(PPC::getPredicate(PPC::getPredicateCondition(Pred),
                                  PPC::BR_NO_HINT))
        .addReg(CR)
        .addImm(MI.getOperand(2).getImm() * 2);
    MI.eraseFromParent();
    return true;
  }
  // bcl 20,31 (branch always and link) is e_bl.
  case PPC::BCLalways: {
    MachineOperand Target = MI.getOperand(0);
    if (Target.isImm())
      Target.setImm(Target.getImm() * 2);
    buildBefore(MI, PPC::E_BL).add(Target);
    MI.eraseFromParent();
    return true;
  }
  case PPC::BC:
  case PPC::BCn: {
    Register Bit = MI.getOperand(0).getReg();
    if (!isVLECRBit(Bit))
      return false;
    MachineOperand Target = MI.getOperand(1);
    if (Target.isImm())
      Target.setImm(Target.getImm() * 2);
    // e_bc reads and writes CTR only with the BO32 decrement encodings, so
    // leave out the implicit CTR operands of its description.
    MachineFunction &MF = *MI.getMF();
    MachineInstr *NewMI = MF.CreateMachineInstr(
        TII->get(PPC::E_BC), MI.getDebugLoc(), /*NoImplicit=*/true);
    MI.getParent()->insert(MI, NewMI);
    MachineInstrBuilder(MF, NewMI)
        .addImm(Opc == PPC::BC ? 1 : 0)
        .addReg(Bit)
        .add(Target);
    MI.eraseFromParent();
    return true;
  }
  case PPC::BDNZ:
  case PPC::BDZ: {
    MachineOperand Target = MI.getOperand(0);
    if (Target.isImm())
      Target.setImm(Target.getImm() * 2);
    buildBefore(MI, PPC::E_BC)
        .addImm(Opc == PPC::BDNZ ? 2 : 3)
        .addReg(PPC::CR0LT, RegState::Undef)
        .add(Target);
    MI.eraseFromParent();
    return true;
  }
  }
}

bool PPCVLEConversion::runOnMachineFunction(MachineFunction &MF) {
  const PPCSubtarget &Subtarget = MF.getSubtarget<PPCSubtarget>();
  // Not skippable: Book E instructions are not valid in VLE code.
  if (!Subtarget.hasVLE())
    return false;
  TII = Subtarget.getInstrInfo();

  bool Changed = false;
  for (MachineBasicBlock &MBB : MF) {
    for (MachineInstr &MI : make_early_inc_range(MBB)) {
      if (MI.isMetaInstruction() || MI.isInlineAsm() || MI.isPseudo())
        continue;
      if (TII->get(MI.getOpcode()).TSFlags & PPCII::VLE)
        continue;
      LLVM_DEBUG(dbgs() << "VLE conversion: " << MI);
      if (convert(MI)) {
        Changed = true;
        ++NumConverted;
      } else {
        LLVM_DEBUG(dbgs() << "  not converted\n");
      }
    }
  }
  return Changed;
}
