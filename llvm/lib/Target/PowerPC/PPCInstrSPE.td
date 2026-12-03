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
def EVFSCFH        : EVXForm_1<657, (outs sperc:$RT), (ins sperc:$RB),
                               "evfscfh $RT, $RB", IIC_VecComplex, []>;
def EVFSCTH        : EVXForm_1<661, (outs sperc:$RT), (ins sperc:$RB),
                               "evfscth $RT, $RB", IIC_VecComplex, []>;
}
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

// Addresses for the SPE D-form loads and stores: a base register plus a
// displacement that fits the 5-bit UIMM scaled by 2, 4 or 8.
def SPEAddr2 : ComplexPattern<iPTR, 2, "SelectSPEAddr2", [], []>;
def SPEAddr4 : ComplexPattern<iPTR, 2, "SelectSPEAddr4", [], []>;
def SPEAddr8 : ComplexPattern<iPTR, 2, "SelectSPEAddr8", [], []>;

// SPE intrinsics (SPE2PIM 3.7.1, 3.7.2). Loads and stores use the D form when
// the displacement fits and the indexed form otherwise; predicates read one
// bit of the CR field the compare sets.
// BEGIN SPE intrinsics (generated by plans/tools/gen_spe_intrinsics.py)
def SPEu5timm : TImmLeaf<i32, [{ return isUInt<5>(Imm); }]>;
def SPEs5timm : TImmLeaf<i32, [{ return isInt<5>(Imm); }]>;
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
def : Pat<(i32 (int_ppc_spe_evcmpeq SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPEQ $a, $b), sub_un))>;
def : Pat<(i32 (int_ppc_spe_evcmpeq SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPEQ $a, $b), sub_eq))>;
def : Pat<(i32 (int_ppc_spe_evcmpeq SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPEQ $a, $b), sub_lt))>;
def : Pat<(i32 (int_ppc_spe_evcmpeq SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPEQ $a, $b), sub_gt))>;
def : Pat<(i32 (int_ppc_spe_evcmpgts SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTS $a, $b), sub_un))>;
def : Pat<(i32 (int_ppc_spe_evcmpgts SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTS $a, $b), sub_eq))>;
def : Pat<(i32 (int_ppc_spe_evcmpgts SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTS $a, $b), sub_lt))>;
def : Pat<(i32 (int_ppc_spe_evcmpgts SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTS $a, $b), sub_gt))>;
def : Pat<(i32 (int_ppc_spe_evcmpgtu SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTU $a, $b), sub_un))>;
def : Pat<(i32 (int_ppc_spe_evcmpgtu SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTU $a, $b), sub_eq))>;
def : Pat<(i32 (int_ppc_spe_evcmpgtu SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTU $a, $b), sub_lt))>;
def : Pat<(i32 (int_ppc_spe_evcmpgtu SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPGTU $a, $b), sub_gt))>;
def : Pat<(i32 (int_ppc_spe_evcmplts SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTS $a, $b), sub_un))>;
def : Pat<(i32 (int_ppc_spe_evcmplts SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTS $a, $b), sub_eq))>;
def : Pat<(i32 (int_ppc_spe_evcmplts SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTS $a, $b), sub_lt))>;
def : Pat<(i32 (int_ppc_spe_evcmplts SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTS $a, $b), sub_gt))>;
def : Pat<(i32 (int_ppc_spe_evcmpltu SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTU $a, $b), sub_un))>;
def : Pat<(i32 (int_ppc_spe_evcmpltu SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTU $a, $b), sub_eq))>;
def : Pat<(i32 (int_ppc_spe_evcmpltu SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTU $a, $b), sub_lt))>;
def : Pat<(i32 (int_ppc_spe_evcmpltu SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVCMPLTU $a, $b), sub_gt))>;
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
def : Pat<(i32 (int_ppc_spe_evfscmpeq SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPEQ $a, $b), sub_un))>;
def : Pat<(i32 (int_ppc_spe_evfscmpeq SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPEQ $a, $b), sub_eq))>;
def : Pat<(i32 (int_ppc_spe_evfscmpeq SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPEQ $a, $b), sub_lt))>;
def : Pat<(i32 (int_ppc_spe_evfscmpeq SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPEQ $a, $b), sub_gt))>;
def : Pat<(i32 (int_ppc_spe_evfscmpgt SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPGT $a, $b), sub_un))>;
def : Pat<(i32 (int_ppc_spe_evfscmpgt SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPGT $a, $b), sub_eq))>;
def : Pat<(i32 (int_ppc_spe_evfscmpgt SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPGT $a, $b), sub_lt))>;
def : Pat<(i32 (int_ppc_spe_evfscmpgt SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPGT $a, $b), sub_gt))>;
def : Pat<(i32 (int_ppc_spe_evfscmplt SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPLT $a, $b), sub_un))>;
def : Pat<(i32 (int_ppc_spe_evfscmplt SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPLT $a, $b), sub_eq))>;
def : Pat<(i32 (int_ppc_spe_evfscmplt SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPLT $a, $b), sub_lt))>;
def : Pat<(i32 (int_ppc_spe_evfscmplt SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSCMPLT $a, $b), sub_gt))>;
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
def : Pat<(i32 (int_ppc_spe_evfststeq SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTEQ $a, $b), sub_un))>;
def : Pat<(i32 (int_ppc_spe_evfststeq SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTEQ $a, $b), sub_eq))>;
def : Pat<(i32 (int_ppc_spe_evfststeq SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTEQ $a, $b), sub_lt))>;
def : Pat<(i32 (int_ppc_spe_evfststeq SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTEQ $a, $b), sub_gt))>;
def : Pat<(i32 (int_ppc_spe_evfststgt SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTGT $a, $b), sub_un))>;
def : Pat<(i32 (int_ppc_spe_evfststgt SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTGT $a, $b), sub_eq))>;
def : Pat<(i32 (int_ppc_spe_evfststgt SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTGT $a, $b), sub_lt))>;
def : Pat<(i32 (int_ppc_spe_evfststgt SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTGT $a, $b), sub_gt))>;
def : Pat<(i32 (int_ppc_spe_evfststlt SPEpred_all, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTLT $a, $b), sub_un))>;
def : Pat<(i32 (int_ppc_spe_evfststlt SPEpred_any, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTLT $a, $b), sub_eq))>;
def : Pat<(i32 (int_ppc_spe_evfststlt SPEpred_upper, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTLT $a, $b), sub_lt))>;
def : Pat<(i32 (int_ppc_spe_evfststlt SPEpred_lower, v2i32:$a, v2i32:$b)),
          (ISEL (LI 1), (LI 0), (EXTRACT_SUBREG (EVFSTSTLT $a, $b), sub_gt))>;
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
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfsaddsub v2i32:$a, v2i32:$b)), (EVFSADDSUB $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfsaddsubx v2i32:$a, v2i32:$b)), (EVFSADDSUBX $a, $b)>;
let Predicates = [HasSPE, HasEFPU2] in def : Pat<(v2i32 (int_ppc_spe_evfsaddx v2i32:$a, v2i32:$b)), (EVFSADDX $a, $b)>;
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
// END SPE intrinsics
