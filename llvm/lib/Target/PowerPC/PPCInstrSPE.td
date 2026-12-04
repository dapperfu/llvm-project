//=======-- PPCInstrSPE.td - The PowerPC SPE Extension -*- tablegen -*-=======//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// This file describes the Signal Processing Engine extension to
// the PowerPC instruction set.
//
//===----------------------------------------------------------------------===//

class EFXForm_1<bits<11> xo, dag OOL, dag IOL, string asmstr,
               InstrItinClass itin, list<dag> pattern> :
               I<4, OOL, IOL, asmstr, itin> {
  bits<5> RT;
  bits<5> RA;
  bits<5> RB;

  let Pattern = pattern;

  let Inst{6...10}  = RT;
  let Inst{11...15} = RA;
  let Inst{16...20} = RB;
  let Inst{21...31} = xo;
}

class EFXForm_2<bits<11> xo, dag OOL, dag IOL, string asmstr,
               InstrItinClass itin, list<dag> pattern> :
               EFXForm_1<xo, OOL, IOL, asmstr, itin, pattern> {
  let RB = 0;
}

class EFXForm_2a<bits<11> xo, dag OOL, dag IOL, string asmstr,
               InstrItinClass itin, list<dag> pattern> :
               EFXForm_1<xo, OOL, IOL, asmstr, itin, pattern> {
  let RA = 0;
}

class EFXForm_3<bits<11> xo, dag OOL, dag IOL, string asmstr,
              InstrItinClass itin> :
              I<4, OOL, IOL, asmstr, itin> {
  bits<3> crD;
  bits<5> RA;
  bits<5> RB;

  let Inst{6...8}  = crD;
  let Inst{9...10}  = 0;
  let Inst{11...15} = RA;
  let Inst{16...20} = RB;
  let Inst{21...31} = xo;
}

class EVXForm_1<bits<11> xo, dag OOL, dag IOL, string asmstr,
               InstrItinClass itin, list<dag> pattern> :
               I<4, OOL, IOL, asmstr, itin> {
  bits<5> RT;
  bits<5> RA;
  bits<5> RB;

  let Pattern = pattern;

  let Inst{6...10}  = RT;
  let Inst{11...15} = RA;
  let Inst{16...20} = RB;
  let Inst{21...31} = xo;
}

class EVXForm_2<bits<11> xo, dag OOL, dag IOL, string asmstr,
               InstrItinClass itin, list<dag> pattern> :
               EVXForm_1<xo, OOL, IOL, asmstr, itin, pattern> {
  let RB = 0;
}

class EVXForm_2a<bits<11> xo, dag OOL, dag IOL, string asmstr,
               InstrItinClass itin, list<dag> pattern> :
               EVXForm_1<xo, OOL, IOL, asmstr, itin, pattern> {
  let RA = 0;
}

class EVXForm_3<bits<11> xo, dag OOL, dag IOL, string asmstr,
              InstrItinClass itin, list<dag> pattern> :
              I<4, OOL, IOL, asmstr, itin> {
  bits<3> crD;
  bits<5> RA;
  bits<5> RB;

  let Pattern = pattern;

  let Inst{6...8}  = crD;
  let Inst{9...10}  = 0;
  let Inst{11...15} = RA;
  let Inst{16...20} = RB;
  let Inst{21...31} = xo;
}

class EVXForm_4<bits<8> xo, dag OOL, dag IOL, string asmstr,
               InstrItinClass itin, list<dag> pattern> :
               I<4, OOL, IOL, asmstr, itin> {
  bits<3> crD;
  bits<5> RA;
  bits<5> RB;
  bits<5> RT;

  let Pattern = pattern;

  let Inst{6...10}  = RT;
  let Inst{11...15} = RA;
  let Inst{16...20} = RB;
  let Inst{21...28} = xo;
  let Inst{29...31} = crD;
}

class EVXForm_D<bits<11> xo, dag OOL, dag IOL, string asmstr,
               InstrItinClass itin, list<dag> pattern> :
               I<4, OOL, IOL, asmstr, itin>, MemriOp {
  bits<5> RT;
  bits<5> RA;
  bits<5> D;

  let Pattern = pattern;

  let Inst{6...10}  = RT;
  let Inst{11...15} = RA;
  let Inst{16...20} = D;
  let Inst{21...31} = xo;
}

