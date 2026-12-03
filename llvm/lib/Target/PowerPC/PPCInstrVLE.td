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
// Branch operands
//===----------------------------------------------------------------------===//

// BD8, BD15 and BD24 (VLEPEM Table 3-2, Table A-1): signed branch
// displacements in halfwords, relative to the branch instruction.
class VLEBrTargetAsmOperand<int width> : AsmOperandClass {
  let Name = "VLEBr" # width;
  let PredicateMethod = "isVLEBranchTarget<" # width # ">";
  let RenderMethod = "addVLEBranchTargetOperands";
}
def PPCVLEBr8AsmOperand : VLEBrTargetAsmOperand<8>;
def PPCVLEBr15AsmOperand : VLEBrTargetAsmOperand<15>;
def PPCVLEBr24AsmOperand : VLEBrTargetAsmOperand<24>;

class VLEBrTarget<int width, string fixup> : Operand<OtherVT> {
  let PrintMethod = "printVLEBranchOperand";
  let EncoderMethod = "getVLEBranchEncoding<" # fixup # ">";
  let DecoderMethod = "decodeVLEBranchTarget<" # width # ">";
  let ParserMatchClass = !cast<AsmOperandClass>("PPCVLEBr" # width #
                                                "AsmOperand");
  let OperandType = "OPERAND_PCREL";
}
def vlebrtarget8 : VLEBrTarget<8, "PPC::fixup_ppc_vle_rel8">;
def vlebrtarget15 : VLEBrTarget<15, "PPC::fixup_ppc_vle_rel15">;
def vlebrtarget24 : VLEBrTarget<24, "PPC::fixup_ppc_vle_rel24">;

// A branch predicate: the PPC::Predicate code (see PPCPredicates.h) and one of
// CR0-CR3.
def vlepred : Operand<OtherVT> {
  let PrintMethod = "printPredicateOperand";
  let MIOperandInfo = (ops i32imm:$bibo, vlecrrc:$reg);
}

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
  bits<1> VLE = 1;
  let TSFlags{0} = PPC970_First;
  let TSFlags{1} = PPC970_Single;
  let TSFlags{2} = PPC970_Cracked;
  let TSFlags{5...3} = PPC970_Unit;
  let TSFlags{6} = XFormMemOp;
  let TSFlags{7} = Prefixed;
  let TSFlags{8} = SExt32To64;
  let TSFlags{9} = ZExt32To64;
  let TSFlags{10} = MemriOp;
  let TSFlags{11} = VLE;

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

// BD8 form (VLEPEM A.2.2, Figure A-1) for se_bc: OPCD 0:4, BO16 5, BI16 6:7,
// BD8 8:15.
class VLEForm_BD8_bc<dag OOL, dag IOL, string asmstr>
    : VLEI16<OOL, IOL, asmstr, IIC_BrB> {
  bits<1> BO16;
  bits<2> BI16;
  bits<8> BD8;

  let Inst{0...4} = 0b11100;
  let Inst{5} = BO16;
  let Inst{6...7} = BI16;
  let Inst{8...15} = BD8;
}

