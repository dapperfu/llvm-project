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

  // TSFlags use the layout of class I (PPCInstrFormats.td) and PPCII.
  bits<1> PPC970_First = 0;
  bits<1> PPC970_Single = 0;
  bits<1> PPC970_Cracked = 0;
  bits<3> PPC970_Unit = 0;
  bits<1> XFormMemOp = 0;
  bits<1> Prefixed = 0;
  bits<1> SExt32To64 = 0;
  bits<1> ZExt32To64 = 0;
  bits<1> MemriOp = 0;
  let TSFlags{0} = PPC970_First;
  let TSFlags{1} = PPC970_Single;
  let TSFlags{2} = PPC970_Cracked;
  let TSFlags{5...3} = PPC970_Unit;
  let TSFlags{6} = XFormMemOp;
  let TSFlags{7} = Prefixed;
  let TSFlags{8} = SExt32To64;
  let TSFlags{9} = ZExt32To64;
  let TSFlags{10} = MemriOp;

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

//===----------------------------------------------------------------------===//
// 16-bit immediate operands
//===----------------------------------------------------------------------===//

// OIM5 (VLEPEM Table 3-2): an immediate in the range 1-32, encoded as 0-31.
def PPCVLEOImm5AsmOperand : ImmediateAsmOperand<"isVLEOImm5">;
def vleoimm5 : Operand<i32> {
  let PrintMethod = "printUImmOperand<6>";
  let EncoderMethod = "getVLEOImm5Encoding";
  let DecoderMethod = "decodeVLEOImm5Operand";
  let ParserMatchClass = PPCVLEOImm5AsmOperand;
  let OperandType = "OPERAND_IMMEDIATE";
}