let DecoderNamespace = "SPE", Predicates = [HasSPE] in {

// brinc belongs to the SPE APU, not to the embedded floating point (SPEPEM
// Table B-1; absent from MPC5744P RM Table 15-5).
let Predicates = [HasSPE, HasSPEVector] in
def BRINC          : EVXForm_1<527, (outs gprc:$RT), (ins gprc:$RA, gprc:$RB),
                               "brinc $RT, $RA, $RB", IIC_IntSimple, []>;

// Double-precision floating point: SPE.Embedded Float Scalar Double, absent
// from the single-precision units (FeatureSPFP).
let Predicates = [HasSPE, HasSPEFloatDouble] in {
def EFDABS         : EFXForm_2<740, (outs sperc:$RT), (ins sperc:$RA),
                                "efdabs $RT, $RA", IIC_FPDGeneral,
                                [(set f64:$RT, (fabs f64:$RA))]>;

def EFDADD         : EFXForm_1<736, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                                "efdadd $RT, $RA, $RB", IIC_FPAddSub,
                                [(set f64:$RT, (any_fadd f64:$RA, f64:$RB))]>;

def EFDCFS         : EFXForm_2a<751, (outs sperc:$RT), (ins spe4rc:$RB),
                                "efdcfs $RT, $RB", IIC_FPDGeneral,
                                [(set f64:$RT, (any_fpextend f32:$RB))]>;

def EFDCFSF        : EFXForm_2a<755, (outs sperc:$RT), (ins spe4rc:$RB),
                                "efdcfsf $RT, $RB", IIC_FPDGeneral, []>;

def EFDCFSI        : EFXForm_2a<753, (outs sperc:$RT), (ins gprc:$RB),
                                "efdcfsi $RT, $RB", IIC_FPDGeneral,
                                [(set f64:$RT, (any_sint_to_fp i32:$RB))]>;

def EFDCFSID       : EFXForm_2a<739, (outs sperc:$RT), (ins gprc:$RB),
                                "efdcfsid $RT, $RB", IIC_FPDGeneral,
                                []>;

def EFDCFUF        : EFXForm_2a<754, (outs sperc:$RT), (ins spe4rc:$RB),
                                "efdcfuf $RT, $RB", IIC_FPDGeneral, []>;

def EFDCFUI        : EFXForm_2a<752, (outs sperc:$RT), (ins gprc:$RB),
                                "efdcfui $RT, $RB", IIC_FPDGeneral,
                                [(set f64:$RT, (any_uint_to_fp i32:$RB))]>;

def EFDCFUID       : EFXForm_2a<738, (outs sperc:$RT), (ins gprc:$RB),
                                "efdcfuid $RT, $RB", IIC_FPDGeneral,
                                []>;

let isCompare = 1 in {
def EFDCMPEQ       : EFXForm_3<750, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "efdcmpeq $crD, $RA, $RB", IIC_FPDGeneral>;
def EFDCMPGT       : EFXForm_3<748, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "efdcmpgt $crD, $RA, $RB", IIC_FPDGeneral>;
def EFDCMPLT       : EFXForm_3<749, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "efdcmplt $crD, $RA, $RB", IIC_FPDGeneral>;
}

def EFDCTSF        : EFXForm_2a<759, (outs sperc:$RT), (ins spe4rc:$RB),
                                "efdctsf $RT, $RB", IIC_FPDGeneral, []>;

def EFDCTSI        : EFXForm_2a<757, (outs gprc:$RT), (ins sperc:$RB),
                                "efdctsi $RT, $RB", IIC_FPDGeneral,
                                []>;

def EFDCTSIDZ      : EFXForm_2a<747, (outs gprc:$RT), (ins sperc:$RB),
                                "efdctsidz $RT, $RB", IIC_FPDGeneral,
                                []>;

def EFDCTSIZ       : EFXForm_2a<762, (outs gprc:$RT), (ins sperc:$RB),
                                "efdctsiz $RT, $RB", IIC_FPDGeneral,
                                [(set i32:$RT, (any_fp_to_sint f64:$RB))]>;

def EFDCTUF        : EFXForm_2a<758, (outs sperc:$RT), (ins spe4rc:$RB),
                                "efdctuf $RT, $RB", IIC_FPDGeneral, []>;

def EFDCTUI        : EFXForm_2a<756, (outs gprc:$RT), (ins sperc:$RB),
                                "efdctui $RT, $RB", IIC_FPDGeneral,
                                []>;

def EFDCTUIDZ      : EFXForm_2a<746, (outs gprc:$RT), (ins sperc:$RB),
                                "efdctuidz $RT, $RB", IIC_FPDGeneral,
                                []>;

def EFDCTUIZ       : EFXForm_2a<760, (outs gprc:$RT), (ins sperc:$RB),
                                "efdctuiz $RT, $RB", IIC_FPDGeneral,
                                [(set i32:$RT, (any_fp_to_uint f64:$RB))]>;

def EFDDIV         : EFXForm_1<745, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "efddiv $RT, $RA, $RB", IIC_FPDivD,
                               [(set f64:$RT, (any_fdiv f64:$RA, f64:$RB))]>;

def EFDMUL         : EFXForm_1<744, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "efdmul $RT, $RA, $RB", IIC_FPDGeneral,
                               [(set f64:$RT, (any_fmul f64:$RA, f64:$RB))]>;

def EFDNABS        : EFXForm_2<741, (outs sperc:$RT), (ins sperc:$RA),
                               "efdnabs $RT, $RA", IIC_FPDGeneral,
                               [(set f64:$RT, (fneg (fabs f64:$RA)))]>;

def EFDNEG         : EFXForm_2<742, (outs sperc:$RT), (ins sperc:$RA),
                               "efdneg $RT, $RA", IIC_FPDGeneral,
                               [(set f64:$RT, (fneg f64:$RA))]>;

def EFDSUB         : EFXForm_1<737, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "efdsub $RT, $RA, $RB", IIC_FPDGeneral,
                               [(set f64:$RT, (any_fsub f64:$RA, f64:$RB))]>;

let isCompare = 1 in {
def EFDTSTEQ       : EFXForm_3<766, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "efdtsteq $crD, $RA, $RB", IIC_FPDGeneral>;
def EFDTSTGT       : EFXForm_3<764, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "efdtstgt $crD, $RA, $RB", IIC_FPDGeneral>;
def EFDTSTLT       : EFXForm_3<765, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "efdtstlt $crD, $RA, $RB", IIC_FPDGeneral>;
}
} // Predicates = [HasSPE, HasSPEFloatDouble]

// Single-precision floating point
def EFSABS         : EFXForm_2<708, (outs spe4rc:$RT), (ins spe4rc:$RA),
                                "efsabs $RT, $RA", IIC_FPSGeneral,
                                [(set f32:$RT, (fabs f32:$RA))]>;

def EFSADD         : EFXForm_1<704, (outs spe4rc:$RT), (ins spe4rc:$RA, spe4rc:$RB),
                                "efsadd $RT, $RA, $RB", IIC_FPAddSub,
                                [(set f32:$RT, (any_fadd f32:$RA, f32:$RB))]>;

// efscfd reads a double-precision operand: the e200z4, e200z759n3 and e200z7
// RMs mark it "optional, not implemented" (e200z4 RM Table 6-17) and the
// e200z3 and e200z6 tables do not list it.
let Predicates = [HasSPE, HasSPEFloatDouble] in
def EFSCFD         : EFXForm_2a<719, (outs spe4rc:$RT), (ins sperc:$RB),
                                "efscfd $RT, $RB", IIC_FPSGeneral,
                                [(set f32:$RT, (any_fpround f64:$RB))]>;

def EFSCFSF        : EFXForm_2a<723, (outs spe4rc:$RT), (ins spe4rc:$RB),
                                "efscfsf $RT, $RB", IIC_FPSGeneral, []>;

def EFSCFSI        : EFXForm_2a<721, (outs spe4rc:$RT), (ins gprc:$RB),
                                "efscfsi $RT, $RB", IIC_FPSGeneral,
                                [(set f32:$RT, (any_sint_to_fp i32:$RB))]>;

def EFSCFUF        : EFXForm_2a<722, (outs spe4rc:$RT), (ins spe4rc:$RB),
                                "efscfuf $RT, $RB", IIC_FPSGeneral, []>;

def EFSCFUI        : EFXForm_2a<720, (outs spe4rc:$RT), (ins gprc:$RB),
                                "efscfui $RT, $RB", IIC_FPSGeneral,
                                [(set f32:$RT, (any_uint_to_fp i32:$RB))]>;

let isCompare = 1 in {
def EFSCMPEQ       : EFXForm_3<718, (outs crrc:$crD), (ins spe4rc:$RA, spe4rc:$RB),
                               "efscmpeq $crD, $RA, $RB", IIC_FPCompare>;
def EFSCMPGT       : EFXForm_3<716, (outs crrc:$crD), (ins spe4rc:$RA, spe4rc:$RB),
                               "efscmpgt $crD, $RA, $RB", IIC_FPCompare>;
def EFSCMPLT       : EFXForm_3<717, (outs crrc:$crD), (ins spe4rc:$RA, spe4rc:$RB),
                               "efscmplt $crD, $RA, $RB", IIC_FPCompare>;
}

def EFSCTSF        : EFXForm_2a<727, (outs spe4rc:$RT), (ins spe4rc:$RB),
                                "efsctsf $RT, $RB", IIC_FPSGeneral, []>;

def EFSCTSI        : EFXForm_2a<725, (outs gprc:$RT), (ins spe4rc:$RB),
                                "efsctsi $RT, $RB", IIC_FPSGeneral,
                                []>;

def EFSCTSIZ       : EFXForm_2a<730, (outs gprc:$RT), (ins spe4rc:$RB),
                                "efsctsiz $RT, $RB", IIC_FPSGeneral,
                                [(set i32:$RT, (any_fp_to_sint f32:$RB))]>;

def EFSCTUF        : EFXForm_2a<726, (outs sperc:$RT), (ins spe4rc:$RB),
                                "efsctuf $RT, $RB", IIC_FPSGeneral, []>;

def EFSCTUI        : EFXForm_2a<724, (outs gprc:$RT), (ins spe4rc:$RB),
                                "efsctui $RT, $RB", IIC_FPSGeneral,
                                []>;

def EFSCTUIZ       : EFXForm_2a<728, (outs gprc:$RT), (ins spe4rc:$RB),
                                "efsctuiz $RT, $RB", IIC_FPSGeneral,
                                [(set i32:$RT, (any_fp_to_uint f32:$RB))]>;

def EFSDIV         : EFXForm_1<713, (outs spe4rc:$RT), (ins spe4rc:$RA, spe4rc:$RB),
                               "efsdiv $RT, $RA, $RB", IIC_FPDivD,
                               [(set f32:$RT, (any_fdiv f32:$RA, f32:$RB))]>;

def EFSMUL         : EFXForm_1<712, (outs spe4rc:$RT), (ins spe4rc:$RA, spe4rc:$RB),
                               "efsmul $RT, $RA, $RB", IIC_FPGeneral,
                               [(set f32:$RT, (any_fmul f32:$RA, f32:$RB))]>;

def EFSNABS        : EFXForm_2<709, (outs spe4rc:$RT), (ins spe4rc:$RA),
                               "efsnabs $RT, $RA", IIC_FPGeneral,
                               [(set f32:$RT, (fneg (fabs f32:$RA)))]>;

def EFSNEG         : EFXForm_2<710, (outs spe4rc:$RT), (ins spe4rc:$RA),
                               "efsneg $RT, $RA", IIC_FPGeneral,
                               [(set f32:$RT, (fneg f32:$RA))]>;

def EFSSUB         : EFXForm_1<705, (outs spe4rc:$RT), (ins spe4rc:$RA, spe4rc:$RB),
                               "efssub $RT, $RA, $RB", IIC_FPSGeneral,
                               [(set f32:$RT, (any_fsub f32:$RA, f32:$RB))]>;

let isCompare = 1 in {
def EFSTSTEQ       : EFXForm_3<734, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "efststeq $crD, $RA, $RB", IIC_FPCompare>;
def EFSTSTGT       : EFXForm_3<732, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "efststgt $crD, $RA, $RB", IIC_FPCompare>;
def EFSTSTLT       : EFXForm_3<733, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "efststlt $crD, $RA, $RB", IIC_FPCompare>;
}

// SPE Vector operations
let Predicates = [HasSPE, HasSPEVector] in {

def EVABS          : EVXForm_2<520, (outs sperc:$RT), (ins sperc:$RA),
                               "evabs $RT, $RA", IIC_VecGeneral,
                               []>;

// evaddiw rD,rB,UIMM has UIMM in bits 11-15 and rB in bits 16-20 (SPEPEM
// Table B-1).
def EVADDIW        : EVXForm_1<514, (outs sperc:$RT), (ins u5imm:$RA, sperc:$RB),
                               "evaddiw $RT, $RB, $RA", IIC_VecGeneral, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVADDSMIAAW    : EVXForm_2<1225, (outs sperc:$RT), (ins sperc:$RA),
                               "evaddsmiaaw $RT, $RA", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVADDSSIAAW    : EVXForm_2<1217, (outs sperc:$RT), (ins sperc:$RA),
                               "evaddssiaaw $RT, $RA", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVADDUSIAAW    : EVXForm_2<1216, (outs sperc:$RT), (ins sperc:$RA),
                               "evaddusiaaw $RT, $RA", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVADDUMIAAW    : EVXForm_2<1224, (outs sperc:$RT), (ins sperc:$RA),
                               "evaddumiaaw $RT, $RA", IIC_VecComplex, []>;
def EVADDW         : EVXForm_1<512, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evaddw $RT, $RA, $RB", IIC_VecGeneral,
                               []>;

def EVAND          : EVXForm_1<529, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evand $RT, $RA, $RB", IIC_VecGeneral,
                               []>;
def EVANDC         : EVXForm_1<530, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evandc $RT, $RA, $RB", IIC_VecGeneral,
                               []>;

let isCompare = 1 in {
def EVCMPEQ        : EVXForm_3<564, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "evcmpeq $crD, $RA, $RB", IIC_VecGeneral, []>;
def EVCMPGTS       : EVXForm_3<561, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "evcmpgts $crD, $RA, $RB", IIC_VecGeneral, []>;
def EVCMPGTU       : EVXForm_3<560, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "evcmpgtu $crD, $RA, $RB", IIC_VecGeneral, []>;
def EVCMPLTS       : EVXForm_3<563, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "evcmplts $crD, $RA, $RB", IIC_VecGeneral, []>;
def EVCMPLTU       : EVXForm_3<562, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "evcmpltu $crD, $RA, $RB", IIC_VecGeneral, []>;
}

def EVCNTLSW       : EVXForm_2<526, (outs sperc:$RT), (ins sperc:$RA),
                               "evcntlsw $RT, $RA", IIC_VecGeneral, []>;
def EVCNTLZW       : EVXForm_2<525, (outs sperc:$RT), (ins sperc:$RA),
                               "evcntlzw $RT, $RA", IIC_VecGeneral,
                               []>;

def EVDIVWS        : EVXForm_1<1222, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evdivws $RT, $RA, $RB", IIC_VecComplex,
                               []>;
def EVDIVWU        : EVXForm_1<1223, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evdivwu $RT, $RA, $RB", IIC_VecComplex,
                               []>;

def EVEQV          : EVXForm_1<537, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "eveqv $RT, $RA, $RB", IIC_VecGeneral,
                               []>;

def EVEXTSB        : EVXForm_2<522, (outs sperc:$RT), (ins sperc:$RA),
                               "evextsb $RT, $RA", IIC_VecGeneral,
                               []>;
def EVEXTSH        : EVXForm_2<523, (outs sperc:$RT), (ins sperc:$RA),
                               "evextsh $RT, $RA", IIC_VecGeneral,
                               []>;

def EVFSABS        : EVXForm_2<644, (outs sperc:$RT), (ins sperc:$RA),
                               "evfsabs $RT, $RA", IIC_VecGeneral,
                               []>;
def EVFSADD        : EVXForm_1<640, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfsadd $RT, $RA, $RB", IIC_VecComplex,
                               []>;
def EVFSCFSF       : EVXForm_2a<659, (outs sperc:$RT), (ins sperc:$RB),
                                "evfscfsf $RT, $RB", IIC_VecComplex, []>;
def EVFSCFSI       : EVXForm_2a<657, (outs sperc:$RT), (ins sperc:$RB),
                                "evfscfsi $RT, $RB", IIC_VecComplex,
                                []>;
def EVFSCFUF       : EVXForm_2a<658, (outs sperc:$RT), (ins sperc:$RB),
                                "evfscfuf $RT, $RB", IIC_VecComplex, []>;
// SPEPEM Table B-1 and Power ISA 2.07B (evfscfui): extended opcode 0x290.
def EVFSCFUI       : EVXForm_2a<656, (outs sperc:$RT), (ins sperc:$RB),
                                "evfscfui $RT, $RB", IIC_VecComplex,
                                []>;
let isCompare = 1 in {
def EVFSCMPEQ      : EVXForm_3<654, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "evfscmpeq $crD, $RA, $RB", IIC_FPSGeneral, []>;
def EVFSCMPGT      : EVXForm_3<652, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "evfscmpgt $crD, $RA, $RB", IIC_FPSGeneral, []>;
def EVFSCMPLT      : EVXForm_3<653, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "evfscmplt $crD, $RA, $RB", IIC_FPSGeneral, []>;
}

def EVFSCTSF        : EVXForm_2a<663, (outs sperc:$RT), (ins sperc:$RB),
                                "evfsctsf $RT, $RB", IIC_VecComplex, []>;
def EVFSCTSI        : EVXForm_2a<661, (outs sperc:$RT), (ins sperc:$RB),
                                "evfsctsi $RT, $RB", IIC_VecComplex,
                                []>;
def EVFSCTSIZ       : EVXForm_2a<666, (outs sperc:$RT), (ins sperc:$RB),
                                "evfsctsiz $RT, $RB", IIC_VecComplex,
                                []>;
def EVFSCTUF        : EVXForm_2a<662, (outs sperc:$RT), (ins sperc:$RB),
                                "evfsctuf $RT, $RB", IIC_VecComplex, []>;
def EVFSCTUI        : EVXForm_2a<660, (outs sperc:$RT), (ins sperc:$RB),
                                "evfsctui $RT, $RB", IIC_VecComplex,
                                []>;
def EVFSCTUIZ       : EVXForm_2a<664, (outs sperc:$RT), (ins sperc:$RB),
                                "evfsctuiz $RT, $RB", IIC_VecComplex,
                                []>;
def EVFSDIV         : EVXForm_1<649, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfsdiv $RT, $RA, $RB", IIC_FPDivD,
                               []>;
def EVFSMUL         : EVXForm_1<648, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfsmul $RT, $RA, $RB", IIC_VecComplex,
                               []>;
def EVFSNABS        : EVXForm_2<645, (outs sperc:$RT), (ins sperc:$RA),
                               "evfsnabs $RT, $RA", IIC_VecGeneral,
                               []>;
def EVFSNEG         : EVXForm_2<646, (outs sperc:$RT), (ins sperc:$RA),
                               "evfsneg $RT, $RA", IIC_VecGeneral,
                               []>;
def EVFSSUB         : EVXForm_1<641, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfssub $RT, $RA, $RB", IIC_VecComplex,
                               []>;

let isCompare = 1 in {
def EVFSTSTEQ       : EVXForm_3<670, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "evfststeq $crD, $RA, $RB", IIC_VecGeneral, []>;
def EVFSTSTGT       : EVXForm_3<668, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "evfststgt $crD, $RA, $RB", IIC_VecGeneral, []>;
def EVFSTSTLT       : EVXForm_3<669, (outs crrc:$crD), (ins sperc:$RA, sperc:$RB),
                               "evfststlt $crD, $RA, $RB", IIC_VecGeneral, []>;
}

def EVLDD          : EVXForm_D<769, (outs sperc:$RT), (ins (spe8dis $D, $RA):$dst),
                               "evldd $RT, $dst", IIC_LdStLoad,
                               [(set f64:$RT, (load iaddr:$dst))]>;
def EVLDDX         : EVXForm_1<768, (outs sperc:$RT), (ins (memrr $RA, $RB):$src),
                               "evlddx $RT, $src", IIC_LdStLoad,
                               [(set f64:$RT, (load xaddr:$src))]>;
def EVLDH          : EVXForm_D<773, (outs sperc:$RT), (ins (spe8dis $D, $RA):$dst),
                               "evldh $RT, $dst", IIC_LdStLoad, []>;
def EVLDHX         : EVXForm_1<772, (outs sperc:$RT), (ins (memrr $RA, $RB):$src),
                               "evldhx $RT, $src", IIC_LdStLoad, []>;
def EVLDW          : EVXForm_D<771, (outs sperc:$RT), (ins (spe8dis $D, $RA):$dst),
                               "evldw $RT, $dst", IIC_LdStLoad,
                               []>;
def EVLDWX         : EVXForm_1<770, (outs sperc:$RT), (ins (memrr $RA, $RB):$src),
                               "evldwx $RT, $src", IIC_LdStLoad,
                               []>;
def EVLHHESPLAT    : EVXForm_D<777, (outs sperc:$RT), (ins (spe2dis $D, $RA):$dst),
                               "evlhhesplat $RT, $dst", IIC_LdStLoad, []>;
def EVLHHESPLATX   : EVXForm_1<776, (outs sperc:$RT), (ins (memrr $RA, $RB):$src),
                               "evlhhesplatx $RT, $src", IIC_LdStLoad, []>;
def EVLHHOUSPLAT   : EVXForm_D<781, (outs sperc:$RT), (ins (spe2dis $D, $RA):$dst),
                               "evlhhousplat $RT, $dst", IIC_LdStLoad, []>;
def EVLHHOUSPLATX  : EVXForm_1<780, (outs sperc:$RT), (ins (memrr $RA, $RB):$src),
                               "evlhhousplatx $RT, $src", IIC_LdStLoad, []>;
def EVLHHOSSPLAT   : EVXForm_D<783, (outs sperc:$RT), (ins (spe2dis $D, $RA):$dst),
                               "evlhhossplat $RT, $dst", IIC_LdStLoad, []>;
def EVLHHOSSPLATX  : EVXForm_1<782, (outs sperc:$RT), (ins (memrr $RA, $RB):$src),
                               "evlhhossplatx $RT, $src", IIC_LdStLoad, []>;
def EVLWHE         : EVXForm_D<785, (outs sperc:$RT), (ins (spe4dis $D, $RA):$dst),
                               "evlwhe $RT, $dst", IIC_LdStLoad, []>;
def EVLWHEX        : EVXForm_1<784, (outs sperc:$RT), (ins (memrr $RA, $RB):$src),
                               "evlwhex $RT, $src", IIC_LdStLoad, []>;
def EVLWHOS        : EVXForm_D<791, (outs sperc:$RT), (ins (spe4dis $D, $RA):$dst),
                               "evlwhos $RT, $dst", IIC_LdStLoad, []>;
def EVLWHOSX       : EVXForm_1<790, (outs sperc:$RT), (ins (memrr $RA, $RB):$src),
                               "evlwhosx $RT, $src", IIC_LdStLoad, []>;
def EVLWHOU        : EVXForm_D<789, (outs sperc:$RT), (ins (spe4dis $D, $RA):$dst),
                               "evlwhou $RT, $dst", IIC_LdStLoad, []>;
def EVLWHOUX       : EVXForm_1<788, (outs sperc:$RT), (ins (memrr $RA, $RB):$src),
                               "evlwhoux $RT, $src", IIC_LdStLoad, []>;
def EVLWHSPLAT     : EVXForm_D<797, (outs sperc:$RT), (ins (spe4dis $D, $RA):$dst),
                               "evlwhsplat $RT, $dst", IIC_LdStLoad, []>;
def EVLWHSPLATX    : EVXForm_1<796, (outs sperc:$RT), (ins (memrr $RA, $RB):$src),
                               "evlwhsplatx $RT, $src", IIC_LdStLoad, []>;
def EVLWWSPLAT     : EVXForm_D<793, (outs sperc:$RT), (ins (spe4dis $D, $RA):$dst),
                               "evlwwsplat $RT, $dst", IIC_LdStLoad, []>;
def EVLWWSPLATX    : EVXForm_1<792, (outs sperc:$RT), (ins (memrr $RA, $RB):$src),
                               "evlwwsplatx $RT, $src", IIC_LdStLoad, []>;

def EVMERGEHI      : EVXForm_1<556, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmergehi $RT, $RA, $RB", IIC_VecGeneral, []>;
def EVMERGELO      : EVXForm_1<557, (outs sperc:$RT), (ins gprc:$RA, gprc:$RB),
                               "evmergelo $RT, $RA, $RB", IIC_VecGeneral, []>;
def EVMERGEHILO    : EVXForm_1<558, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmergehilo $RT, $RA, $RB", IIC_VecGeneral, []>;
def EVMERGELOHI    : EVXForm_1<559, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmergelohi $RT, $RA, $RB", IIC_VecGeneral, []>;

let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHEGSMFAA    : EVXForm_1<1323, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhegsmfaa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHEGSMFAN    : EVXForm_1<1451, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhegsmfan $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHEGSMIAA    : EVXForm_1<1321, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhegsmiaa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHEGSMIAN    : EVXForm_1<1449, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhegsmian $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHEGUMIAA    : EVXForm_1<1320, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhegumiaa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHEGUMIAN    : EVXForm_1<1448, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhegumian $RT, $RA, $RB", IIC_VecComplex, []>;

def EVMHESMF       : EVXForm_1<1035, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhesmf $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMHESMFA      : EVXForm_1<1067, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhesmfa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHESMFAAW    : EVXForm_1<1291, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhesmfaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHESMFANW    : EVXForm_1<1419, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhesmfanw $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMHESMI       : EVXForm_1<1033, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhesmi $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMHESMIA      : EVXForm_1<1065, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhesmia $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHESMIAAW    : EVXForm_1<1289, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhesmiaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHESMIANW    : EVXForm_1<1417, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhesmianw $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMHESSF       : EVXForm_1<1027, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhessf $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMHESSFA      : EVXForm_1<1059, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhessfa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHESSFAAW    : EVXForm_1<1283, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhessfaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHESSFANW    : EVXForm_1<1411, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhessfanw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHESSIAAW    : EVXForm_1<1281, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhessiaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHESSIANW    : EVXForm_1<1409, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhessianw $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMHEUMI       : EVXForm_1<1032, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmheumi $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMHEUMIA      : EVXForm_1<1064, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmheumia $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHEUMIAAW    : EVXForm_1<1288, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmheumiaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHEUMIANW    : EVXForm_1<1416, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmheumianw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHEUSIAAW    : EVXForm_1<1280, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmheusiaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHEUSIANW    : EVXForm_1<1408, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmheusianw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOGSMFAA    : EVXForm_1<1327, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhogsmfaa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOGSMFAN    : EVXForm_1<1455, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhogsmfan $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOGSMIAA    : EVXForm_1<1325, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhogsmiaa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOGSMIAN    : EVXForm_1<1453, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhogsmian $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOGUMIAA    : EVXForm_1<1324, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhogumiaa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOGUMIAN    : EVXForm_1<1452, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhogumian $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMHOSMF       : EVXForm_1<1039, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhosmf $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMHOSMFA      : EVXForm_1<1071, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhosmfa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOSMFAAW    : EVXForm_1<1295, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhosmfaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOSMFANW    : EVXForm_1<1423, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhosmfanw $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMHOSMI       : EVXForm_1<1037, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhosmi $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMHOSMIA      : EVXForm_1<1069, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhosmia $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOSMIAAW    : EVXForm_1<1293, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhosmiaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOSMIANW    : EVXForm_1<1421, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhosmianw $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMHOSSF       : EVXForm_1<1031, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhossf $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMHOSSFA      : EVXForm_1<1063, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhossfa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOSSFAAW    : EVXForm_1<1287, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhossfaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOSSFANW    : EVXForm_1<1415, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhossfanw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOSSIAAW    : EVXForm_1<1285, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhossiaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOSSIANW    : EVXForm_1<1413, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhossianw $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMHOUMI       : EVXForm_1<1036, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhoumi $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMHOUMIA      : EVXForm_1<1068, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhoumia $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOUMIAAW    : EVXForm_1<1292, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhoumiaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOUMIANW    : EVXForm_1<1420, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhoumianw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOUSIAAW    : EVXForm_1<1284, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhousiaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMHOUSIANW    : EVXForm_1<1412, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmhousianw $RT, $RA, $RB", IIC_VecComplex, []>;

let Defs = [SPEACC] in
def EVMRA          : EVXForm_2<1220, (outs sperc:$RT), (ins sperc:$RA),
                               "evmra $RT, $RA", IIC_VecComplex, []>;

def EVMWHSMF       : EVXForm_1<1103, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwhsmf $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMWHSMFA      : EVXForm_1<1135, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwhsmfa $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMWHSMI       : EVXForm_1<1101, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwhsmi $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMWHSMIA      : EVXForm_1<1133, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwhsmia $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMWHSSF       : EVXForm_1<1095, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwhssf $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMWHSSFA      : EVXForm_1<1127, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwhssfa $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMWHUMI       : EVXForm_1<1100, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwhumi $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMWHUMIA      : EVXForm_1<1132, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwhumia $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWLSMIAAW    : EVXForm_1<1353, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwlsmiaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWLSMIANW    : EVXForm_1<1481, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwlsmianw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWLSSIAAW    : EVXForm_1<1345, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwlssiaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWLSSIANW    : EVXForm_1<1473, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwlssianw $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMWLUMI       : EVXForm_1<1096, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwlumi $RT, $RA, $RB", IIC_VecComplex,
                               []>;
let Defs = [SPEACC] in
def EVMWLUMIA      : EVXForm_1<1128, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwlumia $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWLUMIAAW    : EVXForm_1<1352, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwlumiaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWLUMIANW    : EVXForm_1<1480, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwlumianw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWLUSIAAW    : EVXForm_1<1344, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwlusiaaw $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWLUSIANW    : EVXForm_1<1472, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwlusianw $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMWSMF        : EVXForm_1<1115, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwsmf $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMWSMFA       : EVXForm_1<1147, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwsmfa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWSMFAA      : EVXForm_1<1371, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwsmfaa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWSMFAN      : EVXForm_1<1499, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwsmfan $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMWSMI        : EVXForm_1<1113, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwsmi $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMWSMIA       : EVXForm_1<1145, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwsmia $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWSMIAA      : EVXForm_1<1369, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwsmiaa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWSMIAN      : EVXForm_1<1497, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwsmian $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMWSSF        : EVXForm_1<1107, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwssf $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMWSSFA       : EVXForm_1<1139, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwssfa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWSSFAA      : EVXForm_1<1363, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwssfaa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWSSFAN      : EVXForm_1<1491, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwssfan $RT, $RA, $RB", IIC_VecComplex, []>;
def EVMWUMI        : EVXForm_1<1112, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwumi $RT, $RA, $RB", IIC_VecComplex, []>;
let Defs = [SPEACC] in
def EVMWUMIA       : EVXForm_1<1144, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwumia $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWUMIAA      : EVXForm_1<1368, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwumiaa $RT, $RA, $RB", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVMWUMIAN      : EVXForm_1<1496, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evmwumian $RT, $RA, $RB", IIC_VecComplex, []>;


def EVNAND         : EVXForm_1<542, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evnand $RT, $RA, $RB", IIC_VecGeneral,
                               []>;

def EVNEG          : EVXForm_2<521, (outs sperc:$RT), (ins sperc:$RA),
                               "evneg $RT, $RA", IIC_VecGeneral,
                               []>;

def EVNOR          : EVXForm_1<536, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evnor $RT, $RA, $RB", IIC_VecGeneral,
                               []>;
def EVOR           : EVXForm_1<535, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evor $RT, $RA, $RB", IIC_VecGeneral,
                               []>;
def EVORC          : EVXForm_1<539, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evorc $RT, $RA, $RB", IIC_VecGeneral,
                               []>;

def EVRLWI         : EVXForm_1<554, (outs sperc:$RT), (ins sperc:$RA, u5imm:$RB),
                               "evrlwi $RT, $RA, $RB", IIC_VecGeneral, []>;
def EVRLW          : EVXForm_1<552, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evrlw $RT, $RA, $RB", IIC_VecGeneral,
                               []>;

def EVRNDW         : EVXForm_2<524, (outs sperc:$RT), (ins sperc:$RA),
                               "evrndw $RT, $RA", IIC_VecGeneral, []>;

def EVSEL          : EVXForm_4<79, (outs sperc:$RT),
                               (ins sperc:$RA, sperc:$RB, crrc:$crD),
                               "evsel $RT, $RA, $RB, $crD", IIC_VecGeneral, []>;

def EVSLWI         : EVXForm_1<550, (outs sperc:$RT), (ins sperc:$RA, u5imm:$RB),
                               "evslwi $RT, $RA, $RB", IIC_VecGeneral, []>;
def EVSLW          : EVXForm_1<548, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evslw $RT, $RA, $RB", IIC_VecGeneral,
                               []>;

def EVSPLATFI      : EVXForm_2<555, (outs sperc:$RT), (ins s5imm:$RA),
                               "evsplatfi $RT, $RA", IIC_VecGeneral, []>;
def EVSPLATI       : EVXForm_2<553, (outs sperc:$RT), (ins s5imm:$RA),
                               "evsplati $RT, $RA", IIC_VecGeneral, []>;

def EVSRWIS        : EVXForm_1<547, (outs sperc:$RT), (ins sperc:$RA, u5imm:$RB),
                               "evsrwis $RT, $RA, $RB", IIC_VecGeneral, []>;
def EVSRWIU        : EVXForm_1<546, (outs sperc:$RT), (ins sperc:$RA, u5imm:$RB),
                               "evsrwiu $RT, $RA, $RB", IIC_VecGeneral, []>;
def EVSRWS         : EVXForm_1<545, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evsrws $RT, $RA, $RB", IIC_VecGeneral,
                               []>;
def EVSRWU         : EVXForm_1<544, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evsrwu $RT, $RA, $RB", IIC_VecGeneral,
                               []>;

def EVSTDD         : EVXForm_D<801, (outs), (ins sperc:$RT, (spe8dis $D, $RA):$dst),
                               "evstdd $RT, $dst", IIC_LdStStore,
                               [(store f64:$RT, iaddr:$dst)]>;
def EVSTDDX        : EVXForm_1<800, (outs), (ins sperc:$RT, (memrr $RA, $RB):$dst),
                               "evstddx $RT, $dst", IIC_LdStStore,
                               [(store f64:$RT, xaddr:$dst)]>;
def EVSTDH         : EVXForm_D<805, (outs), (ins sperc:$RT, (spe8dis $D, $RA):$dst),
                               "evstdh $RT, $dst", IIC_LdStStore, []>;
def EVSTDHX        : EVXForm_1<804, (outs), (ins sperc:$RT, (memrr $RA, $RB):$dst),
                               "evstdhx $RT, $dst", IIC_LdStStore, []>;
def EVSTDW         : EVXForm_D<803, (outs), (ins sperc:$RT, (spe8dis $D, $RA):$dst),
                               "evstdw $RT, $dst", IIC_LdStStore,
                               []>;
def EVSTDWX        : EVXForm_1<802, (outs), (ins sperc:$RT, (memrr $RA, $RB):$dst),
                               "evstdwx $RT, $dst", IIC_LdStStore,
                               []>;
def EVSTWHE        : EVXForm_D<817, (outs), (ins sperc:$RT, (spe4dis $D, $RA):$dst),
                               "evstwhe $RT, $dst", IIC_LdStStore, []>;
def EVSTWHEX       : EVXForm_1<816, (outs), (ins sperc:$RT, (memrr $RA, $RB):$dst),
                               "evstwhex $RT, $dst", IIC_LdStStore, []>;
def EVSTWHO        : EVXForm_D<821, (outs), (ins sperc:$RT, (spe4dis $D, $RA):$dst),
                               "evstwho $RT, $dst", IIC_LdStStore, []>;
def EVSTWHOX       : EVXForm_1<820, (outs), (ins sperc:$RT, (memrr $RA, $RB):$dst),
                               "evstwhox $RT, $dst", IIC_LdStStore, []>;
def EVSTWWE        : EVXForm_D<825, (outs), (ins sperc:$RT, (spe4dis $D, $RA):$dst),
                               "evstwwe $RT, $dst", IIC_LdStStore, []>;
def EVSTWWEX       : EVXForm_1<824, (outs), (ins sperc:$RT, (memrr $RA, $RB):$dst),
                               "evstwwex $RT, $dst", IIC_LdStStore, []>;
def EVSTWWO        : EVXForm_D<829, (outs), (ins sperc:$RT, (spe4dis $D, $RA):$dst),
                               "evstwwo $RT, $dst", IIC_LdStStore, []>;
def EVSTWWOX       : EVXForm_1<828, (outs), (ins sperc:$RT, (memrr $RA, $RB):$dst),
                               "evstwwox $RT, $dst", IIC_LdStStore, []>;

let Uses = [SPEACC], Defs = [SPEACC] in
def EVSUBFSSIAAW   : EVXForm_2<1219, (outs sperc:$RT), (ins sperc:$RA),
                               "evsubfssiaaw $RT, $RA", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVSUBFSMIAAW   : EVXForm_2<1227, (outs sperc:$RT), (ins sperc:$RA),
                               "evsubfsmiaaw $RT, $RA", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVSUBFUMIAAW   : EVXForm_2<1226, (outs sperc:$RT), (ins sperc:$RA),
                               "evsubfumiaaw $RT, $RA", IIC_VecComplex, []>;
let Uses = [SPEACC], Defs = [SPEACC] in
def EVSUBFUSIAAW   : EVXForm_2<1218, (outs sperc:$RT), (ins sperc:$RA),
                               "evsubfusiaaw $RT, $RA", IIC_VecComplex, []>;
def EVSUBFW        : EVXForm_1<516, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evsubfw $RT, $RA, $RB", IIC_VecGeneral,
                               []>;
def EVSUBIFW       : EVXForm_1<518, (outs sperc:$RT), (ins u5imm:$RA, sperc:$RB),
                               "evsubifw $RT, $RA, $RB", IIC_VecGeneral, []>;
def EVXOR          : EVXForm_1<534, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evxor $RT, $RA, $RB", IIC_VecGeneral,
                               []>;
} // Predicates = [HasSPE, HasSPEVector]

let isAsmParserOnly = 1 in {
// Identical to the integer Load/Stores, but to handle floats
def SPELWZ        : DForm_1<32, (outs spe4rc:$RST), (ins (memri $D, $RA):$addr),
                            "lwz $RST, $addr", IIC_LdStLoad,
                            [(set f32:$RST, (load iaddr:$addr))]>;
def SPELWZX       : XForm_1<31,  23, (outs spe4rc:$RST), (ins (memrr $RA, $RB):$addr),
                            "lwzx $RST, $addr", IIC_LdStLoad,
                            [(set f32:$RST, (load xaddr:$addr))]>;
def SPESTW        : DForm_1<36, (outs), (ins spe4rc:$RST, (memri $D, $RA):$addr),
                            "stw $RST, $addr", IIC_LdStStore,
                            [(store f32:$RST, iaddr:$addr)]>;
def SPESTWX       : XForm_8<31, 151, (outs), (ins spe4rc:$RST, (memrr $RA, $RB):$addr),
                           "stwx $RST, $addr", IIC_LdStStore,
                           [(store f32:$RST, xaddr:$addr)]>;
}

} // HasSPE

