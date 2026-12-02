//===-- PPCInstrVLE.td - PowerPC VLE instructions ----------*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// This file describes the PowerPC Variable-Length Encoding (VLE) instructions
// defined by the Freescale "Variable-Length Encoding (VLE) Programming
// Environments Manual" (VLEPEM), Rev. 0, 07/2007.
//
// Formats and field names follow VLEPEM Appendix A, opcodes follow VLEPEM
// Table B-3, and each instruction follows its page in VLEPEM chapter 3. As in
// the rest of the PowerPC backend, bit 0 is the most significant bit of the
// instruction.
//
//===----------------------------------------------------------------------===//

//===----------------------------------------------------------------------===//
// 16-bit formats
//===----------------------------------------------------------------------===//

// Base class for the 16-bit formats. VLE instructions are 2 or 4 bytes long
// and halfword aligned (VLEPEM A.1).
class VLEI16<dag OOL, dag IOL, string asmstr, InstrItinClass itin>
    : Instruction {
  field bits<16> Inst;
  field bits<16> SoftFail = 0;
  let Size = 2;

  bit PPC64 = 0;
  let Namespace = "PPC";
  let DecoderNamespace = "VLE";
  let OutOperandList = OOL;
  let InOperandList = IOL;
  let AsmString = asmstr;
  let Itinerary = itin;
  let Predicates = [HasVLE];

  // Fields used for relation models.
  string BaseName = "";
  bit Interpretation64Bit = 0;
}

// C form (VLEPEM A.3, Figure A-2): a 16-bit opcode, or a 15-bit opcode and LK.
class VLEForm_C<bits<16> opcode, string asmstr, InstrItinClass itin>
    : VLEI16<(outs), (ins), asmstr, itin> {
  let Inst{0...15} = opcode;
}

// R form (VLEPEM A.7, Figure A-6): OPCD 0:5, XO 6:11, RX 12:15.
class VLEForm_R<bits<12> opcode, dag OOL, dag IOL, string asmstr,
                InstrItinClass itin>
    : VLEI16<OOL, IOL, asmstr, itin> {
  bits<4> RX;

  let Inst{0...11} = opcode;
  let Inst{12...15} = RX;
}

// R form with RX as both source and destination.
class VLEForm_R_tied<bits<12> opcode, string asmstr, InstrItinClass itin>
    : VLEForm_R<opcode, (outs vlegprc:$RX), (ins vlegprc:$RXi), asmstr, itin>,
      RegConstraint<"$RXi = $RX">;

// RR form (VLEPEM A.8, Figure A-7): OPCD 0:5, XO 6:7 (or XO 6 and Rc 7),
// RY or ARY 8:11, RX or ARX 12:15.
class VLEForm_RR<bits<8> opcode, dag OOL, dag IOL, string asmstr,
                 InstrItinClass itin>
    : VLEI16<OOL, IOL, asmstr, itin> {
  bits<4> RX;
  bits<4> RY;

  let Inst{0...7} = opcode;
  let Inst{8...11} = RY;
  let Inst{12...15} = RX;
}

// RR form with RX as both source and destination: GPR(RX) <- GPR(RX) op
// GPR(RY).
class VLEForm_RR_tied<bits<8> opcode, string asmstr, InstrItinClass itin>
    : VLEForm_RR<opcode, (outs vlegprc:$RX), (ins vlegprc:$RXi, vlegprc:$RY),
                 asmstr, itin>,
      RegConstraint<"$RXi = $RX">;

// RR-form compares set CR0 (VLEPEM 2.3.1.1.1).
class VLEForm_RR_cmp<bits<8> opcode, string asmstr>
    : VLEForm_RR<opcode, (outs), (ins vlegprc:$RX, vlegprc:$RY), asmstr,
                 IIC_IntCompare> {
  let Defs = [CR0];
}

//===----------------------------------------------------------------------===//
// 16-bit control instructions (C form)
//===----------------------------------------------------------------------===//

let hasSideEffects = 1 in {
// se_illegal, se_isync, se_sc (VLEPEM ch. 3; Table B-3: 0000, 0001, 0002).
def SE_ILLEGAL : VLEForm_C<0x0000, "se_illegal", IIC_BrB>;
def SE_ISYNC : VLEForm_C<0x0001, "se_isync", IIC_SprISYNC>;
def SE_SC : VLEForm_C<0x0002, "se_sc", IIC_SprSC>;

// se_rfi, se_rfci, se_rfdi, se_rfmci: privileged returns from interrupts
// (VLEPEM ch. 3; Table B-3: 0008-000B).
def SE_RFI : VLEForm_C<0x0008, "se_rfi", IIC_SprRFI>;
def SE_RFCI : VLEForm_C<0x0009, "se_rfci", IIC_SprRFI>;
def SE_RFDI : VLEForm_C<0x000A, "se_rfdi", IIC_SprRFI>;
def SE_RFMCI : VLEForm_C<0x000B, "se_rfmci", IIC_SprRFI>;
}

// se_blr[l], se_bctr[l] (VLEPEM ch. 3; Table B-3: 0004, 0006). The LK bit is
// bit 15; with LK = 1, CIA + 2 is placed into the LR (VLEPEM 2.1.2).
let isBranch = 1, isIndirectBranch = 1, isTerminator = 1, isBarrier = 1,
    hasSideEffects = 0 in {
let isReturn = 1, Uses = [LR, RM] in
def SE_BLR : VLEForm_C<0x0004, "se_blr", IIC_BrB>;
let Uses = [CTR] in
def SE_BCTR : VLEForm_C<0x0006, "se_bctr", IIC_BrB>;
}
let isCall = 1, hasSideEffects = 0, Defs = [LR] in {
let Uses = [LR, RM] in
def SE_BLRL : VLEForm_C<0x0005, "se_blrl", IIC_BrB>;
let Uses = [CTR, RM] in
def SE_BCTRL : VLEForm_C<0x0007, "se_bctrl", IIC_BrB>;
}