// SD4 (VLEPEM Table 3-2): a 4-bit unsigned displacement, scaled by the size of
// the access (byte, halfword or word) and added to GPR(RX). RX = 0 is not a
// special case (VLEPEM Table 2-1).
class VLEDispSD4<string name, int shift> : Operand<iPTR> {
  let ParserMatchClass = !cast<AsmOperandClass>("PPC" # name # "Operand");
  let EncoderMethod = "getVLEDispSD4Encoding<" # shift # ">";
  let DecoderMethod = "decodeVLEDispSD4Operand<" # shift # ">";
}
def PPCDispSD4BOperand : AsmOperandClass {
  let Name = "DispSD4B"; let PredicateMethod = "isUImm<4>";
  let RenderMethod = "addImmOperands";
}
def PPCDispSD4HOperand : AsmOperandClass {
  let Name = "DispSD4H"; let PredicateMethod = "isU5ImmX2";
  let RenderMethod = "addImmOperands";
}
def PPCDispSD4WOperand : AsmOperandClass {
  let Name = "DispSD4W"; let PredicateMethod = "isU6ImmX4";
  let RenderMethod = "addImmOperands";
}
def dispSD4B : VLEDispSD4<"DispSD4B", 0>;
def dispSD4H : VLEDispSD4<"DispSD4H", 1>;
def dispSD4W : VLEDispSD4<"DispSD4W", 2>;

class VLEMemSD4<Operand disp> : Operand<iPTR> {
  let PrintMethod = "printMemRegImm";
  let MIOperandInfo = (ops disp:$imm, vlegprc:$reg);
  let OperandType = "OPERAND_MEMORY";
}
def vlememsd4b : VLEMemSD4<dispSD4B>;
def vlememsd4h : VLEMemSD4<dispSD4H>;
def vlememsd4w : VLEMemSD4<dispSD4W>;

//===----------------------------------------------------------------------===//
// 16-bit immediate formats
//===----------------------------------------------------------------------===//

// IM5 form (VLEPEM A.4, Figure A-3): OPCD 0:5, XO 6, UI5 7:11, RX 12:15.
class VLEForm_IM5<bits<7> opcode, dag OOL, dag IOL, string asmstr,
                  InstrItinClass itin>
    : VLEI16<OOL, IOL, asmstr, itin> {
  bits<5> UI5;
  bits<4> RX;

  let Inst{0...6} = opcode;
  let Inst{7...11} = UI5;
  let Inst{12...15} = RX;
}

// IM5 form with RX as both source and destination.
class VLEForm_IM5_tied<bits<7> opcode, string asmstr, InstrItinClass itin>
    : VLEForm_IM5<opcode, (outs vlegprc:$RX), (ins vlegprc:$RXi, u5imm:$UI5),
                  asmstr, itin>,
      RegConstraint<"$RXi = $RX">;

// OIM5 form (VLEPEM A.5, Figure A-4): OPCD 0:5, XO or Rc 6, OIM5 7:11,
// RX 12:15.
class VLEForm_OIM5<bits<7> opcode, dag OOL, dag IOL, string asmstr,
                   InstrItinClass itin>
    : VLEI16<OOL, IOL, asmstr, itin> {
  bits<5> OIM5;
  bits<4> RX;

  let Inst{0...6} = opcode;
  let Inst{7...11} = OIM5;
  let Inst{12...15} = RX;
}

class VLEForm_OIM5_tied<bits<7> opcode, string asmstr, InstrItinClass itin>
    : VLEForm_OIM5<opcode, (outs vlegprc:$RX),
                   (ins vlegprc:$RXi, vleoimm5:$OIM5), asmstr, itin>,
      RegConstraint<"$RXi = $RX">;

// IM7 form (VLEPEM A.6, Figure A-5; Table A-1): OPCD 0:4, UI7 5:11, RX 12:15.
class VLEForm_IM7<bits<5> opcode, dag OOL, dag IOL, string asmstr,
                  InstrItinClass itin>
    : VLEI16<OOL, IOL, asmstr, itin> {
  bits<7> UI7;
  bits<4> RX;

  let Inst{0...4} = opcode;
  let Inst{5...11} = UI7;
  let Inst{12...15} = RX;
}

// SD4 form (VLEPEM A.9, Figure A-8): OPCD 0:3, SD4 4:7, RZ 8:11, RX 12:15.
class VLEForm_SD4<bits<4> opcode, dag OOL, dag IOL, string asmstr,
                  InstrItinClass itin>
    : VLEI16<OOL, IOL, asmstr, itin> {
  bits<4> SD4;
  bits<4> RZ;
  bits<4> RX;

  let Inst{0...3} = opcode;
  let Inst{4...7} = SD4;
  let Inst{8...11} = RZ;
  let Inst{12...15} = RX;
}

class VLEForm_SD4_load<bits<4> opcode, Operand mem, string asmstr,
                       InstrItinClass itin>
    : VLEForm_SD4<opcode, (outs vlegprc:$RZ), (ins (mem $SD4, $RX):$addr),
                  asmstr, itin>, MemriOp {
  let mayLoad = 1;
}

class VLEForm_SD4_store<bits<4> opcode, Operand mem, string asmstr,
                        InstrItinClass itin>
    : VLEForm_SD4<opcode, (outs), (ins vlegprc:$RZ, (mem $SD4, $RX):$addr),
                  asmstr, itin>, MemriOp {
  let mayStore = 1;
}

//===----------------------------------------------------------------------===//
// 16-bit register and immediate instructions (OIM5, IM5 and IM7 forms)
//===----------------------------------------------------------------------===//

let hasSideEffects = 0 in {
// se_addi, se_cmpli, se_subi[.] (VLEPEM ch. 3; Table B-3: 2000, 2200, 2400).
// Bit 6 of se_subi is Rc.
def SE_ADDI : VLEForm_OIM5_tied<0x10, "se_addi $RX, $OIM5", IIC_IntSimple>;
let Defs = [CR0] in
def SE_CMPLI : VLEForm_OIM5<0x11, (outs), (ins vlegprc:$RX, vleoimm5:$OIM5),
                            "se_cmpli $RX, $OIM5", IIC_IntCompare>;
def SE_SUBI : VLEForm_OIM5_tied<0x12, "se_subi $RX, $OIM5", IIC_IntGeneral>;
let Defs = [CR0] in
def SE_SUBI_rec : VLEForm_OIM5_tied<0x13, "se_subi. $RX, $OIM5",
                                    IIC_IntGeneral>;

// se_cmpi, se_bmaski, se_andi (VLEPEM ch. 3; Table B-3: 2A00, 2C00, 2E00).
let Defs = [CR0] in
def SE_CMPI : VLEForm_IM5<0x15, (outs), (ins vlegprc:$RX, u5imm:$UI5),
                          "se_cmpi $RX, $UI5", IIC_IntCompare>;
def SE_BMASKI : VLEForm_IM5<0x16, (outs vlegprc:$RX), (ins u5imm:$UI5),
                            "se_bmaski $RX, $UI5", IIC_IntSimple>;
def SE_ANDI : VLEForm_IM5_tied<0x17, "se_andi $RX, $UI5", IIC_IntSimple>;

// se_bclri, se_bgeni, se_bseti, se_btsti (VLEPEM ch. 3; Table B-3:
// 6000-6600). UI5 numbers the bit from the most significant end.
def SE_BCLRI : VLEForm_IM5_tied<0x30, "se_bclri $RX, $UI5", IIC_IntSimple>;
def SE_BGENI : VLEForm_IM5<0x31, (outs vlegprc:$RX), (ins u5imm:$UI5),
                           "se_bgeni $RX, $UI5", IIC_IntSimple>;
def SE_BSETI : VLEForm_IM5_tied<0x32, "se_bseti $RX, $UI5", IIC_IntSimple>;
let Defs = [CR0] in
def SE_BTSTI : VLEForm_IM5<0x33, (outs), (ins vlegprc:$RX, u5imm:$UI5),
                           "se_btsti $RX, $UI5", IIC_IntCompare>;

// se_srwi, se_srawi, se_slwi (VLEPEM ch. 3; Table B-3: 6800, 6A00, 6C00).
// se_srawi sets CA.
def SE_SRWI : VLEForm_IM5_tied<0x34, "se_srwi $RX, $UI5", IIC_IntSimple>;
let Defs = [CARRY] in
def SE_SRAWI : VLEForm_IM5_tied<0x35, "se_srawi $RX, $UI5", IIC_IntShift>;
def SE_SLWI : VLEForm_IM5_tied<0x36, "se_slwi $RX, $UI5", IIC_IntSimple>;

// se_li (VLEPEM ch. 3; Table B-3: 4800): GPR(RX) <- zero-extended UI7.
let isReMaterializable = 1, isAsCheapAsAMove = 1, isMoveImm = 1 in
def SE_LI : VLEForm_IM7<0x09, (outs vlegprc:$RX), (ins u7imm:$UI7),
                        "se_li $RX, $UI7", IIC_IntSimple>;
}

//===----------------------------------------------------------------------===//
// 16-bit loads and stores (SD4 form)
//===----------------------------------------------------------------------===//

// se_lbz, se_stb, se_lhz, se_sth, se_lwz, se_stw (VLEPEM ch. 3; Table B-3:
// 8000-D000).
let hasSideEffects = 0 in {
def SE_LBZ : VLEForm_SD4_load<0x8, vlememsd4b, "se_lbz $RZ, $addr",
                              IIC_LdStLoad>;
def SE_STB : VLEForm_SD4_store<0x9, vlememsd4b, "se_stb $RZ, $addr",
                               IIC_LdStStore>;
def SE_LHZ : VLEForm_SD4_load<0xA, vlememsd4h, "se_lhz $RZ, $addr",
                              IIC_LdStLoad>;
def SE_STH : VLEForm_SD4_store<0xB, vlememsd4h, "se_sth $RZ, $addr",
                               IIC_LdStStore>;
def SE_LWZ : VLEForm_SD4_load<0xC, vlememsd4w, "se_lwz $RZ, $addr",
                              IIC_LdStLoad>;
def SE_STW : VLEForm_SD4_store<0xD, vlememsd4w, "se_stw $RZ, $addr",
                               IIC_LdStStore>;
}