// Embedded floating-point multiply-add: rD is both the addend and the result
// (EB689, Rev. 0, Table 2 and 2.2; e200z4 RM Tables 6-16 and 6-17).
let DecoderNamespace = "SPE", Predicates = [HasSPE, HasEFPMulAdd] in {
def EFSMADD        : EFXForm_1<706, (outs spe4rc:$RT),
                               (ins spe4rc:$RTi, spe4rc:$RA, spe4rc:$RB),
                               "efsmadd $RT, $RA, $RB", IIC_FPFused, []>,
                     RegConstraint<"$RTi = $RT">;
def EFSMSUB        : EFXForm_1<707, (outs spe4rc:$RT),
                               (ins spe4rc:$RTi, spe4rc:$RA, spe4rc:$RB),
                               "efsmsub $RT, $RA, $RB", IIC_FPFused, []>,
                     RegConstraint<"$RTi = $RT">;
def EFSNMADD       : EFXForm_1<714, (outs spe4rc:$RT),
                               (ins spe4rc:$RTi, spe4rc:$RA, spe4rc:$RB),
                               "efsnmadd $RT, $RA, $RB", IIC_FPFused, []>,
                     RegConstraint<"$RTi = $RT">;
def EFSNMSUB       : EFXForm_1<715, (outs spe4rc:$RT),
                               (ins spe4rc:$RTi, spe4rc:$RA, spe4rc:$RB),
                               "efsnmsub $RT, $RA, $RB", IIC_FPFused, []>,
                     RegConstraint<"$RTi = $RT">;
let Predicates = [HasSPE, HasEFPMulAdd, HasSPEVector] in {
def EVFSMADD       : EVXForm_1<642, (outs sperc:$RT),
                               (ins sperc:$RTi, sperc:$RA, sperc:$RB),
                               "evfsmadd $RT, $RA, $RB", IIC_VecComplex, []>,
                     RegConstraint<"$RTi = $RT">;
def EVFSMSUB       : EVXForm_1<643, (outs sperc:$RT),
                               (ins sperc:$RTi, sperc:$RA, sperc:$RB),
                               "evfsmsub $RT, $RA, $RB", IIC_VecComplex, []>,
                     RegConstraint<"$RTi = $RT">;
def EVFSNMADD      : EVXForm_1<650, (outs sperc:$RT),
                               (ins sperc:$RTi, sperc:$RA, sperc:$RB),
                               "evfsnmadd $RT, $RA, $RB", IIC_VecComplex, []>,
                     RegConstraint<"$RTi = $RT">;
def EVFSNMSUB      : EVXForm_1<651, (outs sperc:$RT),
                               (ins sperc:$RTi, sperc:$RA, sperc:$RB),
                               "evfsnmsub $RT, $RA, $RB", IIC_VecComplex, []>,
                     RegConstraint<"$RTi = $RT">;
} // Predicates = [HasSPE, HasEFPMulAdd, HasSPEVector]
} // Predicates = [HasSPE, HasEFPMulAdd]

// The other EFPU2 additions (e200z4 RM 6.6, Tables 6-16 and 6-17; the
// e200z759n3 RM and e200z7 RM ch. 5 have the same opcodes). The
// half-precision conversions share their extended opcode with the integer
// conversions and have 0b00100 in the rA field.
let DecoderNamespace = "SPE", Predicates = [HasSPE, HasEFPU2] in {
let isCommutable = 1 in {
def EFSMAX         : EFXForm_1<688, (outs spe4rc:$RT), (ins spe4rc:$RA, spe4rc:$RB),
                               "efsmax $RT, $RA, $RB", IIC_FPSGeneral,
                               [(set f32:$RT, (fmaxnum f32:$RA, f32:$RB))]>;
def EFSMIN         : EFXForm_1<689, (outs spe4rc:$RT), (ins spe4rc:$RA, spe4rc:$RB),
                               "efsmin $RT, $RA, $RB", IIC_FPSGeneral,
                               [(set f32:$RT, (fminnum f32:$RA, f32:$RB))]>;
}
def EFSSQRT        : EFXForm_2<711, (outs spe4rc:$RT), (ins spe4rc:$RA),
                               "efssqrt $RT, $RA", IIC_FPSqrtS,
                               [(set f32:$RT, (any_fsqrt f32:$RA))]>;
let RA = 4 in {
def EFSCFH         : EFXForm_1<721, (outs spe4rc:$RT), (ins gprc:$RB),
                               "efscfh $RT, $RB", IIC_FPSGeneral, []>;
def EFSCTH         : EFXForm_1<725, (outs gprc:$RT), (ins spe4rc:$RB),
                               "efscth $RT, $RB", IIC_FPSGeneral, []>;
let Predicates = [HasSPE, HasEFPU2, HasSPEVector] in {
def EVFSCFH        : EVXForm_1<657, (outs sperc:$RT), (ins sperc:$RB),
                               "evfscfh $RT, $RB", IIC_VecComplex, []>;
def EVFSCTH        : EVXForm_1<661, (outs sperc:$RT), (ins sperc:$RB),
                               "evfscth $RT, $RB", IIC_VecComplex, []>;
}
}
let Predicates = [HasSPE, HasEFPU2, HasSPEVector] in {
def EVFSSQRT       : EVXForm_2<647, (outs sperc:$RT), (ins sperc:$RA),
                               "evfssqrt $RT, $RA", IIC_FPSqrtS, []>;
def EVFSMAX        : EVXForm_1<672, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfsmax $RT, $RA, $RB", IIC_VecComplex, []>;
def EVFSMIN        : EVXForm_1<673, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfsmin $RT, $RA, $RB", IIC_VecComplex, []>;
def EVFSADDSUB     : EVXForm_1<674, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfsaddsub $RT, $RA, $RB", IIC_VecComplex, []>;
def EVFSSUBADD     : EVXForm_1<675, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfssubadd $RT, $RA, $RB", IIC_VecComplex, []>;
def EVFSSUM        : EVXForm_1<676, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfssum $RT, $RA, $RB", IIC_VecComplex, []>;
def EVFSDIFF       : EVXForm_1<677, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfsdiff $RT, $RA, $RB", IIC_VecComplex, []>;
def EVFSSUMDIFF    : EVXForm_1<678, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfssumdiff $RT, $RA, $RB", IIC_VecComplex, []>;
def EVFSDIFFSUM    : EVXForm_1<679, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfsdiffsum $RT, $RA, $RB", IIC_VecComplex, []>;
def EVFSADDX       : EVXForm_1<680, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfsaddx $RT, $RA, $RB", IIC_VecComplex, []>;
def EVFSSUBX       : EVXForm_1<681, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfssubx $RT, $RA, $RB", IIC_VecComplex, []>;
def EVFSADDSUBX    : EVXForm_1<682, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfsaddsubx $RT, $RA, $RB", IIC_VecComplex, []>;
def EVFSSUBADDX    : EVXForm_1<683, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfssubaddx $RT, $RA, $RB", IIC_VecComplex, []>;
def EVFSMULX       : EVXForm_1<684, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfsmulx $RT, $RA, $RB", IIC_VecComplex, []>;
def EVFSMULE       : EVXForm_1<686, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfsmule $RT, $RA, $RB", IIC_VecComplex, []>;
def EVFSMULO       : EVXForm_1<687, (outs sperc:$RT), (ins sperc:$RA, sperc:$RB),
                               "evfsmulo $RT, $RA, $RB", IIC_VecComplex, []>;
} // Predicates = [HasSPE, HasEFPU2, HasSPEVector]
} // Predicates = [HasSPE, HasEFPU2]

let Predicates = [HasSPE, HasEFPU2] in {
def : Pat<(f32 (fmaximumnum f32:$a, f32:$b)), (EFSMAX $a, $b)>;
def : Pat<(f32 (fminimumnum f32:$a, f32:$b)), (EFSMIN $a, $b)>;
}

// A multiply and an add or subtract that may be contracted. efsmadd and its
// variants compute (rA * rB) +/- rD, negated for efsnm*; the e200 manuals do
// not say whether the product is rounded first, so only contractible
// operations, for which either result is allowed, are selected. The multiply
// must have a single use, as for the DAG combiner's FMA formation.
def PPCfmul_contract : PatFrag<(ops node:$a, node:$b), (fmul node:$a, node:$b), [{
  return N->hasOneUse() && N->getFlags().hasAllowContract();
}]>;
def PPCfadd_contract : PatFrag<(ops node:$a, node:$b), (fadd node:$a, node:$b), [{
  return N->getFlags().hasAllowContract();
}]>;
def PPCfsub_contract : PatFrag<(ops node:$a, node:$b), (fsub node:$a, node:$b), [{
  return N->getFlags().hasAllowContract();
}]>;

let Predicates = [HasSPE, HasEFPMulAdd] in {
def : Pat<(f32 (fmuladd f32:$a, f32:$b, f32:$c)), (EFSMADD $c, $a, $b)>;
def : Pat<(f32 (fmuladd f32:$a, f32:$b, (fneg f32:$c))), (EFSMSUB $c, $a, $b)>;
def : Pat<(f32 (fneg (fmuladd f32:$a, f32:$b, f32:$c))),
          (EFSNMADD $c, $a, $b)>;
def : Pat<(f32 (fneg (fmuladd f32:$a, f32:$b, (fneg f32:$c)))),
          (EFSNMSUB $c, $a, $b)>;
def : Pat<(f32 (PPCfadd_contract (PPCfmul_contract f32:$a, f32:$b), f32:$c)),
          (EFSMADD $c, $a, $b)>;
def : Pat<(f32 (PPCfsub_contract (PPCfmul_contract f32:$a, f32:$b), f32:$c)),
          (EFSMSUB $c, $a, $b)>;
def : Pat<(f32 (fneg (PPCfadd_contract (PPCfmul_contract f32:$a, f32:$b),
                                       f32:$c))),
          (EFSNMADD $c, $a, $b)>;
def : Pat<(f32 (fneg (PPCfsub_contract (PPCfmul_contract f32:$a, f32:$b),
                                       f32:$c))),
          (EFSNMSUB $c, $a, $b)>;
}

// An f32 lives in a GPR, so a bit cast to or from i32 is a copy, and lrintf
// is efsctsi (current rounding mode; e200z4 RM, efsctsi).
let Predicates = [HasSPE] in {
def : Pat<(f32 (bitconvert i32:$v)), (f32 (COPY_TO_REGCLASS $v, GPRC))>;
def : Pat<(i32 (bitconvert f32:$v)), (i32 (COPY_TO_REGCLASS $v, GPRC))>;
def : Pat<(i32 (lrint f32:$v)), (EFSCTSI $v)>;
}

// Half precision in the low 16 bits of a GPR (e200z4 RM, efscfh and efscth).
let Predicates = [HasSPE, HasEFPU2] in {
def : Pat<(f32 (f16_to_fp i32:$v)), (EFSCFH $v)>;
def : Pat<(i32 (fp_to_f16 f32:$v)), (EFSCTH $v)>;
}

let Predicates = [HasSPE] in {
def SELECT_CC_SPE4 : PPCCustomInserterPseudo<(outs spe4rc:$dst),
                            (ins crrc:$cond, spe4rc:$T, spe4rc:$F,
                            i32imm:$BROPC), "#SELECT_CC_SPE4",
                            []>;
def SELECT_CC_SPE  : PPCCustomInserterPseudo<(outs sperc:$dst),
                            (ins crrc:$cond, sperc:$T, sperc:$F, i32imm:$BROPC),
                            "#SELECT_CC_SPE",
                            []>;
def SELECT_SPE4  : PPCCustomInserterPseudo<(outs spe4rc:$dst), (ins crbitrc:$cond,
                          spe4rc:$T, spe4rc:$F), "#SELECT_SPE4",
                          [(set f32:$dst, (select i1:$cond, f32:$T, f32:$F))]>;
def SELECT_SPE   : PPCCustomInserterPseudo<(outs sperc:$dst), (ins crbitrc:$cond,
                          sperc:$T, sperc:$F), "#SELECT_SPE",
                          [(set f64:$dst, (select i1:$cond, f64:$T, f64:$F))]>;

def : Pat<(f32 (selectcc i1:$lhs, i1:$rhs, f32:$tval, f32:$fval, SETLT)),
          (SELECT_SPE4 (CRANDC $lhs, $rhs), $tval, $fval)>;
def : Pat<(f32 (selectcc i1:$lhs, i1:$rhs, f32:$tval, f32:$fval, SETULT)),
          (SELECT_SPE4 (CRANDC $rhs, $lhs), $tval, $fval)>;
def : Pat<(f32 (selectcc i1:$lhs, i1:$rhs, f32:$tval, f32:$fval, SETLE)),
          (SELECT_SPE4 (CRORC  $lhs, $rhs), $tval, $fval)>;
def : Pat<(f32 (selectcc i1:$lhs, i1:$rhs, f32:$tval, f32:$fval, SETULE)),
          (SELECT_SPE4 (CRORC  $rhs, $lhs), $tval, $fval)>;
def : Pat<(f32 (selectcc i1:$lhs, i1:$rhs, f32:$tval, f32:$fval, SETEQ)),
          (SELECT_SPE4 (CREQV $lhs, $rhs), $tval, $fval)>;
def : Pat<(f32 (selectcc i1:$lhs, i1:$rhs, f32:$tval, f32:$fval, SETGE)),
          (SELECT_SPE4 (CRORC  $rhs, $lhs), $tval, $fval)>;
def : Pat<(f32 (selectcc i1:$lhs, i1:$rhs, f32:$tval, f32:$fval, SETUGE)),
          (SELECT_SPE4 (CRORC  $lhs, $rhs), $tval, $fval)>;
def : Pat<(f32 (selectcc i1:$lhs, i1:$rhs, f32:$tval, f32:$fval, SETGT)),
          (SELECT_SPE4 (CRANDC $rhs, $lhs), $tval, $fval)>;
def : Pat<(f32 (selectcc i1:$lhs, i1:$rhs, f32:$tval, f32:$fval, SETUGT)),
          (SELECT_SPE4 (CRANDC $lhs, $rhs), $tval, $fval)>;
def : Pat<(f32 (selectcc i1:$lhs, i1:$rhs, f32:$tval, f32:$fval, SETNE)),
          (SELECT_SPE4 (CRXOR $lhs, $rhs), $tval, $fval)>;

def : Pat<(f64 (selectcc i1:$lhs, i1:$rhs, f64:$tval, f64:$fval, SETLT)),
          (SELECT_SPE (CRANDC $lhs, $rhs), $tval, $fval)>;
def : Pat<(f64 (selectcc i1:$lhs, i1:$rhs, f64:$tval, f64:$fval, SETULT)),
          (SELECT_SPE (CRANDC $rhs, $lhs), $tval, $fval)>;
def : Pat<(f64 (selectcc i1:$lhs, i1:$rhs, f64:$tval, f64:$fval, SETLE)),
          (SELECT_SPE (CRORC  $lhs, $rhs), $tval, $fval)>;
def : Pat<(f64 (selectcc i1:$lhs, i1:$rhs, f64:$tval, f64:$fval, SETULE)),
          (SELECT_SPE (CRORC  $rhs, $lhs), $tval, $fval)>;
def : Pat<(f64 (selectcc i1:$lhs, i1:$rhs, f64:$tval, f64:$fval, SETEQ)),
          (SELECT_SPE (CREQV $lhs, $rhs), $tval, $fval)>;
def : Pat<(f64 (selectcc i1:$lhs, i1:$rhs, f64:$tval, f64:$fval, SETGE)),
          (SELECT_SPE (CRORC  $rhs, $lhs), $tval, $fval)>;
def : Pat<(f64 (selectcc i1:$lhs, i1:$rhs, f64:$tval, f64:$fval, SETUGE)),
          (SELECT_SPE (CRORC  $lhs, $rhs), $tval, $fval)>;
def : Pat<(f64 (selectcc i1:$lhs, i1:$rhs, f64:$tval, f64:$fval, SETGT)),
          (SELECT_SPE (CRANDC $rhs, $lhs), $tval, $fval)>;
def : Pat<(f64 (selectcc i1:$lhs, i1:$rhs, f64:$tval, f64:$fval, SETUGT)),
          (SELECT_SPE (CRANDC $lhs, $rhs), $tval, $fval)>;
def : Pat<(f64 (selectcc i1:$lhs, i1:$rhs, f64:$tval, f64:$fval, SETNE)),
          (SELECT_SPE (CRXOR $lhs, $rhs), $tval, $fval)>;


def : Pat<(f64 (PPCbuild_spe64 i32:$rB, i32:$rA)),
          (f64 (COPY_TO_REGCLASS (EVMERGELO $rA, $rB), SPERC))>;

def : Pat<(i32 (PPCextract_spe f64:$rA, 1)),
          (i32 (EXTRACT_SUBREG (EVMERGEHI $rA, $rA), sub_32))>;
def : Pat<(i32 (PPCextract_spe f64:$rA, 0)),
          (i32 (EXTRACT_SUBREG $rA, sub_32))>;

}