//===----------------------------------------------------------------------===//
// 16-bit monadic instructions (R form)
//===----------------------------------------------------------------------===//

let hasSideEffects = 0 in {
// se_not, se_neg (VLEPEM ch. 3; Table B-3: 0020, 0030).
def SE_NOT : VLEForm_R_tied<0x002, "se_not $RX", IIC_IntSimple>;
def SE_NEG : VLEForm_R_tied<0x003, "se_neg $RX", IIC_IntSimple>;

// se_extzb, se_extsb, se_extzh, se_extsh (VLEPEM ch. 3; Table B-3: 00C0-00F0).
def SE_EXTZB : VLEForm_R_tied<0x00C, "se_extzb $RX", IIC_IntSimple>;
def SE_EXTSB : VLEForm_R_tied<0x00D, "se_extsb $RX", IIC_IntSimple>;
def SE_EXTZH : VLEForm_R_tied<0x00E, "se_extzh $RX", IIC_IntSimple>;
def SE_EXTSH : VLEForm_R_tied<0x00F, "se_extsh $RX", IIC_IntSimple>;

// se_mflr, se_mtlr, se_mfctr, se_mtctr (VLEPEM ch. 3; Table B-3: 0080-00B0).
let Uses = [LR] in
def SE_MFLR : VLEForm_R<0x008, (outs vlegprc:$RX), (ins), "se_mflr $RX",
                        IIC_SprMFSPR>;
let Defs = [LR] in
def SE_MTLR : VLEForm_R<0x009, (outs), (ins vlegprc:$RX), "se_mtlr $RX",
                        IIC_SprMTSPR>;
let Uses = [CTR] in
def SE_MFCTR : VLEForm_R<0x00A, (outs vlegprc:$RX), (ins), "se_mfctr $RX",
                         IIC_SprMFSPR>;
let Defs = [CTR] in
def SE_MTCTR : VLEForm_R<0x00B, (outs), (ins vlegprc:$RX), "se_mtctr $RX",
                         IIC_SprMTSPR>;
}

//===----------------------------------------------------------------------===//
// 16-bit dyadic instructions (RR form)
//===----------------------------------------------------------------------===//

let hasSideEffects = 0 in {
// se_mr, se_mtar, se_mfar (VLEPEM ch. 3; Table B-3: 0100, 0200, 0300). se_mtar
// writes an alternate register (ARX) and se_mfar reads one (ARY).
def SE_MR : VLEForm_RR<0x01, (outs vlegprc:$RX), (ins vlegprc:$RY),
                       "se_mr $RX, $RY", IIC_IntSimple>;
def SE_MTAR : VLEForm_RR<0x02, (outs vlealtgprc:$RX), (ins vlegprc:$RY),
                         "se_mtar $RX, $RY", IIC_IntSimple>;
def SE_MFAR : VLEForm_RR<0x03, (outs vlegprc:$RX), (ins vlealtgprc:$RY),
                         "se_mfar $RX, $RY", IIC_IntSimple>;

// se_add, se_mullw, se_sub, se_subf (VLEPEM ch. 3; Table B-3: 0400-0700).
// se_sub computes RX - RY and se_subf computes RY - RX.
def SE_ADD : VLEForm_RR_tied<0x04, "se_add $RX, $RY", IIC_IntSimple>;
def SE_MULLW : VLEForm_RR_tied<0x05, "se_mullw $RX, $RY", IIC_IntMulHW>;
def SE_SUB : VLEForm_RR_tied<0x06, "se_sub $RX, $RY", IIC_IntGeneral>;
def SE_SUBF : VLEForm_RR_tied<0x07, "se_subf $RX, $RY", IIC_IntGeneral>;

// se_cmp, se_cmpl, se_cmph, se_cmphl (VLEPEM ch. 3; Table B-3: 0C00-0F00).
def SE_CMP : VLEForm_RR_cmp<0x0C, "se_cmp $RX, $RY">;
def SE_CMPL : VLEForm_RR_cmp<0x0D, "se_cmpl $RX, $RY">;
def SE_CMPH : VLEForm_RR_cmp<0x0E, "se_cmph $RX, $RY">;
def SE_CMPHL : VLEForm_RR_cmp<0x0F, "se_cmphl $RX, $RY">;

// se_srw, se_sraw, se_slw (VLEPEM ch. 3; Table B-3: 4000-4200). se_sraw sets
// CA.
def SE_SRW : VLEForm_RR_tied<0x40, "se_srw $RX, $RY", IIC_IntGeneral>;
let Defs = [CARRY] in
def SE_SRAW : VLEForm_RR_tied<0x41, "se_sraw $RX, $RY", IIC_IntShift>;
def SE_SLW : VLEForm_RR_tied<0x42, "se_slw $RX, $RY", IIC_IntGeneral>;

// se_or, se_andc, se_and[.] (VLEPEM ch. 3; Table B-3: 4400-4600). Bit 7 of
// se_and is Rc.
def SE_OR : VLEForm_RR_tied<0x44, "se_or $RX, $RY", IIC_IntSimple>;
def SE_ANDC : VLEForm_RR_tied<0x45, "se_andc $RX, $RY", IIC_IntGeneral>;
def SE_AND : VLEForm_RR_tied<0x46, "se_and $RX, $RY", IIC_IntGeneral>;
let Defs = [CR0] in
def SE_AND_rec : VLEForm_RR_tied<0x47, "se_and. $RX, $RY", IIC_IntGeneral>;
}