// BD8 form for se_b[l]: OPCD 0:5, XO 6, LK 7, BD8 8:15.
class VLEForm_BD8_b<bit lk, dag OOL, dag IOL, string asmstr>
    : VLEI16<OOL, IOL, asmstr, IIC_BrB> {
  bits<8> BD8;

  let Inst{0...6} = 0b1110100;
  let Inst{7} = lk;
  let Inst{8...15} = BD8;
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

//===----------------------------------------------------------------------===//
// 32-bit operands
//===----------------------------------------------------------------------===//

// SCI8 (VLEPEM Table 3-2, Table A-1): an 8-bit value UI8 shifted left by 0, 8,
// 16 or 24 bits (SCL), with the remaining bits filled with F. The assembler
// takes the 32-bit value and picks F, SCL and UI8 (VLEPEM A.2.1 note).
def PPCVLESCI8AsmOperand : ImmediateAsmOperand<"isVLESCI8">;
def vlesci8 : Operand<i32> {
  let PrintMethod = "printVLESCI8Operand";
  let EncoderMethod = "getVLESCI8Encoding";
  let DecoderMethod = "decodeVLESCI8Operand";
  let ParserMatchClass = PPCVLESCI8AsmOperand;
  let OperandType = "OPERAND_IMMEDIATE";
}

// D8 (VLEPEM Table 3-2): an 8-bit signed displacement added to GPR(RA), or to
// 0 if RA = 0.
def PPCDispD8Operand : AsmOperandClass {
  let Name = "DispD8"; let PredicateMethod = "isSImm<8>";
  let RenderMethod = "addImmOperands";
}
def dispD8 : Operand<iPTR> {
  let ParserMatchClass = PPCDispD8Operand;
  let DecoderMethod = "decodeSImmOperand<8>";
}
def vlememd8 : Operand<iPTR> {
  let PrintMethod = "printMemRegImm";
  let MIOperandInfo = (ops dispD8:$imm, ptr_rc_nor0:$reg);
  let OperandType = "OPERAND_MEMORY";
}

// 16-bit immediates of the I16A and I16L forms. Their relocations use the
// split16d and split16a fields (VLEPIM Rev. 1, Figure 2-2 and Table 2-4).
def vles16imm16d : ImmediateRelocOp<i32, "S16Imm", 16,
                                    "PPC::fixup_ppc_vle_split16d">;
def vleu16imm16d : UImmediateRelocOp<i32, "U16Imm", 16,
                                     "PPC::fixup_ppc_vle_split16d">;
def vleu16imm16a : UImmediateRelocOp<i32, "U16Imm", 16,
                                     "PPC::fixup_ppc_vle_split16a">;

// The SI operand of e_add16i, which also takes the VLE small-data relocations
// (VLEPIM Rev. 1, Table 2-5).
def vleadd16iimm : Operand<i32> {
  let PrintMethod = "printS16ImmOperand";
  let EncoderMethod = "getVLEAdd16IImmEncoding";
  let DecoderMethod = "decodeSImmOperand<16>";
  let ParserMatchClass = S16Imm;
  let OperandType = "OPERAND_IMMEDIATE";
}

// LI20 (VLEPEM Table 3-2): a 20-bit signed immediate for e_li.
def PPCVLES20ImmAsmOperand : ImmediateAsmOperand<"isSImm<20>">;
def vles20imm : Operand<i32> {
  let PrintMethod = "printSImmOperand<20>";
  let DecoderMethod = "decodeSImmOperand<20>";
  let ParserMatchClass = PPCVLES20ImmAsmOperand;
  let OperandType = "OPERAND_IMMEDIATE";
}

//===----------------------------------------------------------------------===//
// 32-bit formats
//===----------------------------------------------------------------------===//

// I16A form (VLEPEM A.13, Figure A-12): OPCD 0:5, SI or UI bits 0:4 in 6:10,
// RA 11:15, XO 16:20, SI or UI bits 5:15 in 21:31.
class VLEForm_I16A<bits<5> xo, dag OOL, dag IOL, string asmstr,
                   InstrItinClass itin>
    : I<28, OOL, IOL, asmstr, itin> {
  bits<5> RA;
  bits<16> IMM;

  let Inst{6...10} = IMM{15...11};
  let Inst{11...15} = RA;
  let Inst{16...20} = xo;
  let Inst{21...31} = IMM{10...0};
}

// I16L form (VLEPEM A.14, Figure A-13): OPCD 0:5, RD 6:10, UI bits 0:4 in
// 11:15, XO 16:20, UI bits 5:15 in 21:31.
class VLEForm_I16L<bits<5> xo, dag OOL, dag IOL, string asmstr,
                   InstrItinClass itin>
    : I<28, OOL, IOL, asmstr, itin> {
  bits<5> RT;
  bits<16> IMM;

  let Inst{6...10} = RT;
  let Inst{11...15} = IMM{15...11};
  let Inst{16...20} = xo;
  let Inst{21...31} = IMM{10...0};
}

// LI20 form (VLEPEM A.17, Figure A-16; VLEPIM Rev. 1, Table 2-2 split20):
// OPCD 0:5, RD 6:10, LI20 bits 4:8 in 11:15, XO 16, LI20 bits 0:3 in 17:20,
// LI20 bits 9:19 in 21:31.
class VLEForm_LI20<dag OOL, dag IOL, string asmstr, InstrItinClass itin>
    : I<28, OOL, IOL, asmstr, itin> {
  bits<5> RT;
  bits<20> LI20;

  let Inst{6...10} = RT;
  let Inst{11...15} = LI20{15...11};
  let Inst{16} = 0;
  let Inst{17...20} = LI20{19...16};
  let Inst{21...31} = LI20{10...0};
}

// D8 form (VLEPEM A.12, Figure A-11): OPCD 0:5, RD or RS 6:10, RA 11:15,
// XO 16:23, D8 24:31.
class VLEForm_D8<bits<8> xo, dag OOL, dag IOL, string asmstr,
                 InstrItinClass itin>
    : I<6, OOL, IOL, asmstr, itin>, MemriOp {
  bits<5> RST;
  bits<5> RA;
  bits<8> D8;

  let Inst{6...10} = RST;
  let Inst{11...15} = RA;
  let Inst{16...23} = xo;
  let Inst{24...31} = D8;
}

// SCI8 form (VLEPEM A.16, Figure A-15): OPCD 0:5, RD or RS 6:10, RA 11:15,
// XO 16:19, Rc 20, F 21, SCL 22:23, UI8 24:31. xo covers bits 16:20.
class VLEForm_SCI8<bits<5> xo, dag OOL, dag IOL, string asmstr,
                   InstrItinClass itin>
    : I<6, OOL, IOL, asmstr, itin> {
  bits<5> RST;
  bits<5> RA;
  bits<11> SCI8;

  let Inst{6...10} = RST;
  let Inst{11...15} = RA;
  let Inst{16...20} = xo;
  let Inst{21...31} = SCI8;
}

// SCI8-form compares (Figure A-15): bits 6:8 select signed (000) or unsigned
// (001) and BF32 9:10 names CR0-CR3.
class VLEForm_SCI8_cmp<bits<3> cmpxo, string asmstr>
    : I<6, (outs vlecrrc:$BF), (ins gprc:$RA, vlesci8:$SCI8), asmstr,
        IIC_IntCompare> {
  bits<2> BF;
  bits<5> RA;
  bits<11> SCI8;

  let Inst{6...8} = cmpxo;
  let Inst{9...10} = BF;
  let Inst{11...15} = RA;
  let Inst{16...20} = 0b10101;
  let Inst{21...31} = SCI8;
}

// M form (VLEPEM A.15, Figure A-14): OPCD 0:5, RS 6:10, RA 11:15, SH 16:20,
// MB 21:25, ME 26:30, XO 31.
class VLEForm_M<bit xo, dag OOL, dag IOL, string asmstr, InstrItinClass itin>
    : I<29, OOL, IOL, asmstr, itin> {
  bits<5> RS;
  bits<5> RA;
  bits<5> SH;
  bits<5> MB;
  bits<5> ME;

  let Inst{6...10} = RS;
  let Inst{11...15} = RA;
  let Inst{16...20} = SH;
  let Inst{21...25} = MB;
  let Inst{26...30} = ME;
  let Inst{31} = xo;
}

// BD24 form (VLEPEM A.11, Figure A-10): OPCD 0:5, 0 (bit 6), BD24 7:30,
// LK 31.
class VLEForm_BD24<bit lk, dag OOL, dag IOL, string asmstr>
    : I<30, OOL, IOL, asmstr, IIC_BrB> {
  bits<24> BD24;

  let Inst{6} = 0;
  let Inst{7...30} = BD24;
  let Inst{31} = lk;
}

// BD15 form (VLEPEM A.10, Figure A-9): OPCD 0:9, BO32 10:11, BI32 12:15,
// BD15 16:30, LK 31.
class VLEForm_BD15<bit lk, dag OOL, dag IOL, string asmstr>
    : I<30, OOL, IOL, asmstr, IIC_BrB> {
  bits<2> BO32;
  bits<4> BI32;
  bits<15> BD15;

  let Inst{6...9} = 0b1000;
  let Inst{10...11} = BO32;
  let Inst{12...15} = BI32;
  let Inst{16...30} = BD15;
  let Inst{31} = lk;
}

// BD15 form taking a branch predicate. A PPC::Predicate code holds the BO
// field of Book E bc (bit 3 set for "branch if true") and the bit within the
// CR field; BO32 is 0b0x (VLEPEM Table 2-5).
class VLEForm_BD15_pred<bit lk, dag OOL, dag IOL, string asmstr>
    : I<30, OOL, IOL, asmstr, IIC_BrB> {
  bits<7> BIBO;
  bits<3> CR;
  bits<15> BD15;

  let Inst{6...9} = 0b1000;
  let Inst{10} = 0;
  let Inst{11} = BIBO{3};
  let Inst{12...13} = CR{1...0};
  let Inst{14...15} = BIBO{6...5};
  let Inst{16...30} = BD15;
  let Inst{31} = lk;
}

let DecoderNamespace = "VLE", Predicates = [HasVLE], VLE = 1 in {

//===----------------------------------------------------------------------===//
// 32-bit branches (BD24 and BD15 forms)
//===----------------------------------------------------------------------===//

// e_b[l], e_bc[l] (VLEPEM ch. 3; Table B-3: 78000000, 7A000000). BO32 2 and 3
// decrement the CTR (VLEPEM Table 2-5). With LK = 1, CIA + 4 is placed into
// the LR (VLEPEM 2.1.2).
let isBranch = 1, isTerminator = 1, hasSideEffects = 0 in {
let isBarrier = 1 in
def E_B : VLEForm_BD24<0, (outs), (ins vlebrtarget24:$BD24), "e_b $BD24">;
let Defs = [CTR], Uses = [CTR] in
def E_BC : VLEForm_BD15<0, (outs),
                        (ins u2imm:$BO32, vlecrbitrc:$BI32,
                             vlebrtarget15:$BD15),
                        "e_bc $BO32, $BI32, $BD15">;
let isCodeGenOnly = 1 in
def E_BCC : VLEForm_BD15_pred<0, (outs),
                              (ins (vlepred $BIBO, $CR):$cond,
                                   vlebrtarget15:$BD15),
                              "e_b${cond:cc} ${cond:reg}, $BD15">;
}
// As CTRL_DEP: e_bcc that is not a terminator, for the control dependency of
// CFENCE_VLE. As for CTRL_DEP, hasSideEffects keeps it ordered before the
// isync and keeps it from being a trivially dead instruction.
let isBranch = 1, hasSideEffects = 1, isCodeGenOnly = 1 in
def E_CTRL_DEP : VLEForm_BD15_pred<0, (outs),
                                   (ins (vlepred $BIBO, $CR):$cond,
                                        vlebrtarget15:$BD15),
                                   "e_b${cond:cc} ${cond:reg}, $BD15">;
let isCall = 1, hasSideEffects = 0, Defs = [LR], Uses = [RM] in {
def E_BL : VLEForm_BD24<1, (outs), (ins vlebrtarget24:$BD24), "e_bl $BD24">;
let Defs = [LR, CTR], Uses = [CTR, RM] in
def E_BCL : VLEForm_BD15<1, (outs),
                         (ins u2imm:$BO32, vlecrbitrc:$BI32,
                              vlebrtarget15:$BD15),
                         "e_bcl $BO32, $BI32, $BD15">;
let isCodeGenOnly = 1 in
def E_BCCL : VLEForm_BD15_pred<1, (outs),
                               (ins (vlepred $BIBO, $CR):$cond,
                                    vlebrtarget15:$BD15),
                               "e_b${cond:cc}l ${cond:reg}, $BD15">;
}

//===----------------------------------------------------------------------===//
// 32-bit loads and stores (D and D8 forms)
//===----------------------------------------------------------------------===//

let hasSideEffects = 0 in {
// e_lbz, e_stb, e_lha, e_lwz, e_stw, e_lhz, e_sth (VLEPEM ch. 3; Table B-3:
// 30000000-5C000000). The D form has the Book E D-form layout.
let mayLoad = 1 in {
def E_LBZ : DForm_1<12, (outs gprc:$RST), (ins (memri $D, $RA):$addr),
                    "e_lbz $RST, $addr", IIC_LdStLoad, []>;
def E_LHA : DForm_1<14, (outs gprc:$RST), (ins (memri $D, $RA):$addr),
                    "e_lha $RST, $addr", IIC_LdStLHA, []>;
def E_LWZ : DForm_1<20, (outs gprc:$RST), (ins (memri $D, $RA):$addr),
                    "e_lwz $RST, $addr", IIC_LdStLoad, []>;
def E_LHZ : DForm_1<22, (outs gprc:$RST), (ins (memri $D, $RA):$addr),
                    "e_lhz $RST, $addr", IIC_LdStLoad, []>;
}
let mayStore = 1 in {
def E_STB : DForm_1<13, (outs), (ins gprc:$RST, (memri $D, $RA):$addr),
                    "e_stb $RST, $addr", IIC_LdStStore, []>;
def E_STW : DForm_1<21, (outs), (ins gprc:$RST, (memri $D, $RA):$addr),
                    "e_stw $RST, $addr", IIC_LdStStore, []>;
def E_STH : DForm_1<23, (outs), (ins gprc:$RST, (memri $D, $RA):$addr),
                    "e_sth $RST, $addr", IIC_LdStStore, []>;
}

// e_lbzu, e_lhzu, e_lwzu, e_lhau, e_stbu, e_sthu, e_stwu (VLEPEM ch. 3;
// Table B-3: 18000000-18000600). rA = 0 or rA = rD are invalid forms
// (VLEPEM 2.4.1).
let mayLoad = 1 in {
def E_LBZU : VLEForm_D8<0x00, (outs gprc:$RST, ptr_rc_nor0:$ea_result),
                        (ins (vlememd8 $D8, $RA):$addr), "e_lbzu $RST, $addr",
                        IIC_LdStLoadUpd>, RegConstraint<"$RA = $ea_result">;
def E_LHZU : VLEForm_D8<0x01, (outs gprc:$RST, ptr_rc_nor0:$ea_result),
                        (ins (vlememd8 $D8, $RA):$addr), "e_lhzu $RST, $addr",
                        IIC_LdStLoadUpd>, RegConstraint<"$RA = $ea_result">;
def E_LWZU : VLEForm_D8<0x02, (outs gprc:$RST, ptr_rc_nor0:$ea_result),
                        (ins (vlememd8 $D8, $RA):$addr), "e_lwzu $RST, $addr",
                        IIC_LdStLoadUpd>, RegConstraint<"$RA = $ea_result">;
def E_LHAU : VLEForm_D8<0x03, (outs gprc:$RST, ptr_rc_nor0:$ea_result),
                        (ins (vlememd8 $D8, $RA):$addr), "e_lhau $RST, $addr",
                        IIC_LdStLHAU>, RegConstraint<"$RA = $ea_result">;
}
let mayStore = 1 in {
def E_STBU : VLEForm_D8<0x04, (outs ptr_rc_nor0:$ea_res),
                        (ins gprc:$RST, (vlememd8 $D8, $RA):$addr),
                        "e_stbu $RST, $addr", IIC_LdStSTU>,
             RegConstraint<"$RA = $ea_res">;
def E_STHU : VLEForm_D8<0x05, (outs ptr_rc_nor0:$ea_res),
                        (ins gprc:$RST, (vlememd8 $D8, $RA):$addr),
                        "e_sthu $RST, $addr", IIC_LdStSTU>,
             RegConstraint<"$RA = $ea_res">;
def E_STWU : VLEForm_D8<0x06, (outs ptr_rc_nor0:$ea_res),
                        (ins gprc:$RST, (vlememd8 $D8, $RA):$addr),
                        "e_stwu $RST, $addr", IIC_LdStSTU>,
             RegConstraint<"$RA = $ea_res">;
}

// e_lmw, e_stmw (VLEPEM ch. 3; Table B-3: 18000800, 18000900) load or store
// GPR(rD) through GPR(31).
let mayLoad = 1 in
def E_LMW : VLEForm_D8<0x08, (outs gprc:$RST), (ins (vlememd8 $D8, $RA):$addr),
                       "e_lmw $RST, $addr", IIC_LdStLMW>;
let mayStore = 1 in
def E_STMW : VLEForm_D8<0x09, (outs),
                        (ins gprc:$RST, (vlememd8 $D8, $RA):$addr),
                        "e_stmw $RST, $addr", IIC_LdStLMW>;
}

//===----------------------------------------------------------------------===//
// 32-bit arithmetic and logical instructions (D and SCI8 forms)
//===----------------------------------------------------------------------===//

let hasSideEffects = 0 in {
// e_add16i (VLEPEM ch. 3; Table B-3: 1C000000): GPR(RD) <- GPR(RA) + EXTS(SI).
// RA = 0 is not a special case.
def E_ADD16I : DForm_2<7, (outs gprc:$RST), (ins gprc:$RA, vleadd16iimm:$D),
                       "e_add16i $RST, $RA, $D", IIC_IntSimple, []>;

// e_addi[.], e_addic[.], e_mulli, e_subfic[.] (VLEPEM ch. 3; Table B-3:
// 18008000-1800B000). e_addic[.] and e_subfic[.] set CA (VLEPEM 2.4.4).
def E_ADDI : VLEForm_SCI8<0x10, (outs gprc:$RST),
                          (ins gprc:$RA, vlesci8:$SCI8),
                          "e_addi $RST, $RA, $SCI8", IIC_IntSimple>;
let Defs = [CR0] in
def E_ADDI_rec : VLEForm_SCI8<0x11, (outs gprc:$RST),
                              (ins gprc:$RA, vlesci8:$SCI8),
                              "e_addi. $RST, $RA, $SCI8", IIC_IntGeneral>;
let Defs = [CARRY] in
def E_ADDIC : VLEForm_SCI8<0x12, (outs gprc:$RST),
                           (ins gprc:$RA, vlesci8:$SCI8),
                           "e_addic $RST, $RA, $SCI8", IIC_IntGeneral>;
let Defs = [CARRY, CR0] in
def E_ADDIC_rec : VLEForm_SCI8<0x13, (outs gprc:$RST),
                               (ins gprc:$RA, vlesci8:$SCI8),
                               "e_addic. $RST, $RA, $SCI8", IIC_IntGeneral>;
def E_MULLI : VLEForm_SCI8<0x14, (outs gprc:$RST),
                           (ins gprc:$RA, vlesci8:$SCI8),
                           "e_mulli $RST, $RA, $SCI8", IIC_IntMulLI>;
let Defs = [CARRY] in
def E_SUBFIC : VLEForm_SCI8<0x16, (outs gprc:$RST),
                            (ins gprc:$RA, vlesci8:$SCI8),
                            "e_subfic $RST, $RA, $SCI8", IIC_IntGeneral>;
let Defs = [CARRY, CR0] in
def E_SUBFIC_rec : VLEForm_SCI8<0x17, (outs gprc:$RST),
                                (ins gprc:$RA, vlesci8:$SCI8),
                                "e_subfic. $RST, $RA, $SCI8", IIC_IntGeneral>;

// e_andi[.], e_ori[.], e_xori[.] (VLEPEM ch. 3; Table B-3: 1800C000-1800E000).
// The logical forms read RS (bits 6:10) and write RA (bits 11:15).
def E_ANDI : VLEForm_SCI8<0x18, (outs gprc:$RA),
                          (ins gprc:$RST, vlesci8:$SCI8),
                          "e_andi $RA, $RST, $SCI8", IIC_IntGeneral>;
let Defs = [CR0] in
def E_ANDI_rec : VLEForm_SCI8<0x19, (outs gprc:$RA),
                              (ins gprc:$RST, vlesci8:$SCI8),
                              "e_andi. $RA, $RST, $SCI8", IIC_IntGeneral>;
def E_ORI : VLEForm_SCI8<0x1A, (outs gprc:$RA), (ins gprc:$RST, vlesci8:$SCI8),
                         "e_ori $RA, $RST, $SCI8", IIC_IntSimple>;
let Defs = [CR0] in
def E_ORI_rec : VLEForm_SCI8<0x1B, (outs gprc:$RA),
                             (ins gprc:$RST, vlesci8:$SCI8),
                             "e_ori. $RA, $RST, $SCI8", IIC_IntGeneral>;
def E_XORI : VLEForm_SCI8<0x1C, (outs gprc:$RA),
                          (ins gprc:$RST, vlesci8:$SCI8),
                          "e_xori $RA, $RST, $SCI8", IIC_IntSimple>;
let Defs = [CR0] in
def E_XORI_rec : VLEForm_SCI8<0x1D, (outs gprc:$RA),
                              (ins gprc:$RST, vlesci8:$SCI8),
                              "e_xori. $RA, $RST, $SCI8", IIC_IntGeneral>;
}

//===----------------------------------------------------------------------===//
// 32-bit compares (SCI8 and X forms)
//===----------------------------------------------------------------------===//

let hasSideEffects = 0 in {
// e_cmpi, e_cmpli (VLEPEM ch. 3; Table B-3: 1800A800, 1880A800) set one of
// CR0-CR3 (VLEPEM 2.3.1.1.1).
def E_CMPI : VLEForm_SCI8_cmp<0b000, "e_cmpi $BF, $RA, $SCI8">;
def E_CMPLI : VLEForm_SCI8_cmp<0b001, "e_cmpli $BF, $RA, $SCI8">;

// e_cmph, e_cmphl (VLEPEM ch. 3; Table B-3: 7C00001C, 7C00005C) compare the
// low-order halfwords and set any CR field.
def E_CMPH : XForm_16_ext<31, 14, (outs crrc:$BF), (ins gprc:$RA, gprc:$RB),
                          "e_cmph $BF, $RA, $RB", IIC_IntCompare>;
def E_CMPHL : XForm_16_ext<31, 46, (outs crrc:$BF), (ins gprc:$RA, gprc:$RB),
                           "e_cmphl $BF, $RA, $RB", IIC_IntCompare>;
}

//===----------------------------------------------------------------------===//
// 32-bit rotates and shifts (M and X forms)
//===----------------------------------------------------------------------===//

let hasSideEffects = 0 in {
// e_rlwimi, e_rlwinm (VLEPEM ch. 3; Table B-3: 74000000, 74000001).
def E_RLWIMI : VLEForm_M<0, (outs gprc:$RA),
                         (ins gprc:$RAi, gprc:$RS, u5imm:$SH, u5imm:$MB,
                              u5imm:$ME),
                         "e_rlwimi $RA, $RS, $SH, $MB, $ME", IIC_IntRotate>,
               RegConstraint<"$RAi = $RA">;
def E_RLWINM : VLEForm_M<1, (outs gprc:$RA),
                         (ins gprc:$RS, u5imm:$SH, u5imm:$MB, u5imm:$ME),
                         "e_rlwinm $RA, $RS, $SH, $MB, $ME", IIC_IntGeneral>;

// e_slwi[.], e_rlw[.], e_rlwi[.], e_srwi[.] (VLEPEM ch. 3; Table B-3:
// 7C000070, 7C000230, 7C000270, 7C000470).
def E_SLWI : XForm_10<31, 56, (outs gprc:$RA), (ins gprc:$RST, u5imm:$RB),
                      "e_slwi $RA, $RST, $RB", IIC_IntShift, []>;
def E_RLW : XForm_6<31, 280, (outs gprc:$RA), (ins gprc:$RST, gprc:$RB),
                    "e_rlw $RA, $RST, $RB", IIC_IntRotate, []>;
def E_RLWI : XForm_10<31, 312, (outs gprc:$RA), (ins gprc:$RST, u5imm:$RB),
                      "e_rlwi $RA, $RST, $RB", IIC_IntRotate, []>;
def E_SRWI : XForm_10<31, 568, (outs gprc:$RA), (ins gprc:$RST, u5imm:$RB),
                      "e_srwi $RA, $RST, $RB", IIC_IntShift, []>;
let Defs = [CR0] in {
def E_SLWI_rec : XForm_10<31, 56, (outs gprc:$RA), (ins gprc:$RST, u5imm:$RB),
                          "e_slwi. $RA, $RST, $RB", IIC_IntShift, []>,
                 isRecordForm;
def E_RLW_rec : XForm_6<31, 280, (outs gprc:$RA), (ins gprc:$RST, gprc:$RB),
                        "e_rlw. $RA, $RST, $RB", IIC_IntRotate, []>,
                isRecordForm;
def E_RLWI_rec : XForm_10<31, 312, (outs gprc:$RA), (ins gprc:$RST, u5imm:$RB),
                          "e_rlwi. $RA, $RST, $RB", IIC_IntRotate, []>,
                 isRecordForm;
def E_SRWI_rec : XForm_10<31, 568, (outs gprc:$RA), (ins gprc:$RST, u5imm:$RB),
                          "e_srwi. $RA, $RST, $RB", IIC_IntShift, []>,
                 isRecordForm;
}
}

//===----------------------------------------------------------------------===//
// 32-bit condition register instructions (XL form)
//===----------------------------------------------------------------------===//

let hasSideEffects = 0 in {
// e_mcrf (VLEPEM ch. 3; Table B-3: 7C000020).
def E_MCRF : XLForm_3<31, 16, (outs crrc:$BF), (ins crrc:$BFA),
                      "e_mcrf $BF, $BFA", IIC_BrMCR>;

// e_crnor, e_crandc, e_crxor, e_crnand, e_crand, e_creqv, e_crorc, e_cror
// (VLEPEM ch. 3; Table B-3: 7C000042-7C000382). They name any CR bit.
multiclass VLECRLogical<bits<10> xo, string mnemonic> {
  def NAME : XLForm_1<31, xo, (outs crbitrc:$CRD),
                      (ins crbitrc:$CRA, crbitrc:$CRB),
                      mnemonic # " $CRD, $CRA, $CRB", IIC_BrCR, []>;
}
defm E_CRNOR : VLECRLogical<33, "e_crnor">;
defm E_CRANDC : VLECRLogical<129, "e_crandc">;
defm E_CRXOR : VLECRLogical<193, "e_crxor">;
defm E_CRNAND : VLECRLogical<225, "e_crnand">;
defm E_CRAND : VLECRLogical<257, "e_crand">;
defm E_CREQV : VLECRLogical<289, "e_creqv">;
defm E_CRORC : VLECRLogical<417, "e_crorc">;
defm E_CROR : VLECRLogical<449, "e_cror">;
}

//===----------------------------------------------------------------------===//
// 32-bit immediate instructions (I16A, I16L and LI20 forms)
//===----------------------------------------------------------------------===//

let hasSideEffects = 0 in {
// e_add2i., e_add2is, e_cmp16i, e_mull2i, e_cmpl16i, e_cmph16i, e_cmphl16i
// (VLEPEM ch. 3; Table B-3: 70008800-7000B800). The two-operand forms
// update RA; the compares set CR0.
let Defs = [CR0] in
def E_ADD2I_rec : VLEForm_I16A<0x11, (outs gprc:$RA),
                               (ins gprc:$RAi, vles16imm16d:$IMM),
                               "e_add2i. $RA, $IMM", IIC_IntGeneral>,
                  RegConstraint<"$RAi = $RA">;
def E_ADD2IS : VLEForm_I16A<0x12, (outs gprc:$RA),
                            (ins gprc:$RAi, vles16imm16d:$IMM),
                            "e_add2is $RA, $IMM", IIC_IntSimple>,
               RegConstraint<"$RAi = $RA">;
let Defs = [CR0] in
def E_CMP16I : VLEForm_I16A<0x13, (outs), (ins gprc:$RA, vles16imm16d:$IMM),
                            "e_cmp16i $RA, $IMM", IIC_IntCompare>;
def E_MULL2I : VLEForm_I16A<0x14, (outs gprc:$RA),
                            (ins gprc:$RAi, vles16imm16d:$IMM),
                            "e_mull2i $RA, $IMM", IIC_IntMulLI>,
               RegConstraint<"$RAi = $RA">;
let Defs = [CR0] in {
def E_CMPL16I : VLEForm_I16A<0x15, (outs), (ins gprc:$RA, vleu16imm16d:$IMM),
                             "e_cmpl16i $RA, $IMM", IIC_IntCompare>;
def E_CMPH16I : VLEForm_I16A<0x16, (outs), (ins gprc:$RA, vles16imm16d:$IMM),
                             "e_cmph16i $RA, $IMM", IIC_IntCompare>;
def E_CMPHL16I : VLEForm_I16A<0x17, (outs),
                              (ins gprc:$RA, vleu16imm16d:$IMM),
                              "e_cmphl16i $RA, $IMM", IIC_IntCompare>;
}

// e_or2i, e_and2i., e_or2is, e_lis, e_and2is. (VLEPEM ch. 3; Table B-3:
// 7000C000-7000E800).
def E_OR2I : VLEForm_I16L<0x18, (outs gprc:$RT),
                          (ins gprc:$RTi, vleu16imm16a:$IMM),
                          "e_or2i $RT, $IMM", IIC_IntSimple>,
             RegConstraint<"$RTi = $RT">;
let Defs = [CR0] in
def E_AND2I_rec : VLEForm_I16L<0x19, (outs gprc:$RT),
                               (ins gprc:$RTi, vleu16imm16a:$IMM),
                               "e_and2i. $RT, $IMM", IIC_IntGeneral>,
                  RegConstraint<"$RTi = $RT">;
def E_OR2IS : VLEForm_I16L<0x1A, (outs gprc:$RT),
                           (ins gprc:$RTi, vleu16imm16a:$IMM),
                           "e_or2is $RT, $IMM", IIC_IntSimple>,
              RegConstraint<"$RTi = $RT">;
let isReMaterializable = 1, isAsCheapAsAMove = 1, isMoveImm = 1 in
def E_LIS : VLEForm_I16L<0x1C, (outs gprc:$RT), (ins vleu16imm16a:$IMM),
                         "e_lis $RT, $IMM", IIC_IntSimple>;
let Defs = [CR0] in
def E_AND2IS_rec : VLEForm_I16L<0x1D, (outs gprc:$RT),
                                (ins gprc:$RTi, vleu16imm16a:$IMM),
                                "e_and2is. $RT, $IMM", IIC_IntGeneral>,
                   RegConstraint<"$RTi = $RT">;

// e_li (VLEPEM ch. 3; Table B-3: 70000000).
let isReMaterializable = 1, isAsCheapAsAMove = 1, isMoveImm = 1 in
def E_LI : VLEForm_LI20<(outs gprc:$RT), (ins vles20imm:$LI20),
                        "e_li $RT, $LI20", IIC_IntSimple>;
}

//===----------------------------------------------------------------------===//
// e200z4 and e200z7 additions
//===----------------------------------------------------------------------===//

// Volatile Context Save/Restore (e200z4 RM 3.15, Table 3-4; e200z7 RM 3.14):
// D8 form with bits 6:10 selecting the register set and XO 0x10 (load) or
// 0x11 (store). The GPR form transfers r0 and r3-r12, the SPR form CR, LR,
// CTR and XER, and the others the save/restore register pairs.
class VLEForm_D8_volatile<bits<5> set, bits<8> xo, dag OOL, dag IOL,
                          string asmstr>
    : I<6, OOL, IOL, asmstr, IIC_LdStLMW>, MemriOp {
  bits<5> RA;
  bits<8> D8;

  let Inst{6...10} = set;
  let Inst{11...15} = RA;
  let Inst{16...23} = xo;
  let Inst{24...31} = D8;
}

multiclass VLEVolatileContext<bits<5> set, string regs> {
  let mayLoad = 1 in
  def E_LMV # NAME : VLEForm_D8_volatile<set, 0x10, (outs),
                                          (ins (vlememd8 $D8, $RA):$addr),
                                          "e_lmv" # regs # "w $addr">;
  let mayStore = 1 in
  def E_STMV # NAME : VLEForm_D8_volatile<set, 0x11, (outs),
                                           (ins (vlememd8 $D8, $RA):$addr),
                                           "e_stmv" # regs # "w $addr">;
}

let Predicates = [HasVLE, HasVolatileContext], hasSideEffects = 1 in {
defm GPRW : VLEVolatileContext<0, "gpr">;
defm SPRW : VLEVolatileContext<1, "spr">;
defm SRRW : VLEVolatileContext<4, "srr">;
defm CSRRW : VLEVolatileContext<5, "csrr">;
defm DSRRW : VLEVolatileContext<6, "dsrr">;
defm MCSRRW : VLEVolatileContext<7, "mcsrr">;
}

// e_dnh (e200z4 RM 3.11.1; e200z7 RM 3.10.1): Debug Notify Halt in VLE pages.
let Predicates = [HasVLE, HasDNH], hasSideEffects = 1 in
def E_DNH : XFXForm_DUI<31, 97, (outs), (ins u5imm:$DUI, u10imm:$DUIS),
                        "e_dnh $DUI, $DUIS", IIC_BrB>;

// e_sc ELEV (Power ISA 2.07B Book VLE 4.3, ESC form): primary opcode 31,
// ELEV in bits 16:20 and extended opcode 36. ELEV values above 1 are
// reserved and bits 16:19 are treated as reserved, so ELEV is bit 20; without
// Embedded.Hypervisor the instruction behaves as if ELEV = 0.
let Predicates = [HasVLE, HasVLESC], hasSideEffects = 1 in
def E_SC : I<31, (outs), (ins u1imm:$ELEV), "e_sc $ELEV", IIC_SprSC> {
  bits<1> ELEV;
  let Inst{6...19} = 0;
  let Inst{20} = ELEV;
  let Inst{21...30} = 36;
  let Inst{31} = 0;
}

} // DecoderNamespace = "VLE", Predicates = [HasVLE], VLE = 1

// se_dnh (e200z4 RM 3.11.1; e200z7 RM 3.10.1).
let Predicates = [HasVLE, HasDNH], hasSideEffects = 1 in
def SE_DNH : VLEForm_C<0x000F, "se_dnh", IIC_BrB>;

//===----------------------------------------------------------------------===//
// 16-bit branches (BD8 form)
//===----------------------------------------------------------------------===//

// se_b[l], se_bc (VLEPEM ch. 3; Table B-3: E800, E000). se_bc tests a bit of
// CR0. With LK = 1, CIA + 2 is placed into the LR (VLEPEM 2.1.2).
let isBranch = 1, isTerminator = 1, hasSideEffects = 0 in {
let isBarrier = 1 in
def SE_B : VLEForm_BD8_b<0, (outs), (ins vlebrtarget8:$BD8), "se_b $BD8">;
def SE_BC : VLEForm_BD8_bc<(outs),
                           (ins u1imm:$BO16, vlecr0bitrc:$BI16,
                                vlebrtarget8:$BD8),
                           "se_bc $BO16, $BI16, $BD8">;
}
let isCall = 1, hasSideEffects = 0, Defs = [LR], Uses = [RM] in
def SE_BL : VLEForm_BD8_b<1, (outs), (ins vlebrtarget8:$BD8), "se_bl $BD8">;

//===----------------------------------------------------------------------===//
// Simplified branch mnemonics (VLEPIM Rev. 1, Appendix A.4 and A.5)
//===----------------------------------------------------------------------===//

let Predicates = [HasVLE] in {
// e_b<cond>[l] [crS,] target and se_b<cond> target (VLEPIM Tables A-13 to
// A-15). crS defaults to CR0 and must be CR0 for the 16-bit form. The printer
// writes these forms itself, so the aliases are parse-only.
multiclass VLEBranchMnemonic<string cond, int bibo, bit bo16, Register cr0bit> {
  def : InstAlias<"e_b" # cond # " $cc, $dst",
                  (E_BCC (vlepred bibo, vlecrrc:$cc), vlebrtarget15:$dst), 0>;
  def : InstAlias<"e_b" # cond # " $dst",
                  (E_BCC (vlepred bibo, CR0), vlebrtarget15:$dst), 0>;
  def : InstAlias<"e_b" # cond # "l $cc, $dst",
                  (E_BCCL (vlepred bibo, vlecrrc:$cc), vlebrtarget15:$dst), 0>;
  def : InstAlias<"e_b" # cond # "l $dst",
                  (E_BCCL (vlepred bibo, CR0), vlebrtarget15:$dst), 0>;
  def : InstAlias<"se_b" # cond # " $dst",
                  (SE_BC bo16, cr0bit, vlebrtarget8:$dst), 0>;
}
defm : VLEBranchMnemonic<"lt", 12, 1, CR0LT>;
defm : VLEBranchMnemonic<"le", 36, 0, CR0GT>;
defm : VLEBranchMnemonic<"eq", 76, 1, CR0EQ>;
defm : VLEBranchMnemonic<"ge", 4, 0, CR0LT>;
defm : VLEBranchMnemonic<"gt", 44, 1, CR0GT>;
defm : VLEBranchMnemonic<"nl", 4, 0, CR0LT>;
defm : VLEBranchMnemonic<"ne", 68, 0, CR0EQ>;
defm : VLEBranchMnemonic<"ng", 36, 0, CR0GT>;
defm : VLEBranchMnemonic<"so", 108, 1, CR0UN>;
defm : VLEBranchMnemonic<"ns", 100, 0, CR0UN>;
defm : VLEBranchMnemonic<"un", 108, 1, CR0UN>;
defm : VLEBranchMnemonic<"nu", 100, 0, CR0UN>;

// e_bdnz[l], e_bdz[l] (VLEPIM Table A-23): BO32 2 and 3 with no CR bit.
def : InstAlias<"e_bdnz $dst", (E_BC 2, CR0LT, vlebrtarget15:$dst), 0>;
def : InstAlias<"e_bdnzl $dst", (E_BCL 2, CR0LT, vlebrtarget15:$dst), 0>;
def : InstAlias<"e_bdz $dst", (E_BC 3, CR0LT, vlebrtarget15:$dst), 0>;
def : InstAlias<"e_bdzl $dst", (E_BCL 3, CR0LT, vlebrtarget15:$dst), 0>;

// e_bt[l], e_bf[l], se_bt, se_bf (VLEPIM Table A-23).
def : InstAlias<"e_bt $bi, $dst",
                (E_BC 1, vlecrbitrc:$bi, vlebrtarget15:$dst), 0>;
def : InstAlias<"e_bf $bi, $dst",
                (E_BC 0, vlecrbitrc:$bi, vlebrtarget15:$dst), 0>;
def : InstAlias<"e_btl $bi, $dst",
                (E_BCL 1, vlecrbitrc:$bi, vlebrtarget15:$dst), 0>;
def : InstAlias<"e_bfl $bi, $dst",
                (E_BCL 0, vlecrbitrc:$bi, vlebrtarget15:$dst), 0>;
def : InstAlias<"se_bt $bi, $dst",
                (SE_BC 1, vlecr0bitrc:$bi, vlebrtarget8:$dst), 0>;
def : InstAlias<"se_bf $bi, $dst",
                (SE_BC 0, vlecr0bitrc:$bi, vlebrtarget8:$dst), 0>;

// se_nop and e_nop (VLEPIM Rev. 1, A.9.1 and Table A-23). In VLE code nop is
// se_nop, as with GNU as -mvle.
def : InstAlias<"se_nop", (SE_OR R0, R0)>;
def : InstAlias<"e_nop", (E_ORI R0, R0, 0)>;

// e_sc with no operand is e_sc 0 (Power ISA 2.07B Book VLE 4.3, Programming
// Note), as sc is sc 0.
let Predicates = [HasVLE, HasVLESC] in
def : InstAlias<"e_sc", (E_SC 0)>;
def : InstAlias<"nop", (SE_OR R0, R0), 0>;

// VLE code reads the time base with mfspr: VLEPEM Table B-3 has no mftb, and
// mftb and mftbu are extended mnemonics for mfspr 268 and 269 (Power ISA
// 2.07B, Table 134; e200z4 RM, Table 2-15).
def : InstAlias<"mftb $Rx", (MFSPR gprc:$Rx, 268), 0>;
def : InstAlias<"mftbl $Rx", (MFSPR gprc:$Rx, 268), 0>;
def : InstAlias<"mftbu $Rx", (MFSPR gprc:$Rx, 269), 0>;
} // Predicates = [HasVLE]

//===----------------------------------------------------------------------===//
// Other simplified mnemonics (VLEPIM Rev. 1, Appendix A and Table A-23)
//===----------------------------------------------------------------------===//

// Assembler pseudos whose operands the asm parser computes before emitting
// the real instruction (PPCAsmParser::processInstruction).
class VLEAsmPseudo<string asm, dag iops> : PPCAsmPseudo<asm, iops> {
  let Predicates = [HasVLE];
}

// Rotate and shift (VLEPIM A.3, Table A-23).
def E_ROTRWI : VLEAsmPseudo<"e_rotrwi $rA, $rS, $n",
                            (ins gprc:$rA, gprc:$rS, u5imm:$n)>;
def E_CLRRWI : VLEAsmPseudo<"e_clrrwi $rA, $rS, $n",
                            (ins gprc:$rA, gprc:$rS, u5imm:$n)>;
def E_EXTLWI : VLEAsmPseudo<"e_extlwi $rA, $rS, $n, $b",
                            (ins gprc:$rA, gprc:$rS, u5imm:$n, u5imm:$b)>;
def E_EXTRWI : VLEAsmPseudo<"e_extrwi $rA, $rS, $n, $b",
                            (ins gprc:$rA, gprc:$rS, u5imm:$n, u5imm:$b)>;
def E_INSLWI : VLEAsmPseudo<"e_inslwi $rA, $rS, $n, $b",
                            (ins gprc:$rA, gprc:$rS, u5imm:$n, u5imm:$b)>;
def E_INSRWI : VLEAsmPseudo<"e_insrwi $rA, $rS, $n, $b",
                            (ins gprc:$rA, gprc:$rS, u5imm:$n, u5imm:$b)>;
def E_CLRLSLWI : VLEAsmPseudo<"e_clrlslwi $rA, $rS, $b, $n",
                              (ins gprc:$rA, gprc:$rS, u5imm:$b, u5imm:$n)>;

// Subtract immediate (VLEPIM A.2.1, Table A-1): the add immediate forms with
// the value negated.
def E_SUB16I : VLEAsmPseudo<"e_sub16i $rD, $rA, $imm",
                            (ins gprc:$rD, gprc:$rA, s16imm:$imm)>;
def E_SUB2I_rec : VLEAsmPseudo<"e_sub2i. $rA, $imm",
                               (ins gprc:$rA, s16imm:$imm)>;
def E_SUB2IS : VLEAsmPseudo<"e_sub2is $rA, $imm", (ins gprc:$rA, s16imm:$imm)>;
def E_SUBI : VLEAsmPseudo<"e_subi $rD, $rA, $imm",
                          (ins gprc:$rD, gprc:$rA, s32imm:$imm)>;
def E_SUBIC : VLEAsmPseudo<"e_subic $rD, $rA, $imm",
                           (ins gprc:$rD, gprc:$rA, s32imm:$imm)>;
def E_SUBIC_rec : VLEAsmPseudo<"e_subic. $rD, $rA, $imm",
                               (ins gprc:$rD, gprc:$rA, s32imm:$imm)>;

// Compare word (VLEPIM A.6, Table A-18): CR0 uses the 16-bit immediate forms
// and the other fields the SCI8 forms.
def E_CMPWI : VLEAsmPseudo<"e_cmpwi $cr, $rA, $imm",
                           (ins vlecrrc:$cr, gprc:$rA, s32imm:$imm)>;
def E_CMPLWI : VLEAsmPseudo<"e_cmplwi $cr, $rA, $imm",
                            (ins vlecrrc:$cr, gprc:$rA, s32imm:$imm)>;

// Load address (VLEPIM A.9.2): e_la rD,d(rA) is e_add16i rD,rA,d.
def E_LA : VLEAsmPseudo<"e_la $rD, $addr",
                        (ins gprc:$rD, (memri $d, $rA):$addr)> {
  let TSFlags{10} = 1; // MemriOp: the operand is written d(rA).
}

let Predicates = [HasVLE] in {
def : InstAlias<"e_rotlwi $rA, $rS, $n",
                (E_RLWINM gprc:$rA, gprc:$rS, u5imm:$n, 0, 31), 0>;
def : InstAlias<"e_clrlwi $rA, $rS, $n",
                (E_RLWINM gprc:$rA, gprc:$rS, 0, u5imm:$n, 31), 0>;
def : InstAlias<"e_cmpwi $rA, $imm",
                (E_CMP16I gprc:$rA, vles16imm16d:$imm), 0>;
def : InstAlias<"e_cmplwi $rA, $imm",
                (E_CMPL16I gprc:$rA, vleu16imm16d:$imm), 0>;
}

//===----------------------------------------------------------------------===//
// Code generation pseudos
//===----------------------------------------------------------------------===//

// The fence after an acquire load, as CFENCE: compare the loaded value with
// itself, branch on the result to the next instruction, then isync. VLE branch
// conditionals test only CR0-CR3 (VLEPEM 2.3.2), so this one uses CR0 where
// CFENCE uses CR7.
let Defs = [CR0], Itinerary = IIC_LdStSync in
def CFENCE_VLE : PPCPostRAExpPseudo<(outs), (ins gprc:$cr)>;