// SPE 64-bit vector types (SPE2PIM 2.2.1): loads, stores and copies use the
// doubleword instructions; bitcasts between them are free.
foreach VT = [v2i32, v4i16, v8i8, v1i64, v2f32] in {
  let Predicates = [HasSPE] in {
  def : Pat<(VT (load iaddr:$src)), (EVLDD iaddr:$src)>;
  def : Pat<(VT (load xaddr:$src)), (EVLDDX xaddr:$src)>;
  def : Pat<(store VT:$v, iaddr:$dst), (EVSTDD $v, iaddr:$dst)>;
  def : Pat<(store VT:$v, xaddr:$dst), (EVSTDDX $v, xaddr:$dst)>;
  }
  foreach SrcVT = [f64, v2i32, v4i16, v8i8, v1i64, v2f32] in
    if !ne(VT, SrcVT) then
      def : Pat<(VT (bitconvert SrcVT:$v)), (VT SPERC:$v)>,
            Requires<[HasSPE]>;
}
foreach SrcVT = [v2i32, v4i16, v8i8, v1i64, v2f32] in
  def : Pat<(f64 (bitconvert SrcVT:$v)), (f64 SPERC:$v)>, Requires<[HasSPE]>;

// Words of a v2i32 or v2f32: word 0 is the upper word and word 1 the lower
// word, which is also the 32-bit GPR (SPE2PIM Figure 4-1). evmergelo
// rD,rA,rB sets the upper word from rA and the lower word from rB; evmergehi
// copies the upper words and evmergehilo takes the upper word of rA and the
// lower word of rB.
foreach P = [[v2i32, i32], [v2f32, f32]] in {
  defvar VT = P[0];
  defvar ET = P[1];
  let Predicates = [HasSPE] in {
  def : Pat<(VT (build_vector ET:$a, ET:$b)), (VT (EVMERGELO $a, $b))>;
  def : Pat<(ET (extractelt VT:$v, 1)), (ET (EXTRACT_SUBREG $v, sub_32))>;
  def : Pat<(ET (extractelt VT:$v, 0)),
            (ET (EXTRACT_SUBREG (EVMERGEHI $v, $v), sub_32))>;
  def : Pat<(VT (insertelt VT:$v, ET:$x, 0)),
            (VT (EVMERGELO $x, (ET (EXTRACT_SUBREG $v, sub_32))))>;
  def : Pat<(VT (insertelt VT:$v, ET:$x, 1)),
            (VT (EVMERGEHILO $v, (INSERT_SUBREG (VT (IMPLICIT_DEF)), $x,
                                                sub_32)))>;
  }
}

// The SPE2 instructions; the intrinsic patterns below select them too.
include "PPCInstrSPE2.td"

// Bit Bit (0 lt, 1 gt, 2 eq, 3 un) of CR field cr as 0 or 1 in a GPR, for the
// SPE predicate intrinsics when CR bits are not allocatable (below -O2).
// Expanded after register allocation, when the field is known, into mfocrf
// (mfcr without FeatureMFOCRF) and rlwinm.
let hasSideEffects = 0 in
def SPE_CRBIT : PPCPostRAExpPseudo<(outs gprc:$rD), (ins crrc:$cr, u2imm:$bit)>;

// Addresses for the SPE D-form loads and stores: a base register plus a
// displacement that fits the 5-bit UIMM scaled by 1 (the SPE2 byte forms), 2,
// 4 or 8.
def SPEAddr1 : ComplexPattern<iPTR, 2, "SelectSPEAddr1", [], []>;
def SPEAddr2 : ComplexPattern<iPTR, 2, "SelectSPEAddr2", [], []>;
def SPEAddr4 : ComplexPattern<iPTR, 2, "SelectSPEAddr4", [], []>;
def SPEAddr8 : ComplexPattern<iPTR, 2, "SelectSPEAddr8", [], []>;

// SPE intrinsics (SPE2PIM 3.7.1, 3.7.2). Loads and stores use the D form when
// the displacement fits and the indexed form otherwise; predicates read one
// bit of the CR field the compare sets.
// BEGIN SPE intrinsics (generated by plans/tools/gen_spe_intrinsics.py)
def SPEu5timm : TImmLeaf<i32, [{ return isUInt<5>(Imm); }]>;
def SPEs5timm : TImmLeaf<i32, [{ return isInt<5>(Imm); }]>;
def SPEu2timm : TImmLeaf<i32, [{ return isUInt<2>(Imm); }]>;
def SPEu3timm : TImmLeaf<i32, [{ return isUInt<3>(Imm); }]>;
def SPEu4timm : TImmLeaf<i32, [{ return isUInt<4>(Imm); }]>;
def SPEu3nztimm : TImmLeaf<i32, [{ return Imm >= 1 && Imm <= 7; }]>;
def SPEu5nztimm : TImmLeaf<i32, [{ return Imm >= 1 && Imm <= 31; }]>;
def SPEdisp2 : SDNodeXForm<timm, [{
  return CurDAG->getTargetConstant(N->getZExtValue() * 2, SDLoc(N), MVT::i32);
}]>;
def SPEdisp4 : SDNodeXForm<timm, [{
  return CurDAG->getTargetConstant(N->getZExtValue() * 4, SDLoc(N), MVT::i32);
}]>;
def SPEdisp8 : SDNodeXForm<timm, [{
  return CurDAG->getTargetConstant(N->getZExtValue() * 8, SDLoc(N), MVT::i32);
}]>;
def SPEpred_all : TImmLeaf<i32, [{ return Imm == 0; }]>;
def SPEpred_any : TImmLeaf<i32, [{ return Imm == 1; }]>;
def SPEpred_upper : TImmLeaf<i32, [{ return Imm == 2; }]>;
def SPEpred_lower : TImmLeaf<i32, [{ return Imm == 3; }]>;

let Predicates = [HasSPE] in {
def : Pat<(i32 (int_ppc_spe_brinc i32:$a, i32:$b)), (BRINC $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evabs v2i32:$a)), (EVABS $a)>;
def : Pat<(v2i32 (int_ppc_spe_evaddiw v2i32:$a, SPEu5timm:$imm)), (EVADDIW SPEu5timm:$imm, $a)>;
def : Pat<(v2i32 (int_ppc_spe_evaddsmiaaw v2i32:$a)), (EVADDSMIAAW $a)>;
def : Pat<(v2i32 (int_ppc_spe_evaddssiaaw v2i32:$a)), (EVADDSSIAAW $a)>;
def : Pat<(v2i32 (int_ppc_spe_evaddumiaaw v2i32:$a)), (EVADDUMIAAW $a)>;
def : Pat<(v2i32 (int_ppc_spe_evaddusiaaw v2i32:$a)), (EVADDUSIAAW $a)>;
def : Pat<(v2i32 (int_ppc_spe_evaddw v2i32:$a, v2i32:$b)), (EVADDW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evand v2i32:$a, v2i32:$b)), (EVAND $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evandc v2i32:$a, v2i32:$b)), (EVANDC $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evcntlsw v2i32:$a)), (EVCNTLSW $a)>;
def : Pat<(v2i32 (int_ppc_spe_evcntlzw v2i32:$a)), (EVCNTLZW $a)>;
def : Pat<(v2i32 (int_ppc_spe_evdivws v2i32:$a, v2i32:$b)), (EVDIVWS $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evdivwu v2i32:$a, v2i32:$b)), (EVDIVWU $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_eveqv v2i32:$a, v2i32:$b)), (EVEQV $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evextsb v2i32:$a)), (EVEXTSB $a)>;
def : Pat<(v2i32 (int_ppc_spe_evextsh v2i32:$a)), (EVEXTSH $a)>;
def : Pat<(v2i32 (int_ppc_spe_evfsabs v2i32:$a)), (EVFSABS $a)>;
def : Pat<(v2i32 (int_ppc_spe_evfsadd v2i32:$a, v2i32:$b)), (EVFSADD $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evfscfsf v2i32:$a)), (EVFSCFSF $a)>;
def : Pat<(v2i32 (int_ppc_spe_evfscfsi v2i32:$a)), (EVFSCFSI $a)>;
def : Pat<(v2i32 (int_ppc_spe_evfscfuf v2i32:$a)), (EVFSCFUF $a)>;
def : Pat<(v2i32 (int_ppc_spe_evfscfui v2i32:$a)), (EVFSCFUI $a)>;
def : Pat<(v2i32 (int_ppc_spe_evfsctsf v2i32:$a)), (EVFSCTSF $a)>;
def : Pat<(v2i32 (int_ppc_spe_evfsctsi v2i32:$a)), (EVFSCTSI $a)>;
def : Pat<(v2i32 (int_ppc_spe_evfsctsiz v2i32:$a)), (EVFSCTSIZ $a)>;
def : Pat<(v2i32 (int_ppc_spe_evfsctuf v2i32:$a)), (EVFSCTUF $a)>;
def : Pat<(v2i32 (int_ppc_spe_evfsctui v2i32:$a)), (EVFSCTUI $a)>;
def : Pat<(v2i32 (int_ppc_spe_evfsctuiz v2i32:$a)), (EVFSCTUIZ $a)>;
def : Pat<(v2i32 (int_ppc_spe_evfsdiv v2i32:$a, v2i32:$b)), (EVFSDIV $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evfsmul v2i32:$a, v2i32:$b)), (EVFSMUL $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evfsnabs v2i32:$a)), (EVFSNABS $a)>;
def : Pat<(v2i32 (int_ppc_spe_evfsneg v2i32:$a)), (EVFSNEG $a)>;
def : Pat<(v2i32 (int_ppc_spe_evfssub v2i32:$a, v2i32:$b)), (EVFSSUB $a, $b)>;
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evldd SPEAddr8:$src)), (EVLDD SPEAddr8:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evldd ForceXForm:$src)), (EVLDDX ForceXForm:$src)>;
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evldh SPEAddr8:$src)), (EVLDH SPEAddr8:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evldh ForceXForm:$src)), (EVLDHX ForceXForm:$src)>;
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evldw SPEAddr8:$src)), (EVLDW SPEAddr8:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evldw ForceXForm:$src)), (EVLDWX ForceXForm:$src)>;
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlhhesplat SPEAddr2:$src)), (EVLHHESPLAT SPEAddr2:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlhhesplat ForceXForm:$src)), (EVLHHESPLATX ForceXForm:$src)>;
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlhhossplat SPEAddr2:$src)), (EVLHHOSSPLAT SPEAddr2:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlhhossplat ForceXForm:$src)), (EVLHHOSSPLATX ForceXForm:$src)>;
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlhhousplat SPEAddr2:$src)), (EVLHHOUSPLAT SPEAddr2:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlhhousplat ForceXForm:$src)), (EVLHHOUSPLATX ForceXForm:$src)>;
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlwhe SPEAddr4:$src)), (EVLWHE SPEAddr4:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlwhe ForceXForm:$src)), (EVLWHEX ForceXForm:$src)>;
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlwhos SPEAddr4:$src)), (EVLWHOS SPEAddr4:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlwhos ForceXForm:$src)), (EVLWHOSX ForceXForm:$src)>;
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlwhou SPEAddr4:$src)), (EVLWHOU SPEAddr4:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlwhou ForceXForm:$src)), (EVLWHOUX ForceXForm:$src)>;
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlwhsplat SPEAddr4:$src)), (EVLWHSPLAT SPEAddr4:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlwhsplat ForceXForm:$src)), (EVLWHSPLATX ForceXForm:$src)>;
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlwwsplat SPEAddr4:$src)), (EVLWWSPLAT SPEAddr4:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlwwsplat ForceXForm:$src)), (EVLWWSPLATX ForceXForm:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evmergehi v2i32:$a, v2i32:$b)), (EVMERGEHI $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmergehilo v2i32:$a, v2i32:$b)), (EVMERGEHILO $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmergelo v2i32:$a, v2i32:$b)), (EVMERGELO (i32 (EXTRACT_SUBREG $a, sub_32)), (i32 (EXTRACT_SUBREG $b, sub_32)))>;
def : Pat<(v2i32 (int_ppc_spe_evmergelohi v2i32:$a, v2i32:$b)), (EVMERGELOHI $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhegsmfaa v2i32:$a, v2i32:$b)), (EVMHEGSMFAA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhegsmfan v2i32:$a, v2i32:$b)), (EVMHEGSMFAN $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhegsmiaa v2i32:$a, v2i32:$b)), (EVMHEGSMIAA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhegsmian v2i32:$a, v2i32:$b)), (EVMHEGSMIAN $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhegumiaa v2i32:$a, v2i32:$b)), (EVMHEGUMIAA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhegumian v2i32:$a, v2i32:$b)), (EVMHEGUMIAN $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhesmf v2i32:$a, v2i32:$b)), (EVMHESMF $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhesmfa v2i32:$a, v2i32:$b)), (EVMHESMFA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhesmfaaw v2i32:$a, v2i32:$b)), (EVMHESMFAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhesmfanw v2i32:$a, v2i32:$b)), (EVMHESMFANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhesmi v2i32:$a, v2i32:$b)), (EVMHESMI $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhesmia v2i32:$a, v2i32:$b)), (EVMHESMIA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhesmiaaw v2i32:$a, v2i32:$b)), (EVMHESMIAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhesmianw v2i32:$a, v2i32:$b)), (EVMHESMIANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhessf v2i32:$a, v2i32:$b)), (EVMHESSF $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhessfa v2i32:$a, v2i32:$b)), (EVMHESSFA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhessfaaw v2i32:$a, v2i32:$b)), (EVMHESSFAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhessfanw v2i32:$a, v2i32:$b)), (EVMHESSFANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhessiaaw v2i32:$a, v2i32:$b)), (EVMHESSIAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhessianw v2i32:$a, v2i32:$b)), (EVMHESSIANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmheumi v2i32:$a, v2i32:$b)), (EVMHEUMI $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmheumia v2i32:$a, v2i32:$b)), (EVMHEUMIA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmheumiaaw v2i32:$a, v2i32:$b)), (EVMHEUMIAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmheumianw v2i32:$a, v2i32:$b)), (EVMHEUMIANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmheusiaaw v2i32:$a, v2i32:$b)), (EVMHEUSIAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmheusianw v2i32:$a, v2i32:$b)), (EVMHEUSIANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhogsmfaa v2i32:$a, v2i32:$b)), (EVMHOGSMFAA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhogsmfan v2i32:$a, v2i32:$b)), (EVMHOGSMFAN $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhogsmiaa v2i32:$a, v2i32:$b)), (EVMHOGSMIAA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhogsmian v2i32:$a, v2i32:$b)), (EVMHOGSMIAN $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhogumiaa v2i32:$a, v2i32:$b)), (EVMHOGUMIAA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhogumian v2i32:$a, v2i32:$b)), (EVMHOGUMIAN $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhosmf v2i32:$a, v2i32:$b)), (EVMHOSMF $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhosmfa v2i32:$a, v2i32:$b)), (EVMHOSMFA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhosmfaaw v2i32:$a, v2i32:$b)), (EVMHOSMFAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhosmfanw v2i32:$a, v2i32:$b)), (EVMHOSMFANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhosmi v2i32:$a, v2i32:$b)), (EVMHOSMI $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhosmia v2i32:$a, v2i32:$b)), (EVMHOSMIA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhosmiaaw v2i32:$a, v2i32:$b)), (EVMHOSMIAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhosmianw v2i32:$a, v2i32:$b)), (EVMHOSMIANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhossf v2i32:$a, v2i32:$b)), (EVMHOSSF $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhossfa v2i32:$a, v2i32:$b)), (EVMHOSSFA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhossfaaw v2i32:$a, v2i32:$b)), (EVMHOSSFAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhossfanw v2i32:$a, v2i32:$b)), (EVMHOSSFANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhossiaaw v2i32:$a, v2i32:$b)), (EVMHOSSIAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhossianw v2i32:$a, v2i32:$b)), (EVMHOSSIANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhoumi v2i32:$a, v2i32:$b)), (EVMHOUMI $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhoumia v2i32:$a, v2i32:$b)), (EVMHOUMIA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhoumiaaw v2i32:$a, v2i32:$b)), (EVMHOUMIAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhoumianw v2i32:$a, v2i32:$b)), (EVMHOUMIANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhousiaaw v2i32:$a, v2i32:$b)), (EVMHOUSIAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmhousianw v2i32:$a, v2i32:$b)), (EVMHOUSIANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmra v2i32:$a)), (EVMRA $a)>;
def : Pat<(v2i32 (int_ppc_spe_evmwhsmf v2i32:$a, v2i32:$b)), (EVMWHSMF $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwhsmfa v2i32:$a, v2i32:$b)), (EVMWHSMFA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwhsmi v2i32:$a, v2i32:$b)), (EVMWHSMI $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwhsmia v2i32:$a, v2i32:$b)), (EVMWHSMIA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwhssf v2i32:$a, v2i32:$b)), (EVMWHSSF $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwhssfa v2i32:$a, v2i32:$b)), (EVMWHSSFA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwhumi v2i32:$a, v2i32:$b)), (EVMWHUMI $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwlsmiaaw v2i32:$a, v2i32:$b)), (EVMWLSMIAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwlsmianw v2i32:$a, v2i32:$b)), (EVMWLSMIANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwlssiaaw v2i32:$a, v2i32:$b)), (EVMWLSSIAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwlssianw v2i32:$a, v2i32:$b)), (EVMWLSSIANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwlumi v2i32:$a, v2i32:$b)), (EVMWLUMI $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwlumia v2i32:$a, v2i32:$b)), (EVMWLUMIA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwlumiaaw v2i32:$a, v2i32:$b)), (EVMWLUMIAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwlumianw v2i32:$a, v2i32:$b)), (EVMWLUMIANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwlusiaaw v2i32:$a, v2i32:$b)), (EVMWLUSIAAW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwlusianw v2i32:$a, v2i32:$b)), (EVMWLUSIANW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwsmf v2i32:$a, v2i32:$b)), (EVMWSMF $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwsmfa v2i32:$a, v2i32:$b)), (EVMWSMFA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwsmfaa v2i32:$a, v2i32:$b)), (EVMWSMFAA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwsmfan v2i32:$a, v2i32:$b)), (EVMWSMFAN $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwsmi v2i32:$a, v2i32:$b)), (EVMWSMI $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwsmia v2i32:$a, v2i32:$b)), (EVMWSMIA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwsmiaa v2i32:$a, v2i32:$b)), (EVMWSMIAA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwsmian v2i32:$a, v2i32:$b)), (EVMWSMIAN $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwssf v2i32:$a, v2i32:$b)), (EVMWSSF $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwssfa v2i32:$a, v2i32:$b)), (EVMWSSFA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwssfaa v2i32:$a, v2i32:$b)), (EVMWSSFAA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwssfan v2i32:$a, v2i32:$b)), (EVMWSSFAN $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwumi v2i32:$a, v2i32:$b)), (EVMWUMI $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwumia v2i32:$a, v2i32:$b)), (EVMWUMIA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwumiaa v2i32:$a, v2i32:$b)), (EVMWUMIAA $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evmwumian v2i32:$a, v2i32:$b)), (EVMWUMIAN $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evnand v2i32:$a, v2i32:$b)), (EVNAND $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evneg v2i32:$a)), (EVNEG $a)>;
def : Pat<(v2i32 (int_ppc_spe_evnor v2i32:$a, v2i32:$b)), (EVNOR $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evor v2i32:$a, v2i32:$b)), (EVOR $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evorc v2i32:$a, v2i32:$b)), (EVORC $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evrlw v2i32:$a, v2i32:$b)), (EVRLW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evrlwi v2i32:$a, SPEu5timm:$imm)), (EVRLWI $a, SPEu5timm:$imm)>;
def : Pat<(v2i32 (int_ppc_spe_evrndw v2i32:$a)), (EVRNDW $a)>;
def : Pat<(v2i32 (int_ppc_spe_evsel_eq v2i32:$a, v2i32:$b, v2i32:$c, v2i32:$d)),
          (EVSEL $c, $d, (EVCMPEQ $a, $b))>;
def : Pat<(v2i32 (int_ppc_spe_evsel_fseq v2i32:$a, v2i32:$b, v2i32:$c, v2i32:$d)),
          (EVSEL $c, $d, (EVFSCMPEQ $a, $b))>;
def : Pat<(v2i32 (int_ppc_spe_evsel_fsgt v2i32:$a, v2i32:$b, v2i32:$c, v2i32:$d)),
          (EVSEL $c, $d, (EVFSCMPGT $a, $b))>;
def : Pat<(v2i32 (int_ppc_spe_evsel_fslt v2i32:$a, v2i32:$b, v2i32:$c, v2i32:$d)),
          (EVSEL $c, $d, (EVFSCMPLT $a, $b))>;
def : Pat<(v2i32 (int_ppc_spe_evsel_fststeq v2i32:$a, v2i32:$b, v2i32:$c, v2i32:$d)),
          (EVSEL $c, $d, (EVFSTSTEQ $a, $b))>;
def : Pat<(v2i32 (int_ppc_spe_evsel_fststgt v2i32:$a, v2i32:$b, v2i32:$c, v2i32:$d)),
          (EVSEL $c, $d, (EVFSTSTGT $a, $b))>;
def : Pat<(v2i32 (int_ppc_spe_evsel_fststlt v2i32:$a, v2i32:$b, v2i32:$c, v2i32:$d)),
          (EVSEL $c, $d, (EVFSTSTLT $a, $b))>;
def : Pat<(v2i32 (int_ppc_spe_evsel_gts v2i32:$a, v2i32:$b, v2i32:$c, v2i32:$d)),
          (EVSEL $c, $d, (EVCMPGTS $a, $b))>;
def : Pat<(v2i32 (int_ppc_spe_evsel_gtu v2i32:$a, v2i32:$b, v2i32:$c, v2i32:$d)),
          (EVSEL $c, $d, (EVCMPGTU $a, $b))>;
def : Pat<(v2i32 (int_ppc_spe_evsel_lts v2i32:$a, v2i32:$b, v2i32:$c, v2i32:$d)),
          (EVSEL $c, $d, (EVCMPLTS $a, $b))>;
def : Pat<(v2i32 (int_ppc_spe_evsel_ltu v2i32:$a, v2i32:$b, v2i32:$c, v2i32:$d)),
          (EVSEL $c, $d, (EVCMPLTU $a, $b))>;
def : Pat<(v2i32 (int_ppc_spe_evslw v2i32:$a, v2i32:$b)), (EVSLW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evslwi v2i32:$a, SPEu5timm:$imm)), (EVSLWI $a, SPEu5timm:$imm)>;
def : Pat<(v2i32 (int_ppc_spe_evsplatfi SPEs5timm:$imm)), (EVSPLATFI SPEs5timm:$imm)>;
def : Pat<(v2i32 (int_ppc_spe_evsplati SPEs5timm:$imm)), (EVSPLATI SPEs5timm:$imm)>;
def : Pat<(v2i32 (int_ppc_spe_evsrwis v2i32:$a, SPEu5timm:$imm)), (EVSRWIS $a, SPEu5timm:$imm)>;
def : Pat<(v2i32 (int_ppc_spe_evsrwiu v2i32:$a, SPEu5timm:$imm)), (EVSRWIU $a, SPEu5timm:$imm)>;
def : Pat<(v2i32 (int_ppc_spe_evsrws v2i32:$a, v2i32:$b)), (EVSRWS $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evsrwu v2i32:$a, v2i32:$b)), (EVSRWU $a, $b)>;
let AddedComplexity = 10 in
def : Pat<(int_ppc_spe_evstdd v2i32:$v, SPEAddr8:$dst), (EVSTDD $v, SPEAddr8:$dst)>;
def : Pat<(int_ppc_spe_evstdd v2i32:$v, ForceXForm:$dst), (EVSTDDX $v, ForceXForm:$dst)>;
let AddedComplexity = 10 in
def : Pat<(int_ppc_spe_evstdh v2i32:$v, SPEAddr8:$dst), (EVSTDH $v, SPEAddr8:$dst)>;
def : Pat<(int_ppc_spe_evstdh v2i32:$v, ForceXForm:$dst), (EVSTDHX $v, ForceXForm:$dst)>;
let AddedComplexity = 10 in
def : Pat<(int_ppc_spe_evstdw v2i32:$v, SPEAddr8:$dst), (EVSTDW $v, SPEAddr8:$dst)>;
def : Pat<(int_ppc_spe_evstdw v2i32:$v, ForceXForm:$dst), (EVSTDWX $v, ForceXForm:$dst)>;
let AddedComplexity = 10 in
def : Pat<(int_ppc_spe_evstwhe v2i32:$v, SPEAddr4:$dst), (EVSTWHE $v, SPEAddr4:$dst)>;
def : Pat<(int_ppc_spe_evstwhe v2i32:$v, ForceXForm:$dst), (EVSTWHEX $v, ForceXForm:$dst)>;
let AddedComplexity = 10 in
def : Pat<(int_ppc_spe_evstwho v2i32:$v, SPEAddr4:$dst), (EVSTWHO $v, SPEAddr4:$dst)>;
def : Pat<(int_ppc_spe_evstwho v2i32:$v, ForceXForm:$dst), (EVSTWHOX $v, ForceXForm:$dst)>;
let AddedComplexity = 10 in
def : Pat<(int_ppc_spe_evstwwe v2i32:$v, SPEAddr4:$dst), (EVSTWWE $v, SPEAddr4:$dst)>;
def : Pat<(int_ppc_spe_evstwwe v2i32:$v, ForceXForm:$dst), (EVSTWWEX $v, ForceXForm:$dst)>;
let AddedComplexity = 10 in
def : Pat<(int_ppc_spe_evstwwo v2i32:$v, SPEAddr4:$dst), (EVSTWWO $v, SPEAddr4:$dst)>;
def : Pat<(int_ppc_spe_evstwwo v2i32:$v, ForceXForm:$dst), (EVSTWWOX $v, ForceXForm:$dst)>;
def : Pat<(v2i32 (int_ppc_spe_evsubfsmiaaw v2i32:$a)), (EVSUBFSMIAAW $a)>;
def : Pat<(v2i32 (int_ppc_spe_evsubfssiaaw v2i32:$a)), (EVSUBFSSIAAW $a)>;
def : Pat<(v2i32 (int_ppc_spe_evsubfumiaaw v2i32:$a)), (EVSUBFUMIAAW $a)>;
def : Pat<(v2i32 (int_ppc_spe_evsubfusiaaw v2i32:$a)), (EVSUBFUSIAAW $a)>;
def : Pat<(v2i32 (int_ppc_spe_evsubfw v2i32:$a, v2i32:$b)), (EVSUBFW $a, $b)>;
def : Pat<(v2i32 (int_ppc_spe_evsubifw v2i32:$a, SPEu5timm:$imm)), (EVSUBIFW SPEu5timm:$imm, $a)>;
def : Pat<(v2i32 (int_ppc_spe_evxor v2i32:$a, v2i32:$b)), (EVXOR $a, $b)>;
}
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_circinc v2i32:$a, v2i32:$b)), (CIRCINC $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evabsb v2i32:$a)), (EVABSB $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evabsbs v2i32:$a)), (EVABSBS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evabsd v2i32:$a)), (EVABSD $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evabsdifsb v2i32:$a, v2i32:$b)), (EVABSDIFSB $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evabsdifsh v2i32:$a, v2i32:$b)), (EVABSDIFSH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evabsdifsw v2i32:$a, v2i32:$b)), (EVABSDIFSW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evabsdifub v2i32:$a, v2i32:$b)), (EVABSDIFUB $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evabsdifuh v2i32:$a, v2i32:$b)), (EVABSDIFUH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evabsdifuw v2i32:$a, v2i32:$b)), (EVABSDIFUW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evabsds v2i32:$a)), (EVABSDS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evabsh v2i32:$a)), (EVABSH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evabshs v2i32:$a)), (EVABSHS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evabss v2i32:$a)), (EVABSS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evadd2subf2h v2i32:$a, v2i32:$b)), (EVADD2SUBF2H $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evadd2subf2hss v2i32:$a, v2i32:$b)), (EVADD2SUBF2HSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddb v2i32:$a, v2i32:$b)), (EVADDB $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddbss v2i32:$a, v2i32:$b)), (EVADDBSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddbus v2i32:$a, v2i32:$b)), (EVADDBUS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddd v2i32:$a, v2i32:$b)), (EVADDD $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evadddss v2i32:$a, v2i32:$b)), (EVADDDSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evadddus v2i32:$a, v2i32:$b)), (EVADDDUS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddh v2i32:$a, v2i32:$b)), (EVADDH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddhhisw v2i32:$a, v2i32:$b)), (EVADDHHISW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddhhiuw v2i32:$a, v2i32:$b)), (EVADDHHIUW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddhlosw v2i32:$a, v2i32:$b)), (EVADDHLOSW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddhlouw v2i32:$a, v2i32:$b)), (EVADDHLOUW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddhss v2i32:$a, v2i32:$b)), (EVADDHSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddhus v2i32:$a, v2i32:$b)), (EVADDHUS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddhx v2i32:$a, v2i32:$b)), (EVADDHX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddhxss v2i32:$a, v2i32:$b)), (EVADDHXSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddhxus v2i32:$a, v2i32:$b)), (EVADDHXUS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddib v2i32:$a, SPEu5timm:$imm)), (EVADDIB $a, SPEu5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddih v2i32:$a, SPEu5timm:$imm)), (EVADDIH $a, SPEu5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddsmiaa v2i32:$a)), (EVADDSMIAA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddssiaa v2i32:$a)), (EVADDSSIAA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddsubfh v2i32:$a, v2i32:$b)), (EVADDSUBFH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddsubfhss v2i32:$a, v2i32:$b)), (EVADDSUBFHSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddsubfhx v2i32:$a, v2i32:$b)), (EVADDSUBFHX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddsubfhxss v2i32:$a, v2i32:$b)), (EVADDSUBFHXSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddsubfw v2i32:$a, v2i32:$b)), (EVADDSUBFW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddsubfwss v2i32:$a, v2i32:$b)), (EVADDSUBFWSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddsubfwx v2i32:$a, v2i32:$b)), (EVADDSUBFWX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddsubfwxss v2i32:$a, v2i32:$b)), (EVADDSUBFWXSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddusiaa v2i32:$a)), (EVADDUSIAA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddwegsf v2i32:$a, v2i32:$b)), (EVADDWEGSF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddwegsi v2i32:$a, v2i32:$b)), (EVADDWEGSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddwogsf v2i32:$a, v2i32:$b)), (EVADDWOGSF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddwogsi v2i32:$a, v2i32:$b)), (EVADDWOGSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddwss v2i32:$a, v2i32:$b)), (EVADDWSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddwus v2i32:$a, v2i32:$b)), (EVADDWUS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddwx v2i32:$a, v2i32:$b)), (EVADDWX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddwxss v2i32:$a, v2i32:$b)), (EVADDWXSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evaddwxus v2i32:$a, v2i32:$b)), (EVADDWXUS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavgbs v2i32:$a, v2i32:$b)), (EVAVGBS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavgbsr v2i32:$a, v2i32:$b)), (EVAVGBSR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavgbu v2i32:$a, v2i32:$b)), (EVAVGBU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavgbur v2i32:$a, v2i32:$b)), (EVAVGBUR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavgds v2i32:$a, v2i32:$b)), (EVAVGDS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavgdsr v2i32:$a, v2i32:$b)), (EVAVGDSR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavgdu v2i32:$a, v2i32:$b)), (EVAVGDU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavgdur v2i32:$a, v2i32:$b)), (EVAVGDUR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavghs v2i32:$a, v2i32:$b)), (EVAVGHS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavghsr v2i32:$a, v2i32:$b)), (EVAVGHSR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavghu v2i32:$a, v2i32:$b)), (EVAVGHU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavghur v2i32:$a, v2i32:$b)), (EVAVGHUR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavgws v2i32:$a, v2i32:$b)), (EVAVGWS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavgwsr v2i32:$a, v2i32:$b)), (EVAVGWSR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavgwu v2i32:$a, v2i32:$b)), (EVAVGWU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evavgwur v2i32:$a, v2i32:$b)), (EVAVGWUR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evclrbe v2i32:$a, SPEu4timm:$b)), (EVCLRBE $a, SPEu4timm:$b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evclrbo v2i32:$a, SPEu4timm:$b)), (EVCLRBO $a, SPEu4timm:$b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evclrh v2i32:$a, SPEu4timm:$b)), (EVCLRH $a, SPEu4timm:$b)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpeq SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPEQ $a, $b), sub_un))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpeq SPEpred_all, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPEQ $a, $b), 3)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpeq SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPEQ $a, $b), sub_eq))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpeq SPEpred_any, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPEQ $a, $b), 2)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpeq SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPEQ $a, $b), sub_lt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpeq SPEpred_upper, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPEQ $a, $b), 0)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpeq SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPEQ $a, $b), sub_gt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpeq SPEpred_lower, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPEQ $a, $b), 1)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgts SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTS $a, $b), sub_un))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgts SPEpred_all, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPGTS $a, $b), 3)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgts SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTS $a, $b), sub_eq))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgts SPEpred_any, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPGTS $a, $b), 2)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgts SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTS $a, $b), sub_lt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgts SPEpred_upper, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPGTS $a, $b), 0)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgts SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTS $a, $b), sub_gt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgts SPEpred_lower, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPGTS $a, $b), 1)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgtu SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTU $a, $b), sub_un))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgtu SPEpred_all, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPGTU $a, $b), 3)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgtu SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTU $a, $b), sub_eq))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgtu SPEpred_any, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPGTU $a, $b), 2)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgtu SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTU $a, $b), sub_lt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgtu SPEpred_upper, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPGTU $a, $b), 0)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgtu SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTU $a, $b), sub_gt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpgtu SPEpred_lower, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPGTU $a, $b), 1)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmplts SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTS $a, $b), sub_un))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmplts SPEpred_all, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPLTS $a, $b), 3)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmplts SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTS $a, $b), sub_eq))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmplts SPEpred_any, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPLTS $a, $b), 2)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmplts SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTS $a, $b), sub_lt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmplts SPEpred_upper, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPLTS $a, $b), 0)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmplts SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTS $a, $b), sub_gt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmplts SPEpred_lower, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPLTS $a, $b), 1)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpltu SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTU $a, $b), sub_un))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpltu SPEpred_all, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPLTU $a, $b), 3)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpltu SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTU $a, $b), sub_eq))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpltu SPEpred_any, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPLTU $a, $b), 2)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpltu SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTU $a, $b), sub_lt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpltu SPEpred_upper, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPLTU $a, $b), 0)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpltu SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTU $a, $b), sub_gt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evcmpltu SPEpred_lower, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVCMPLTU $a, $b), 1)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evcntlsh v2i32:$a)), (EVCNTLSH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evcntlzh v2i32:$a)), (EVCNTLZH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdiff2his v2i32:$a)), (EVDIFF2HIS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdiff2hisa v2i32:$a)), (EVDIFF2HISA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdiff2hisaaw v2i32:$a)), (EVDIFF2HISAAW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdivs v2i32:$a, v2i32:$b)), (EVDIVS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdivu v2i32:$a, v2i32:$b)), (EVDIVU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdivwsf v2i32:$a, v2i32:$b)), (EVDIVWSF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdivwuf v2i32:$a, v2i32:$b)), (EVDIVWUF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdlveb v2i32:$a, v2i32:$b)), (EVDLVEB $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdlveh v2i32:$a, v2i32:$b)), (EVDLVEH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdlveob v2i32:$a, v2i32:$b)), (EVDLVEOB $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdlveoh v2i32:$a, v2i32:$b)), (EVDLVEOH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdlvob v2i32:$a, v2i32:$b)), (EVDLVOB $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdlvoeb v2i32:$a, v2i32:$b)), (EVDLVOEB $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdlvoeh v2i32:$a, v2i32:$b)), (EVDLVOEH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdlvoh v2i32:$a, v2i32:$b)), (EVDLVOH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgasmf v2i32:$a, v2i32:$b)), (EVDOTP4HGASMF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgasmfa v2i32:$a, v2i32:$b)), (EVDOTP4HGASMFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgasmfaa v2i32:$a, v2i32:$b)), (EVDOTP4HGASMFAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgasmfaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTP4HGASMFAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgasmi v2i32:$a, v2i32:$b)), (EVDOTP4HGASMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgasmia v2i32:$a, v2i32:$b)), (EVDOTP4HGASMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgasmiaa v2i32:$a, v2i32:$b)), (EVDOTP4HGASMIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgasmiaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTP4HGASMIAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgasumi v2i32:$a, v2i32:$b)), (EVDOTP4HGASUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgasumia v2i32:$a, v2i32:$b)), (EVDOTP4HGASUMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgasumiaa v2i32:$a, v2i32:$b)), (EVDOTP4HGASUMIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgasumiaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTP4HGASUMIAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgaumi v2i32:$a, v2i32:$b)), (EVDOTP4HGAUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgaumia v2i32:$a, v2i32:$b)), (EVDOTP4HGAUMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgaumiaa v2i32:$a, v2i32:$b)), (EVDOTP4HGAUMIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgaumiaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTP4HGAUMIAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgssmf v2i32:$a, v2i32:$b)), (EVDOTP4HGSSMF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgssmfa v2i32:$a, v2i32:$b)), (EVDOTP4HGSSMFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgssmfaa v2i32:$a, v2i32:$b)), (EVDOTP4HGSSMFAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgssmfaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTP4HGSSMFAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgssmi v2i32:$a, v2i32:$b)), (EVDOTP4HGSSMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgssmia v2i32:$a, v2i32:$b)), (EVDOTP4HGSSMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgssmiaa v2i32:$a, v2i32:$b)), (EVDOTP4HGSSMIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hgssmiaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTP4HGSSMIAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgasmf v2i32:$a, v2i32:$b)), (EVDOTP4HXGASMF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgasmfa v2i32:$a, v2i32:$b)), (EVDOTP4HXGASMFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgasmfaa v2i32:$a, v2i32:$b)), (EVDOTP4HXGASMFAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgasmfaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTP4HXGASMFAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgasmi v2i32:$a, v2i32:$b)), (EVDOTP4HXGASMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgasmia v2i32:$a, v2i32:$b)), (EVDOTP4HXGASMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgasmiaa v2i32:$a, v2i32:$b)), (EVDOTP4HXGASMIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgasmiaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTP4HXGASMIAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgssmf v2i32:$a, v2i32:$b)), (EVDOTP4HXGSSMF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgssmfa v2i32:$a, v2i32:$b)), (EVDOTP4HXGSSMFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgssmfaa v2i32:$a, v2i32:$b)), (EVDOTP4HXGSSMFAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgssmfaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTP4HXGSSMFAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgssmi v2i32:$a, v2i32:$b)), (EVDOTP4HXGSSMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgssmia v2i32:$a, v2i32:$b)), (EVDOTP4HXGSSMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgssmiaa v2i32:$a, v2i32:$b)), (EVDOTP4HXGSSMIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotp4hxgssmiaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTP4HXGSSMIAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpbasmi v2i32:$a, v2i32:$b)), (EVDOTPBASMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpbasmia v2i32:$a, v2i32:$b)), (EVDOTPBASMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpbasmiaaw v2i32:$a, v2i32:$b)), (EVDOTPBASMIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpbasmiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPBASMIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpbasumi v2i32:$a, v2i32:$b)), (EVDOTPBASUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpbasumia v2i32:$a, v2i32:$b)), (EVDOTPBASUMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpbasumiaaw v2i32:$a, v2i32:$b)), (EVDOTPBASUMIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpbasumiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPBASUMIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpbaumi v2i32:$a, v2i32:$b)), (EVDOTPBAUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpbaumia v2i32:$a, v2i32:$b)), (EVDOTPBAUMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpbaumiaaw v2i32:$a, v2i32:$b)), (EVDOTPBAUMIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpbaumiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPBAUMIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphasmi v2i32:$a, v2i32:$b)), (EVDOTPHASMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphasmia v2i32:$a, v2i32:$b)), (EVDOTPHASMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphasmiaaw v2i32:$a, v2i32:$b)), (EVDOTPHASMIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphasmiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHASMIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphassf v2i32:$a, v2i32:$b)), (EVDOTPHASSF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphassfa v2i32:$a, v2i32:$b)), (EVDOTPHASSFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphassfaaw v2i32:$a, v2i32:$b)), (EVDOTPHASSFAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphassfaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHASSFAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphassfr v2i32:$a, v2i32:$b)), (EVDOTPHASSFR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphassfra v2i32:$a, v2i32:$b)), (EVDOTPHASSFRA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphassfraaw v2i32:$a, v2i32:$b)), (EVDOTPHASSFRAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphassfraaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHASSFRAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphassi v2i32:$a, v2i32:$b)), (EVDOTPHASSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphassia v2i32:$a, v2i32:$b)), (EVDOTPHASSIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphassiaaw v2i32:$a, v2i32:$b)), (EVDOTPHASSIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphassiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHASSIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphasumi v2i32:$a, v2i32:$b)), (EVDOTPHASUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphasumia v2i32:$a, v2i32:$b)), (EVDOTPHASUMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphasumiaaw v2i32:$a, v2i32:$b)), (EVDOTPHASUMIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphasumiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHASUMIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphasusi v2i32:$a, v2i32:$b)), (EVDOTPHASUSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphasusia v2i32:$a, v2i32:$b)), (EVDOTPHASUSIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphasusiaaw v2i32:$a, v2i32:$b)), (EVDOTPHASUSIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphasusiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHASUSIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphaumi v2i32:$a, v2i32:$b)), (EVDOTPHAUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphaumia v2i32:$a, v2i32:$b)), (EVDOTPHAUMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphaumiaaw v2i32:$a, v2i32:$b)), (EVDOTPHAUMIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphaumiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHAUMIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphausi v2i32:$a, v2i32:$b)), (EVDOTPHAUSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphausia v2i32:$a, v2i32:$b)), (EVDOTPHAUSIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphausiaaw v2i32:$a, v2i32:$b)), (EVDOTPHAUSIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphausiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHAUSIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcsmi v2i32:$a, v2i32:$b)), (EVDOTPHIHCSMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcsmia v2i32:$a, v2i32:$b)), (EVDOTPHIHCSMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcsmiaaw v2i32:$a, v2i32:$b)), (EVDOTPHIHCSMIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcsmiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHIHCSMIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcssf v2i32:$a, v2i32:$b)), (EVDOTPHIHCSSF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcssfa v2i32:$a, v2i32:$b)), (EVDOTPHIHCSSFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcssfaaw v2i32:$a, v2i32:$b)), (EVDOTPHIHCSSFAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcssfaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHIHCSSFAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcssfr v2i32:$a, v2i32:$b)), (EVDOTPHIHCSSFR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcssfra v2i32:$a, v2i32:$b)), (EVDOTPHIHCSSFRA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcssfraaw v2i32:$a, v2i32:$b)), (EVDOTPHIHCSSFRAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcssfraaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHIHCSSFRAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcssi v2i32:$a, v2i32:$b)), (EVDOTPHIHCSSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcssia v2i32:$a, v2i32:$b)), (EVDOTPHIHCSSIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcssiaaw v2i32:$a, v2i32:$b)), (EVDOTPHIHCSSIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphihcssiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHIHCSSIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphssmi v2i32:$a, v2i32:$b)), (EVDOTPHSSMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphssmia v2i32:$a, v2i32:$b)), (EVDOTPHSSMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphssmiaaw v2i32:$a, v2i32:$b)), (EVDOTPHSSMIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphssmiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHSSMIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphsssf v2i32:$a, v2i32:$b)), (EVDOTPHSSSF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphsssfa v2i32:$a, v2i32:$b)), (EVDOTPHSSSFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphsssfaaw v2i32:$a, v2i32:$b)), (EVDOTPHSSSFAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphsssfaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHSSSFAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphsssfr v2i32:$a, v2i32:$b)), (EVDOTPHSSSFR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphsssfra v2i32:$a, v2i32:$b)), (EVDOTPHSSSFRA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphsssfraaw v2i32:$a, v2i32:$b)), (EVDOTPHSSSFRAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphsssfraaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHSSSFRAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphsssiaaw v2i32:$a, v2i32:$b)), (EVDOTPHSSSIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotphsssiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPHSSSIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcsmi v2i32:$a, v2i32:$b)), (EVDOTPLOHCSMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcsmia v2i32:$a, v2i32:$b)), (EVDOTPLOHCSMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcsmiaaw v2i32:$a, v2i32:$b)), (EVDOTPLOHCSMIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcsmiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPLOHCSMIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcssf v2i32:$a, v2i32:$b)), (EVDOTPLOHCSSF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcssfa v2i32:$a, v2i32:$b)), (EVDOTPLOHCSSFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcssfaaw v2i32:$a, v2i32:$b)), (EVDOTPLOHCSSFAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcssfaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPLOHCSSFAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcssfr v2i32:$a, v2i32:$b)), (EVDOTPLOHCSSFR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcssfra v2i32:$a, v2i32:$b)), (EVDOTPLOHCSSFRA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcssfraaw v2i32:$a, v2i32:$b)), (EVDOTPLOHCSSFRAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcssfraaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPLOHCSSFRAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcssi v2i32:$a, v2i32:$b)), (EVDOTPLOHCSSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcssia v2i32:$a, v2i32:$b)), (EVDOTPLOHCSSIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcssiaaw v2i32:$a, v2i32:$b)), (EVDOTPLOHCSSIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotplohcssiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPLOHCSSIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwasmi v2i32:$a, v2i32:$b)), (EVDOTPWASMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwasmia v2i32:$a, v2i32:$b)), (EVDOTPWASMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwasmiaa v2i32:$a, v2i32:$b)), (EVDOTPWASMIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwasmiaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWASMIAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwassi v2i32:$a, v2i32:$b)), (EVDOTPWASSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwassia v2i32:$a, v2i32:$b)), (EVDOTPWASSIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwassiaa v2i32:$a, v2i32:$b)), (EVDOTPWASSIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwassiaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWASSIAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwasumi v2i32:$a, v2i32:$b)), (EVDOTPWASUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwasumia v2i32:$a, v2i32:$b)), (EVDOTPWASUMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwasumiaa v2i32:$a, v2i32:$b)), (EVDOTPWASUMIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwasumiaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWASUMIAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwasusi v2i32:$a, v2i32:$b)), (EVDOTPWASUSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwasusia v2i32:$a, v2i32:$b)), (EVDOTPWASUSIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwasusiaa v2i32:$a, v2i32:$b)), (EVDOTPWASUSIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwasusiaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWASUSIAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwaumi v2i32:$a, v2i32:$b)), (EVDOTPWAUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwaumia v2i32:$a, v2i32:$b)), (EVDOTPWAUMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwaumiaa v2i32:$a, v2i32:$b)), (EVDOTPWAUMIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwaumiaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWAUMIAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwausi v2i32:$a, v2i32:$b)), (EVDOTPWAUSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwausia v2i32:$a, v2i32:$b)), (EVDOTPWAUSIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwausiaa v2i32:$a, v2i32:$b)), (EVDOTPWAUSIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwausiaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWAUSIAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcsmi v2i32:$a, v2i32:$b)), (EVDOTPWCSMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcsmia v2i32:$a, v2i32:$b)), (EVDOTPWCSMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcsmiaaw v2i32:$a, v2i32:$b)), (EVDOTPWCSMIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcsmiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWCSMIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcssf v2i32:$a, v2i32:$b)), (EVDOTPWCSSF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcssfa v2i32:$a, v2i32:$b)), (EVDOTPWCSSFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcssfaaw v2i32:$a, v2i32:$b)), (EVDOTPWCSSFAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcssfaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWCSSFAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcssfr v2i32:$a, v2i32:$b)), (EVDOTPWCSSFR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcssfra v2i32:$a, v2i32:$b)), (EVDOTPWCSSFRA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcssfraaw v2i32:$a, v2i32:$b)), (EVDOTPWCSSFRAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcssfraaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWCSSFRAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcssi v2i32:$a, v2i32:$b)), (EVDOTPWCSSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcssia v2i32:$a, v2i32:$b)), (EVDOTPWCSSIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcssiaaw v2i32:$a, v2i32:$b)), (EVDOTPWCSSIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwcssiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWCSSIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgasmf v2i32:$a, v2i32:$b)), (EVDOTPWGASMF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgasmfa v2i32:$a, v2i32:$b)), (EVDOTPWGASMFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgasmfaa v2i32:$a, v2i32:$b)), (EVDOTPWGASMFAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgasmfaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWGASMFAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgasmfr v2i32:$a, v2i32:$b)), (EVDOTPWGASMFR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgasmfra v2i32:$a, v2i32:$b)), (EVDOTPWGASMFRA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgasmfraa v2i32:$a, v2i32:$b)), (EVDOTPWGASMFRAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgasmfraa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWGASMFRAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgssmf v2i32:$a, v2i32:$b)), (EVDOTPWGSSMF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgssmfa v2i32:$a, v2i32:$b)), (EVDOTPWGSSMFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgssmfaa v2i32:$a, v2i32:$b)), (EVDOTPWGSSMFAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgssmfaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWGSSMFAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgssmfr v2i32:$a, v2i32:$b)), (EVDOTPWGSSMFR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgssmfra v2i32:$a, v2i32:$b)), (EVDOTPWGSSMFRA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgssmfraa v2i32:$a, v2i32:$b)), (EVDOTPWGSSMFRAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwgssmfraa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWGSSMFRAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwssmi v2i32:$a, v2i32:$b)), (EVDOTPWSSMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwssmia v2i32:$a, v2i32:$b)), (EVDOTPWSSMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwssmiaa v2i32:$a, v2i32:$b)), (EVDOTPWSSMIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwssmiaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWSSMIAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwsssiaa v2i32:$a, v2i32:$b)), (EVDOTPWSSSIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwsssiaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWSSSIAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgasmf v2i32:$a, v2i32:$b)), (EVDOTPWXGASMF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgasmfa v2i32:$a, v2i32:$b)), (EVDOTPWXGASMFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgasmfaa v2i32:$a, v2i32:$b)), (EVDOTPWXGASMFAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgasmfaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWXGASMFAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgasmfr v2i32:$a, v2i32:$b)), (EVDOTPWXGASMFR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgasmfra v2i32:$a, v2i32:$b)), (EVDOTPWXGASMFRA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgasmfraa v2i32:$a, v2i32:$b)), (EVDOTPWXGASMFRAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgasmfraa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWXGASMFRAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgssmf v2i32:$a, v2i32:$b)), (EVDOTPWXGSSMF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgssmfa v2i32:$a, v2i32:$b)), (EVDOTPWXGSSMFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgssmfaa v2i32:$a, v2i32:$b)), (EVDOTPWXGSSMFAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgssmfaa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWXGSSMFAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgssmfr v2i32:$a, v2i32:$b)), (EVDOTPWXGSSMFR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgssmfra v2i32:$a, v2i32:$b)), (EVDOTPWXGSSMFRA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgssmfraa v2i32:$a, v2i32:$b)), (EVDOTPWXGSSMFRAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evdotpwxgssmfraa3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVDOTPWXGSSMFRAA3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evextsbh v2i32:$a)), (EVEXTSBH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evextsw v2i32:$a)), (EVEXTSW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evextzb v2i32:$a)), (EVEXTZB $a)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfsaddsub v2i32:$a, v2i32:$b)), (EVFSADDSUB $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfsaddsubx v2i32:$a, v2i32:$b)), (EVFSADDSUBX $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfsaddx v2i32:$a, v2i32:$b)), (EVFSADDX $a, $b)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpeq SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPEQ $a, $b), sub_un))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpeq SPEpred_all, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSCMPEQ $a, $b), 3)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpeq SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPEQ $a, $b), sub_eq))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpeq SPEpred_any, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSCMPEQ $a, $b), 2)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpeq SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPEQ $a, $b), sub_lt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpeq SPEpred_upper, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSCMPEQ $a, $b), 0)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpeq SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPEQ $a, $b), sub_gt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpeq SPEpred_lower, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSCMPEQ $a, $b), 1)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpgt SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPGT $a, $b), sub_un))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpgt SPEpred_all, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSCMPGT $a, $b), 3)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpgt SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPGT $a, $b), sub_eq))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpgt SPEpred_any, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSCMPGT $a, $b), 2)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpgt SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPGT $a, $b), sub_lt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpgt SPEpred_upper, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSCMPGT $a, $b), 0)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpgt SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPGT $a, $b), sub_gt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmpgt SPEpred_lower, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSCMPGT $a, $b), 1)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmplt SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPLT $a, $b), sub_un))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmplt SPEpred_all, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSCMPLT $a, $b), 3)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmplt SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPLT $a, $b), sub_eq))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmplt SPEpred_any, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSCMPLT $a, $b), 2)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmplt SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPLT $a, $b), sub_lt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmplt SPEpred_upper, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSCMPLT $a, $b), 0)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmplt SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPLT $a, $b), sub_gt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfscmplt SPEpred_lower, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSCMPLT $a, $b), 1)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfsdiff v2i32:$a, v2i32:$b)), (EVFSDIFF $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfsdiffsum v2i32:$a, v2i32:$b)), (EVFSDIFFSUM $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfsmax v2i32:$a, v2i32:$b)), (EVFSMAX $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfsmin v2i32:$a, v2i32:$b)), (EVFSMIN $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfsmule v2i32:$a, v2i32:$b)), (EVFSMULE $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfsmulo v2i32:$a, v2i32:$b)), (EVFSMULO $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfsmulx v2i32:$a, v2i32:$b)), (EVFSMULX $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfssqrt v2i32:$a)), (EVFSSQRT $a)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfssubadd v2i32:$a, v2i32:$b)), (EVFSSUBADD $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfssubaddx v2i32:$a, v2i32:$b)), (EVFSSUBADDX $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfssubx v2i32:$a, v2i32:$b)), (EVFSSUBX $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfssum v2i32:$a, v2i32:$b)), (EVFSSUM $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfssumdiff v2i32:$a, v2i32:$b)), (EVFSSUMDIFF $a, $b)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststeq SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTEQ $a, $b), sub_un))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststeq SPEpred_all, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSTSTEQ $a, $b), 3)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststeq SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTEQ $a, $b), sub_eq))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststeq SPEpred_any, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSTSTEQ $a, $b), 2)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststeq SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTEQ $a, $b), sub_lt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststeq SPEpred_upper, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSTSTEQ $a, $b), 0)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststeq SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTEQ $a, $b), sub_gt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststeq SPEpred_lower, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSTSTEQ $a, $b), 1)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststgt SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTGT $a, $b), sub_un))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststgt SPEpred_all, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSTSTGT $a, $b), 3)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststgt SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTGT $a, $b), sub_eq))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststgt SPEpred_any, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSTSTGT $a, $b), 2)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststgt SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTGT $a, $b), sub_lt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststgt SPEpred_upper, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSTSTGT $a, $b), 0)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststgt SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTGT $a, $b), sub_gt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststgt SPEpred_lower, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSTSTGT $a, $b), 1)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststlt SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTLT $a, $b), sub_un))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststlt SPEpred_all, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSTSTLT $a, $b), 3)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststlt SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTLT $a, $b), sub_eq))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststlt SPEpred_any, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSTSTLT $a, $b), 2)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststlt SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTLT $a, $b), sub_lt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststlt SPEpred_upper, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSTSTLT $a, $b), 0)>;
let Predicates = [HasSPE, UseCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststlt SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTLT $a, $b), sub_gt))>;
let Predicates = [HasSPE, NoCRBits] in
def : Pat<(i32 (int_ppc_spe_evfststlt SPEpred_lower, v2i32:$a, v2i32:$b)),
          (SPE_CRBIT (EVFSTSTLT $a, $b), 1)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evilveh v2i32:$a, v2i32:$b)), (EVILVEH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evilveoh v2i32:$a, v2i32:$b)), (EVILVEOH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evilvhih v2i32:$a, v2i32:$b)), (EVILVHIH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evilvhiloh v2i32:$a, v2i32:$b)), (EVILVHILOH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evilvloh v2i32:$a, v2i32:$b)), (EVILVLOH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evilvlohih v2i32:$a, v2i32:$b)), (EVILVLOHIH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evilvoeh v2i32:$a, v2i32:$b)), (EVILVOEH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evilvoh v2i32:$a, v2i32:$b)), (EVILVOH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evinsb v2i32:$a, v2i32:$b, SPEu3timm:$c, SPEu3timm:$s)), (EVINSB $a, $b, SPEu3timm:$s, SPEu3timm:$c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evinsh v2i32:$a, v2i32:$b, SPEu2timm:$c, SPEu2timm:$s)), (EVINSH $a, $b, SPEu2timm:$s, SPEu2timm:$c)>;
let Predicates = [HasSPE, HasSPE2] in {
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlbbsplatb SPEAddr1:$src)), (EVLBBSPLATB SPEAddr1:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlbbsplatb ForceXForm:$src)), (EVLBBSPLATBX ForceXForm:$src)>;
}
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlbbsplatbmx v2i32:$a, i32:$b), (EVLBBSPLATBMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlbbsplatbu iPTR:$p, SPEu5nztimm:$n), (EVLBBSPLATBU SPEu5nztimm:$n, $p)>;
let Predicates = [HasSPE, HasSPE2] in {
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evldb SPEAddr8:$src)), (EVLDB SPEAddr8:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evldb ForceXForm:$src)), (EVLDBX ForceXForm:$src)>;
}
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evldbmx v2i32:$a, i32:$b), (EVLDBMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evldbu iPTR:$p, SPEu5nztimm:$n), (EVLDBU (SPEdisp8 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlddmx v2i32:$a, i32:$b), (EVLDDMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlddu iPTR:$p, SPEu5nztimm:$n), (EVLDDU (SPEdisp8 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evldhmx v2i32:$a, i32:$b), (EVLDHMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evldhu iPTR:$p, SPEu5nztimm:$n), (EVLDHU (SPEdisp8 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evldwmx v2i32:$a, i32:$b), (EVLDWMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evldwu iPTR:$p, SPEu5nztimm:$n), (EVLDWU (SPEdisp8 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlhhesplatmx v2i32:$a, i32:$b), (EVLHHESPLATMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlhhesplatu iPTR:$p, SPEu5nztimm:$n), (EVLHHESPLATU (SPEdisp2 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlhhossplatmx v2i32:$a, i32:$b), (EVLHHOSSPLATMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlhhossplatu iPTR:$p, SPEu5nztimm:$n), (EVLHHOSSPLATU (SPEdisp2 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlhhousplatmx v2i32:$a, i32:$b), (EVLHHOUSPLATMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlhhousplatu iPTR:$p, SPEu5nztimm:$n), (EVLHHOUSPLATU (SPEdisp2 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in {
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlhhsplath SPEAddr2:$src)), (EVLHHSPLATH SPEAddr2:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlhhsplath ForceXForm:$src)), (EVLHHSPLATHX ForceXForm:$src)>;
}
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlhhsplathmx v2i32:$a, i32:$b), (EVLHHSPLATHMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlhhsplathu iPTR:$p, SPEu5nztimm:$n), (EVLHHSPLATHU (SPEdisp2 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evlvsl v2i32:$a, v2i32:$b)), (EVLVSL (i32 (EXTRACT_SUBREG $a, sub_32)), (i32 (EXTRACT_SUBREG $b, sub_32)))>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evlvsr v2i32:$a, v2i32:$b)), (EVLVSR (i32 (EXTRACT_SUBREG $a, sub_32)), (i32 (EXTRACT_SUBREG $b, sub_32)))>;
let Predicates = [HasSPE, HasSPE2] in {
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlwbe SPEAddr4:$src)), (EVLWBE SPEAddr4:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlwbe ForceXForm:$src)), (EVLWBEX ForceXForm:$src)>;
}
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwbemx v2i32:$a, i32:$b), (EVLWBEMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwbeu iPTR:$p, SPEu5nztimm:$n), (EVLWBEU (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in {
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlwbos SPEAddr4:$src)), (EVLWBOS SPEAddr4:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlwbos ForceXForm:$src)), (EVLWBOSX ForceXForm:$src)>;
}
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwbosmx v2i32:$a, i32:$b), (EVLWBOSMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwbosu iPTR:$p, SPEu5nztimm:$n), (EVLWBOSU (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in {
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlwbou SPEAddr4:$src)), (EVLWBOU SPEAddr4:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlwbou ForceXForm:$src)), (EVLWBOUX ForceXForm:$src)>;
}
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwboumx v2i32:$a, i32:$b), (EVLWBOUMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwbouu iPTR:$p, SPEu5nztimm:$n), (EVLWBOUU (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in {
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlwbsplatw SPEAddr4:$src)), (EVLWBSPLATW SPEAddr4:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlwbsplatw ForceXForm:$src)), (EVLWBSPLATWX ForceXForm:$src)>;
}
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwbsplatwmx v2i32:$a, i32:$b), (EVLWBSPLATWMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwbsplatwu iPTR:$p, SPEu5nztimm:$n), (EVLWBSPLATWU (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwhemx v2i32:$a, i32:$b), (EVLWHEMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwheu iPTR:$p, SPEu5nztimm:$n), (EVLWHEU (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwhosmx v2i32:$a, i32:$b), (EVLWHOSMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwhosu iPTR:$p, SPEu5nztimm:$n), (EVLWHOSU (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwhoumx v2i32:$a, i32:$b), (EVLWHOUMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwhouu iPTR:$p, SPEu5nztimm:$n), (EVLWHOUU (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwhsplatmx v2i32:$a, i32:$b), (EVLWHSPLATMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwhsplatu iPTR:$p, SPEu5nztimm:$n), (EVLWHSPLATU (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in {
let AddedComplexity = 10 in
def : Pat<(v2i32 (int_ppc_spe_evlwhsplatw SPEAddr4:$src)), (EVLWHSPLATW SPEAddr4:$src)>;
def : Pat<(v2i32 (int_ppc_spe_evlwhsplatw ForceXForm:$src)), (EVLWHSPLATWX ForceXForm:$src)>;
}
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwhsplatwmx v2i32:$a, i32:$b), (EVLWHSPLATWMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwhsplatwu iPTR:$p, SPEu5nztimm:$n), (EVLWHSPLATWU (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwwsplatmx v2i32:$a, i32:$b), (EVLWWSPLATMX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evlwwsplatu iPTR:$p, SPEu5nztimm:$n), (EVLWWSPLATU (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmar)), (EVMAR)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxbpsh v2i32:$a)), (EVMAXBPSH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxbpuh v2i32:$a)), (EVMAXBPUH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxbs v2i32:$a, v2i32:$b)), (EVMAXBS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxbu v2i32:$a, v2i32:$b)), (EVMAXBU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxds v2i32:$a, v2i32:$b)), (EVMAXDS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxdu v2i32:$a, v2i32:$b)), (EVMAXDU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxhpsw v2i32:$a)), (EVMAXHPSW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxhpuw v2i32:$a)), (EVMAXHPUW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxhs v2i32:$a, v2i32:$b)), (EVMAXHS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxhu v2i32:$a, v2i32:$b)), (EVMAXHU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxmagws v2i32:$a, v2i32:$b)), (EVMAXMAGWS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxwpsd v2i32:$a)), (EVMAXWPSD $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxwpud v2i32:$a)), (EVMAXWPUD $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxws v2i32:$a, v2i32:$b)), (EVMAXWS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmaxwu v2i32:$a, v2i32:$b)), (EVMAXWU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbesmi v2i32:$a, v2i32:$b)), (EVMBESMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbesmia v2i32:$a, v2i32:$b)), (EVMBESMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbesmiaah v2i32:$a, v2i32:$b)), (EVMBESMIAAH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbesmianh v2i32:$a, v2i32:$b)), (EVMBESMIANH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbessiaah v2i32:$a, v2i32:$b)), (EVMBESSIAAH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbessianh v2i32:$a, v2i32:$b)), (EVMBESSIANH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbesumi v2i32:$a, v2i32:$b)), (EVMBESUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbesumia v2i32:$a, v2i32:$b)), (EVMBESUMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbesumiaah v2i32:$a, v2i32:$b)), (EVMBESUMIAAH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbesumianh v2i32:$a, v2i32:$b)), (EVMBESUMIANH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbesusiaah v2i32:$a, v2i32:$b)), (EVMBESUSIAAH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbesusianh v2i32:$a, v2i32:$b)), (EVMBESUSIANH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbeumi v2i32:$a, v2i32:$b)), (EVMBEUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbeumia v2i32:$a, v2i32:$b)), (EVMBEUMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbeumiaah v2i32:$a, v2i32:$b)), (EVMBEUMIAAH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbeumianh v2i32:$a, v2i32:$b)), (EVMBEUMIANH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbeusiaah v2i32:$a, v2i32:$b)), (EVMBEUSIAAH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbeusianh v2i32:$a, v2i32:$b)), (EVMBEUSIANH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbosmi v2i32:$a, v2i32:$b)), (EVMBOSMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbosmia v2i32:$a, v2i32:$b)), (EVMBOSMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbosmiaah v2i32:$a, v2i32:$b)), (EVMBOSMIAAH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbosmianh v2i32:$a, v2i32:$b)), (EVMBOSMIANH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbossiaah v2i32:$a, v2i32:$b)), (EVMBOSSIAAH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbossianh v2i32:$a, v2i32:$b)), (EVMBOSSIANH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbosumi v2i32:$a, v2i32:$b)), (EVMBOSUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbosumia v2i32:$a, v2i32:$b)), (EVMBOSUMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbosumiaah v2i32:$a, v2i32:$b)), (EVMBOSUMIAAH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbosumianh v2i32:$a, v2i32:$b)), (EVMBOSUMIANH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbosusiaah v2i32:$a, v2i32:$b)), (EVMBOSUSIAAH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbosusianh v2i32:$a, v2i32:$b)), (EVMBOSUSIANH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmboumi v2i32:$a, v2i32:$b)), (EVMBOUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmboumia v2i32:$a, v2i32:$b)), (EVMBOUMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmboumiaah v2i32:$a, v2i32:$b)), (EVMBOUMIAAH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmboumianh v2i32:$a, v2i32:$b)), (EVMBOUMIANH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbousiaah v2i32:$a, v2i32:$b)), (EVMBOUSIAAH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmbousianh v2i32:$a, v2i32:$b)), (EVMBOUSIANH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhesumi v2i32:$a, v2i32:$b)), (EVMHESUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhesumia v2i32:$a, v2i32:$b)), (EVMHESUMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhesumiaaw v2i32:$a, v2i32:$b)), (EVMHESUMIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhesumianw v2i32:$a, v2i32:$b)), (EVMHESUMIANW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhesusiaaw v2i32:$a, v2i32:$b)), (EVMHESUSIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhesusianw v2i32:$a, v2i32:$b)), (EVMHESUSIANW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhosumi v2i32:$a, v2i32:$b)), (EVMHOSUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhosumia v2i32:$a, v2i32:$b)), (EVMHOSUMIA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhosumiaaw v2i32:$a, v2i32:$b)), (EVMHOSUMIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhosumianw v2i32:$a, v2i32:$b)), (EVMHOSUMIANW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhosusiaaw v2i32:$a, v2i32:$b)), (EVMHOSUSIAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhosusianw v2i32:$a, v2i32:$b)), (EVMHOSUSIANW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhssf v2i32:$a, v2i32:$b)), (EVMHSSF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhssfr v2i32:$a, v2i32:$b)), (EVMHSSFR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhssi v2i32:$a, v2i32:$b)), (EVMHSSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhsusi v2i32:$a, v2i32:$b)), (EVMHSUSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhumi v2i32:$a, v2i32:$b)), (EVMHUMI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmhusi v2i32:$a, v2i32:$b)), (EVMHUSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evminbpsh v2i32:$a)), (EVMINBPSH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evminbpuh v2i32:$a)), (EVMINBPUH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evminbs v2i32:$a, v2i32:$b)), (EVMINBS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evminbu v2i32:$a, v2i32:$b)), (EVMINBU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evminds v2i32:$a, v2i32:$b)), (EVMINDS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmindu v2i32:$a, v2i32:$b)), (EVMINDU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evminhpsw v2i32:$a)), (EVMINHPSW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evminhpuw v2i32:$a)), (EVMINHPUW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evminhs v2i32:$a, v2i32:$b)), (EVMINHS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evminhu v2i32:$a, v2i32:$b)), (EVMINHU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evminwpsd v2i32:$a)), (EVMINWPSD $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evminwpud v2i32:$a)), (EVMINWPUD $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evminws v2i32:$a, v2i32:$b)), (EVMINWS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evminwu v2i32:$a, v2i32:$b)), (EVMINWU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwehgsmf v2i32:$a, v2i32:$b)), (EVMWEHGSMF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwehgsmfa v2i32:$a, v2i32:$b)), (EVMWEHGSMFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwehgsmfaa v2i32:$a, v2i32:$b)), (EVMWEHGSMFAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwehgsmfan v2i32:$a, v2i32:$b)), (EVMWEHGSMFAN $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwehgsmfr v2i32:$a, v2i32:$b)), (EVMWEHGSMFR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwehgsmfra v2i32:$a, v2i32:$b)), (EVMWEHGSMFRA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwehgsmfraa v2i32:$a, v2i32:$b)), (EVMWEHGSMFRAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwehgsmfran v2i32:$a, v2i32:$b)), (EVMWEHGSMFRAN $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwhssfaaw v2i32:$a, v2i32:$b)), (EVMWHSSFAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwhssfaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVMWHSSFAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwhssfanw v2i32:$a, v2i32:$b)), (EVMWHSSFANW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwhssfanw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVMWHSSFANW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwhssfr v2i32:$a, v2i32:$b)), (EVMWHSSFR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwhssfra v2i32:$a, v2i32:$b)), (EVMWHSSFRA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwhssfraaw v2i32:$a, v2i32:$b)), (EVMWHSSFRAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwhssfraaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVMWHSSFRAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwhssfranw v2i32:$a, v2i32:$b)), (EVMWHSSFRANW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwhssfranw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVMWHSSFRANW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwlsmiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVMWLSMIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwlsmianw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVMWLSMIANW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwlssiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVMWLSSIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwlssianw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVMWLSSIANW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwlumiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVMWLUMIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwlumianw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVMWLUMIANW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwlusiaaw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVMWLUSIAAW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwlusianw3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVMWLUSIANW3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwohgsmf v2i32:$a, v2i32:$b)), (EVMWOHGSMF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwohgsmfa v2i32:$a, v2i32:$b)), (EVMWOHGSMFA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwohgsmfaa v2i32:$a, v2i32:$b)), (EVMWOHGSMFAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwohgsmfan v2i32:$a, v2i32:$b)), (EVMWOHGSMFAN $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwohgsmfr v2i32:$a, v2i32:$b)), (EVMWOHGSMFR $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwohgsmfra v2i32:$a, v2i32:$b)), (EVMWOHGSMFRA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwohgsmfraa v2i32:$a, v2i32:$b)), (EVMWOHGSMFRAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwohgsmfran v2i32:$a, v2i32:$b)), (EVMWOHGSMFRAN $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwssiaa v2i32:$a, v2i32:$b)), (EVMWSSIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwssian v2i32:$a, v2i32:$b)), (EVMWSSIAN $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwssiw v2i32:$a, v2i32:$b)), (EVMWSSIW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwusiaa v2i32:$a, v2i32:$b)), (EVMWUSIAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwusian v2i32:$a, v2i32:$b)), (EVMWUSIAN $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evmwusiw v2i32:$a, v2i32:$b)), (EVMWUSIW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evnegb v2i32:$a)), (EVNEGB $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evnegbo v2i32:$a)), (EVNEGBO $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evnegbos v2i32:$a)), (EVNEGBOS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evnegbs v2i32:$a)), (EVNEGBS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evnegd v2i32:$a)), (EVNEGD $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evnegds v2i32:$a)), (EVNEGDS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evnegh v2i32:$a)), (EVNEGH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evnegho v2i32:$a)), (EVNEGHO $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evneghos v2i32:$a)), (EVNEGHOS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evneghs v2i32:$a)), (EVNEGHS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evnegs v2i32:$a)), (EVNEGS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evnegwo v2i32:$a)), (EVNEGWO $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evnegwos v2i32:$a)), (EVNEGWOS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evperm v2i32:$a, v2i32:$b)), (EVPERM $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evperm2 v2i32:$a, v2i32:$b, v2i32:$c)), (EVPERM2 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evperm3 v2i32:$a, v2i32:$b, v2i32:$c)), (EVPERM3 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpksdshefrs v2i32:$a, v2i32:$b)), (EVPKSDSHEFRS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpksdswfrs v2i32:$a, v2i32:$b)), (EVPKSDSWFRS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpksdsws v2i32:$a, v2i32:$b)), (EVPKSDSWS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpkshsbs v2i32:$a, v2i32:$b)), (EVPKSHSBS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpkshubs v2i32:$a, v2i32:$b)), (EVPKSHUBS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpkswgswfrs v2i32:$a, v2i32:$b)), (EVPKSWGSWFRS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpkswshfrs v2i32:$a, v2i32:$b)), (EVPKSWSHFRS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpkswshilvfrs v2i32:$a, v2i32:$b)), (EVPKSWSHILVFRS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpkswshilvs v2i32:$a, v2i32:$b)), (EVPKSWSHILVS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpkswshs v2i32:$a, v2i32:$b)), (EVPKSWSHS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpkswuhs v2i32:$a, v2i32:$b)), (EVPKSWUHS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpkuduws v2i32:$a, v2i32:$b)), (EVPKUDUWS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpkuhubs v2i32:$a, v2i32:$b)), (EVPKUHUBS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpkuwuhs v2i32:$a, v2i32:$b)), (EVPKUWUHS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evpopcntb v2i32:$a)), (EVPOPCNTB $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrlb v2i32:$a, v2i32:$b)), (EVRLB $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrlbi v2i32:$a, SPEu5timm:$imm)), (EVRLBI $a, SPEu5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrlh v2i32:$a, v2i32:$b)), (EVRLH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrlhi v2i32:$a, SPEu5timm:$imm)), (EVRLHI $a, SPEu5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrnddnw v2i32:$a)), (EVRNDDNW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrnddnwss v2i32:$a)), (EVRNDDNWSS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrnddnwus v2i32:$a)), (EVRNDDNWUS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrnddw v2i32:$a)), (EVRNDDW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrnddwss v2i32:$a)), (EVRNDDWSS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrnddwus v2i32:$a)), (EVRNDDWUS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrndhb v2i32:$a)), (EVRNDHB $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrndhbss v2i32:$a)), (EVRNDHBSS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrndhbus v2i32:$a)), (EVRNDHBUS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrndhnb v2i32:$a)), (EVRNDHNB $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrndhnbss v2i32:$a)), (EVRNDHNBSS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrndhnbus v2i32:$a)), (EVRNDHNBUS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrndwhss v2i32:$a)), (EVRNDWHSS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrndwhus v2i32:$a)), (EVRNDWHUS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrndwnh v2i32:$a)), (EVRNDWNH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrndwnhss v2i32:$a)), (EVRNDWNHSS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evrndwnhus v2i32:$a)), (EVRNDWNHUS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsad2sh v2i32:$a, v2i32:$b)), (EVSAD2SH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsad2sha v2i32:$a, v2i32:$b)), (EVSAD2SHA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsad2shaaw v2i32:$a, v2i32:$b)), (EVSAD2SHAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsad2uh v2i32:$a, v2i32:$b)), (EVSAD2UH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsad2uha v2i32:$a, v2i32:$b)), (EVSAD2UHA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsad2uhaaw v2i32:$a, v2i32:$b)), (EVSAD2UHAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsad4sb v2i32:$a, v2i32:$b)), (EVSAD4SB $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsad4sba v2i32:$a, v2i32:$b)), (EVSAD4SBA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsad4sbaaw v2i32:$a, v2i32:$b)), (EVSAD4SBAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsad4ub v2i32:$a, v2i32:$b)), (EVSAD4UB $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsad4uba v2i32:$a, v2i32:$b)), (EVSAD4UBA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsad4ubaaw v2i32:$a, v2i32:$b)), (EVSAD4UBAAW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsadsw v2i32:$a, v2i32:$b)), (EVSADSW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsadswa v2i32:$a, v2i32:$b)), (EVSADSWA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsadswaa v2i32:$a, v2i32:$b)), (EVSADSWAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsaduw v2i32:$a, v2i32:$b)), (EVSADUW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsaduwa v2i32:$a, v2i32:$b)), (EVSADUWA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsaduwaa v2i32:$a, v2i32:$b)), (EVSADUWAA $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatsbub v2i32:$a)), (EVSATSBUB $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatsdsw v2i32:$a)), (EVSATSDSW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatsduw v2i32:$a)), (EVSATSDUW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatshsb v2i32:$a)), (EVSATSHSB $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatshub v2i32:$a)), (EVSATSHUB $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatshuh v2i32:$a)), (EVSATSHUH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatswgsdf v2i32:$a)), (EVSATSWGSDF $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatswsh v2i32:$a)), (EVSATSWSH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatswuh v2i32:$a)), (EVSATSWUH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatswuw v2i32:$a)), (EVSATSWUW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatubsb v2i32:$a)), (EVSATUBSB $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatuduw v2i32:$a)), (EVSATUDUW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatuhsh v2i32:$a)), (EVSATUHSH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatuhub v2i32:$a)), (EVSATUHUB $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatuwsw v2i32:$a)), (EVSATUWSW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsatuwuh v2i32:$a)), (EVSATUWUH $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evselbit v2i32:$a, v2i32:$b, v2i32:$c)), (EVSELBIT $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evselbitm0 v2i32:$a, v2i32:$b, v2i32:$c)), (EVSELBITM0 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evselbitm1 v2i32:$a, v2i32:$b, v2i32:$c)), (EVSELBITM1 $a, $b, $c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evseteqb v2i32:$a, v2i32:$b)), (EVSETEQB $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evseteqb_rc v2i32:$a, v2i32:$b)), (EVSETEQB_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evseteqh v2i32:$a, v2i32:$b)), (EVSETEQH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evseteqh_rc v2i32:$a, v2i32:$b)), (EVSETEQH_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evseteqw v2i32:$a, v2i32:$b)), (EVSETEQW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evseteqw_rc v2i32:$a, v2i32:$b)), (EVSETEQW_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetgtbs v2i32:$a, v2i32:$b)), (EVSETGTBS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetgtbs_rc v2i32:$a, v2i32:$b)), (EVSETGTBS_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetgtbu v2i32:$a, v2i32:$b)), (EVSETGTBU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetgtbu_rc v2i32:$a, v2i32:$b)), (EVSETGTBU_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetgths v2i32:$a, v2i32:$b)), (EVSETGTHS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetgths_rc v2i32:$a, v2i32:$b)), (EVSETGTHS_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetgthu v2i32:$a, v2i32:$b)), (EVSETGTHU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetgthu_rc v2i32:$a, v2i32:$b)), (EVSETGTHU_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetgtws v2i32:$a, v2i32:$b)), (EVSETGTWS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetgtws_rc v2i32:$a, v2i32:$b)), (EVSETGTWS_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetgtwu v2i32:$a, v2i32:$b)), (EVSETGTWU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetgtwu_rc v2i32:$a, v2i32:$b)), (EVSETGTWU_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetltbs v2i32:$a, v2i32:$b)), (EVSETLTBS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetltbs_rc v2i32:$a, v2i32:$b)), (EVSETLTBS_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetltbu v2i32:$a, v2i32:$b)), (EVSETLTBU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetltbu_rc v2i32:$a, v2i32:$b)), (EVSETLTBU_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetlths v2i32:$a, v2i32:$b)), (EVSETLTHS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetlths_rc v2i32:$a, v2i32:$b)), (EVSETLTHS_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetlthu v2i32:$a, v2i32:$b)), (EVSETLTHU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetlthu_rc v2i32:$a, v2i32:$b)), (EVSETLTHU_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetltws v2i32:$a, v2i32:$b)), (EVSETLTWS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetltws_rc v2i32:$a, v2i32:$b)), (EVSETLTWS_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetltwu v2i32:$a, v2i32:$b)), (EVSETLTWU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsetltwu_rc v2i32:$a, v2i32:$b)), (EVSETLTWU_rec $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsl v2i32:$a, v2i32:$b)), (EVSL $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evslb v2i32:$a, v2i32:$b)), (EVSLB $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evslbi v2i32:$a, SPEu5timm:$imm)), (EVSLBI $a, SPEu5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evslh v2i32:$a, v2i32:$b)), (EVSLH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evslhi v2i32:$a, SPEu5timm:$imm)), (EVSLHI $a, SPEu5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsli v2i32:$a, SPEu5timm:$imm)), (EVSLI $a, SPEu5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsloi v2i32:$a, SPEu3timm:$b)), (EVSLOI $a, SPEu3timm:$b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatb v2i32:$a, SPEu3timm:$b)), (EVSPLATB $a, SPEu3timm:$b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatfia SPEs5timm:$imm)), (EVSPLATFIA SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatfib SPEs5timm:$imm)), (EVSPLATFIB SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatfiba SPEs5timm:$imm)), (EVSPLATFIBA SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatfibo SPEs5timm:$imm)), (EVSPLATFIBO SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatfiboa SPEs5timm:$imm)), (EVSPLATFIBOA SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatfid SPEs5timm:$imm)), (EVSPLATFID SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatfida SPEs5timm:$imm)), (EVSPLATFIDA SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatfih SPEs5timm:$imm)), (EVSPLATFIH SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatfiha SPEs5timm:$imm)), (EVSPLATFIHA SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatfiho SPEs5timm:$imm)), (EVSPLATFIHO SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatfihoa SPEs5timm:$imm)), (EVSPLATFIHOA SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatfio SPEs5timm:$imm)), (EVSPLATFIO SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatfioa SPEs5timm:$imm)), (EVSPLATFIOA SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplath v2i32:$a, SPEu2timm:$b)), (EVSPLATH $a, SPEu2timm:$b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatia SPEs5timm:$imm)), (EVSPLATIA SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatib SPEs5timm:$imm)), (EVSPLATIB SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatiba SPEs5timm:$imm)), (EVSPLATIBA SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatibe SPEs5timm:$imm)), (EVSPLATIBE SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatibea SPEs5timm:$imm)), (EVSPLATIBEA SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatid SPEs5timm:$imm)), (EVSPLATID SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatida SPEs5timm:$imm)), (EVSPLATIDA SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatie SPEs5timm:$imm)), (EVSPLATIE SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatiea SPEs5timm:$imm)), (EVSPLATIEA SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatih SPEs5timm:$imm)), (EVSPLATIH SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatiha SPEs5timm:$imm)), (EVSPLATIHA SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatihe SPEs5timm:$imm)), (EVSPLATIHE SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsplatihea SPEs5timm:$imm)), (EVSPLATIHEA SPEs5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsrbis v2i32:$a, SPEu5timm:$imm)), (EVSRBIS $a, SPEu5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsrbiu v2i32:$a, SPEu5timm:$imm)), (EVSRBIU $a, SPEu5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsrbs v2i32:$a, v2i32:$b)), (EVSRBS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsrbu v2i32:$a, v2i32:$b)), (EVSRBU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsrhis v2i32:$a, SPEu5timm:$imm)), (EVSRHIS $a, SPEu5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsrhiu v2i32:$a, SPEu5timm:$imm)), (EVSRHIU $a, SPEu5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsrhs v2i32:$a, v2i32:$b)), (EVSRHS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsrhu v2i32:$a, v2i32:$b)), (EVSRHU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsris v2i32:$a, SPEu5timm:$imm)), (EVSRIS $a, SPEu5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsriu v2i32:$a, SPEu5timm:$imm)), (EVSRIU $a, SPEu5timm:$imm)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsrois v2i32:$a, SPEu3timm:$b)), (EVSROIS $a, SPEu3timm:$b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsroiu v2i32:$a, SPEu3timm:$b)), (EVSROIU $a, SPEu3timm:$b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsrs v2i32:$a, v2i32:$b)), (EVSRS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsru v2i32:$a, v2i32:$b)), (EVSRU $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in {
let AddedComplexity = 10 in
def : Pat<(int_ppc_spe_evstdb v2i32:$v, SPEAddr8:$dst), (EVSTDB $v, SPEAddr8:$dst)>;
def : Pat<(int_ppc_spe_evstdb v2i32:$v, ForceXForm:$dst), (EVSTDBX $v, ForceXForm:$dst)>;
}
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstdbmx v2i32:$v, v2i32:$a, i32:$b), (EVSTDBMX $v, $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstdbu v2i32:$v, iPTR:$p, SPEu5nztimm:$n), (EVSTDBU $v, (SPEdisp8 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstddmx v2i32:$v, v2i32:$a, i32:$b), (EVSTDDMX $v, $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstddu v2i32:$v, iPTR:$p, SPEu5nztimm:$n), (EVSTDDU $v, (SPEdisp8 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstdhmx v2i32:$v, v2i32:$a, i32:$b), (EVSTDHMX $v, $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstdhu v2i32:$v, iPTR:$p, SPEu5nztimm:$n), (EVSTDHU $v, (SPEdisp8 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstdwmx v2i32:$v, v2i32:$a, i32:$b), (EVSTDWMX $v, $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstdwu v2i32:$v, iPTR:$p, SPEu5nztimm:$n), (EVSTDWU $v, (SPEdisp8 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in {
let AddedComplexity = 10 in
def : Pat<(int_ppc_spe_evsthb v2i32:$v, SPEAddr2:$dst), (EVSTHB $v, SPEAddr2:$dst)>;
def : Pat<(int_ppc_spe_evsthb v2i32:$v, ForceXForm:$dst), (EVSTHBX $v, ForceXForm:$dst)>;
}
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evsthbmx v2i32:$v, v2i32:$a, i32:$b), (EVSTHBMX $v, $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evsthbu v2i32:$v, iPTR:$p, SPEu5nztimm:$n), (EVSTHBU $v, (SPEdisp2 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in {
let AddedComplexity = 10 in
def : Pat<(int_ppc_spe_evstwb v2i32:$v, SPEAddr4:$dst), (EVSTWB $v, SPEAddr4:$dst)>;
def : Pat<(int_ppc_spe_evstwb v2i32:$v, ForceXForm:$dst), (EVSTWBX $v, ForceXForm:$dst)>;
}
let Predicates = [HasSPE, HasSPE2] in {
let AddedComplexity = 10 in
def : Pat<(int_ppc_spe_evstwbe v2i32:$v, SPEAddr4:$dst), (EVSTWBE $v, SPEAddr4:$dst)>;
def : Pat<(int_ppc_spe_evstwbe v2i32:$v, ForceXForm:$dst), (EVSTWBEX $v, ForceXForm:$dst)>;
}
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstwbemx v2i32:$v, v2i32:$a, i32:$b), (EVSTWBEMX $v, $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstwbeu v2i32:$v, iPTR:$p, SPEu5nztimm:$n), (EVSTWBEU $v, (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstwbmx v2i32:$v, v2i32:$a, i32:$b), (EVSTWBMX $v, $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in {
let AddedComplexity = 10 in
def : Pat<(int_ppc_spe_evstwbo v2i32:$v, SPEAddr4:$dst), (EVSTWBO $v, SPEAddr4:$dst)>;
def : Pat<(int_ppc_spe_evstwbo v2i32:$v, ForceXForm:$dst), (EVSTWBOX $v, ForceXForm:$dst)>;
}
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstwbomx v2i32:$v, v2i32:$a, i32:$b), (EVSTWBOMX $v, $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstwbou v2i32:$v, iPTR:$p, SPEu5nztimm:$n), (EVSTWBOU $v, (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstwbu v2i32:$v, iPTR:$p, SPEu5nztimm:$n), (EVSTWBU $v, (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstwhemx v2i32:$v, v2i32:$a, i32:$b), (EVSTWHEMX $v, $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstwheu v2i32:$v, iPTR:$p, SPEu5nztimm:$n), (EVSTWHEU $v, (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstwhomx v2i32:$v, v2i32:$a, i32:$b), (EVSTWHOMX $v, $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstwhou v2i32:$v, iPTR:$p, SPEu5nztimm:$n), (EVSTWHOU $v, (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstwwemx v2i32:$v, v2i32:$a, i32:$b), (EVSTWWEMX $v, $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstwweu v2i32:$v, iPTR:$p, SPEu5nztimm:$n), (EVSTWWEU $v, (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstwwomx v2i32:$v, v2i32:$a, i32:$b), (EVSTWWOMX $v, $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(int_ppc_spe_evstwwou v2i32:$v, iPTR:$p, SPEu5nztimm:$n), (EVSTWWOU $v, (SPEdisp4 $n), $p)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubf2add2h v2i32:$a, v2i32:$b)), (EVSUBF2ADD2H $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubf2add2hss v2i32:$a, v2i32:$b)), (EVSUBF2ADD2HSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfaddh v2i32:$a, v2i32:$b)), (EVSUBFADDH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfaddhss v2i32:$a, v2i32:$b)), (EVSUBFADDHSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfaddhx v2i32:$a, v2i32:$b)), (EVSUBFADDHX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfaddhxss v2i32:$a, v2i32:$b)), (EVSUBFADDHXSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfaddw v2i32:$a, v2i32:$b)), (EVSUBFADDW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfaddwss v2i32:$a, v2i32:$b)), (EVSUBFADDWSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfaddwx v2i32:$a, v2i32:$b)), (EVSUBFADDWX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfb v2i32:$a, v2i32:$b)), (EVSUBFB $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfbss v2i32:$a, v2i32:$b)), (EVSUBFBSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfbus v2i32:$a, v2i32:$b)), (EVSUBFBUS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfd v2i32:$a, v2i32:$b)), (EVSUBFD $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfdss v2i32:$a, v2i32:$b)), (EVSUBFDSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfdus v2i32:$a, v2i32:$b)), (EVSUBFDUS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfh v2i32:$a, v2i32:$b)), (EVSUBFH $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfhhisw v2i32:$a, v2i32:$b)), (EVSUBFHHISW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfhhiuw v2i32:$a, v2i32:$b)), (EVSUBFHHIUW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfhlosw v2i32:$a, v2i32:$b)), (EVSUBFHLOSW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfhlouw v2i32:$a, v2i32:$b)), (EVSUBFHLOUW $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfhss v2i32:$a, v2i32:$b)), (EVSUBFHSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfhus v2i32:$a, v2i32:$b)), (EVSUBFHUS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfhx v2i32:$a, v2i32:$b)), (EVSUBFHX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfhxss v2i32:$a, v2i32:$b)), (EVSUBFHXSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfhxus v2i32:$a, v2i32:$b)), (EVSUBFHXUS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfsmiaa v2i32:$a)), (EVSUBFSMIAA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfssiaa v2i32:$a)), (EVSUBFSSIAA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfusiaa v2i32:$a)), (EVSUBFUSIAA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfwegsf v2i32:$a, v2i32:$b)), (EVSUBFWEGSF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfwegsi v2i32:$a, v2i32:$b)), (EVSUBFWEGSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfwogsf v2i32:$a, v2i32:$b)), (EVSUBFWOGSF $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfwogsi v2i32:$a, v2i32:$b)), (EVSUBFWOGSI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfwss v2i32:$a, v2i32:$b)), (EVSUBFWSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfwus v2i32:$a, v2i32:$b)), (EVSUBFWUS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfwx v2i32:$a, v2i32:$b)), (EVSUBFWX $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfwxss v2i32:$a, v2i32:$b)), (EVSUBFWXSS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubfwxus v2i32:$a, v2i32:$b)), (EVSUBFWXUS $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubifb v2i32:$a, SPEu5timm:$imm)), (EVSUBIFB SPEu5timm:$imm, $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsubifh v2i32:$a, SPEu5timm:$imm)), (EVSUBIFH SPEu5timm:$imm, $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum2his v2i32:$a)), (EVSUM2HIS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum2hisa v2i32:$a)), (EVSUM2HISA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum2hisaaw v2i32:$a)), (EVSUM2HISAAW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum2hs v2i32:$a)), (EVSUM2HS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum2hsa v2i32:$a)), (EVSUM2HSA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum2hsaaw v2i32:$a)), (EVSUM2HSAAW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum2hu v2i32:$a)), (EVSUM2HU $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum2hua v2i32:$a)), (EVSUM2HUA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum2huaaw v2i32:$a)), (EVSUM2HUAAW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum4bs v2i32:$a)), (EVSUM4BS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum4bsa v2i32:$a)), (EVSUM4BSA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum4bsaaw v2i32:$a)), (EVSUM4BSAAW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum4bu v2i32:$a)), (EVSUM4BU $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum4bua v2i32:$a)), (EVSUM4BUA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsum4buaaw v2i32:$a)), (EVSUM4BUAAW $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsumws v2i32:$a)), (EVSUMWS $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsumwsa v2i32:$a)), (EVSUMWSA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsumwsaa v2i32:$a)), (EVSUMWSAA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsumwu v2i32:$a)), (EVSUMWU $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsumwua v2i32:$a)), (EVSUMWUA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evsumwuaa v2i32:$a)), (EVSUMWUAA $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evswapbhilo v2i32:$a, v2i32:$b)), (EVSWAPBHILO $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evswapblohi v2i32:$a, v2i32:$b)), (EVSWAPBLOHI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evswaphe v2i32:$a, v2i32:$b)), (EVSWAPHE $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evswaphhi v2i32:$a, v2i32:$b)), (EVSWAPHHI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evswaphhilo v2i32:$a, v2i32:$b)), (EVSWAPHHILO $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evswaphlo v2i32:$a, v2i32:$b)), (EVSWAPHLO $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evswaphlohi v2i32:$a, v2i32:$b)), (EVSWAPHLOHI $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evswapho v2i32:$a, v2i32:$b)), (EVSWAPHO $a, $b)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evunpkhibsi v2i32:$a)), (EVUNPKHIBSI $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evunpkhibui v2i32:$a)), (EVUNPKHIBUI $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evunpkhihf v2i32:$a)), (EVUNPKHIHF $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evunpkhihsi v2i32:$a)), (EVUNPKHIHSI $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evunpkhihui v2i32:$a)), (EVUNPKHIHUI $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evunpkhiwgsf v2i32:$a)), (EVUNPKHIWGSF $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evunpklobsi v2i32:$a)), (EVUNPKLOBSI $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evunpklobui v2i32:$a)), (EVUNPKLOBUI $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evunpklohf v2i32:$a)), (EVUNPKLOHF $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evunpklohsi v2i32:$a)), (EVUNPKLOHSI $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evunpklohui v2i32:$a)), (EVUNPKLOHUI $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evunpklowgsf v2i32:$a)), (EVUNPKLOWGSF $a)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evxtrb v2i32:$a, SPEu3timm:$b, SPEu3timm:$c)), (EVXTRB $a, SPEu3timm:$b, SPEu3timm:$c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evxtrd v2i32:$a, v2i32:$b, SPEu3nztimm:$c)), (EVXTRD $a, $b, SPEu3nztimm:$c)>;
let Predicates = [HasSPE, HasSPE2] in def : Pat<(v2i32 (int_ppc_spe_evxtrh v2i32:$a, SPEu2timm:$b, SPEu2timm:$c)), (EVXTRH $a, SPEu2timm:$b, SPEu2timm:$c)>;
// END SPE intrinsics
