//===-- PPCInstrE200.td - e200 core-specific instructions --*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Instructions of particular e200 core variants that are not part of Book E,
// VLE or an APU with a file of its own: the core MPU and decorated storage.
//
//===----------------------------------------------------------------------===//

// The core memory protection unit (MPU) of the MPC57xx e200z4 cores
// (MPC5744P RM, Rev. 6, 15.9.2 to 15.9.5). The three instructions are
// privileged and have no operands: MAS0[INST, SHD, ESEL] selects the entry.
// They are tlbre, tlbwe and tlbsync (extended opcodes 946, 978 and 566) with
// bit 6 set, the high bit of the rD field (here RST = 16), and keep that
// encoding in VLE code (VLEPEM Table B-3 has the three Book E rows).
let Predicates = [IsBookE, HasMPU], hasSideEffects = 1, RST = 16 in {
// mpure: MAS0-MAS3 = MPU(MAS0[INST, SHD, ESEL]) (15.9.3).
def MPURE   : XForm_0<31, 946, (outs), (ins), "mpure", IIC_LdStLoad, []>;
// mpuwe: MPU(MAS0[INST, SHD, ESEL]) = MAS0-MAS3 (15.9.4).
def MPUWE   : XForm_0<31, 978, (outs), (ins), "mpuwe", IIC_LdStLoad, []>;
// mpusync: a privileged no-op on the e200z4251n3 (15.9.5).
def MPUSYNC : XForm_0<31, 566, (outs), (ins), "mpusync", IIC_SprTLBSYNC, []>;
}

// Thread management registers (Power ISA 2.07B Book III-E 3.7.2, mttmr; the
// primary opcode 31 map of Appendix D gives mftmr extended opcode 366). The
// 10-bit TMR field is split like an SPR number. The e200z4251n3 has one,
// TMCFG0, TMR 16 (MPC5744P RM, Rev. 6, Figure 15-2).
let Predicates = [IsBookE] in {
def MFTMR : XFXForm_1<31, 366, (outs gprc:$RST), (ins i32imm:$SPR),
                      "mftmr $RST, $SPR", IIC_SprMFSPR>;
def MTTMR : XFXForm_1<31, 494, (outs), (ins i32imm:$SPR, gprc:$RST),
                      "mttmr $SPR, $RST", IIC_SprMTSPR>;
}

// Decorated storage (Power ISA 2.07B Book II ch. 8; EREF 2.0 4.6.1.2.9). The
// address is (rB) and the decoration (rA); a decorated load fills rT and a
// decorated store sends rS. dsn sends only the decoration. They keep their
// encoding in VLE code (Power ISA 2.07B Book VLE ch. 7). EREF 2.0 gives dsn
// extended opcode 473; Power ISA 2.07B (and NXP GNU as) give 483, used here.
// The cache-bypass forms (MPC5744P RM, Rev. 6, Table 34-1) clear bit 30 of
// the extended opcode and treat the access as cache inhibited (34.1).
let hasSideEffects = 1 in {
let mayLoad = 1 in {
let Predicates = [IsBookE, HasDecoratedStorage] in {
def LBDX : XForm_1<31, 515, (outs gprc:$RST), (ins gprc:$RA, gprc:$RB),
                   "lbdx $RST, $RA, $RB", IIC_LdStLoad, []>;
def LHDX : XForm_1<31, 547, (outs gprc:$RST), (ins gprc:$RA, gprc:$RB),
                   "lhdx $RST, $RA, $RB", IIC_LdStLoad, []>;
def LWDX : XForm_1<31, 579, (outs gprc:$RST), (ins gprc:$RA, gprc:$RB),
                   "lwdx $RST, $RA, $RB", IIC_LdStLoad, []>;
}
let Predicates = [IsBookE, HasDecoratedCacheBypass] in {
def LBDCBX : XForm_1<31, 514, (outs gprc:$RST), (ins gprc:$RA, gprc:$RB),
                     "lbdcbx $RST, $RA, $RB", IIC_LdStLoad, []>;
def LHDCBX : XForm_1<31, 546, (outs gprc:$RST), (ins gprc:$RA, gprc:$RB),
                     "lhdcbx $RST, $RA, $RB", IIC_LdStLoad, []>;
def LWDCBX : XForm_1<31, 578, (outs gprc:$RST), (ins gprc:$RA, gprc:$RB),
                     "lwdcbx $RST, $RA, $RB", IIC_LdStLoad, []>;
}
} // mayLoad = 1

let mayStore = 1 in {
let Predicates = [IsBookE, HasDecoratedStorage] in {
def STBDX : XForm_8<31, 643, (outs), (ins gprc:$RST, gprc:$RA, gprc:$RB),
                    "stbdx $RST, $RA, $RB", IIC_LdStStore, []>;
def STHDX : XForm_8<31, 675, (outs), (ins gprc:$RST, gprc:$RA, gprc:$RB),
                    "sthdx $RST, $RA, $RB", IIC_LdStStore, []>;
def STWDX : XForm_8<31, 707, (outs), (ins gprc:$RST, gprc:$RA, gprc:$RB),
                    "stwdx $RST, $RA, $RB", IIC_LdStStore, []>;
// dsn is treated like a store for translation, ordering and debug (EREF 2.0,
// dsn).
def DSN : XForm_1a<31, 483, (outs), (ins gprc:$RA, gprc:$RB),
                   "dsn $RA, $RB", IIC_LdStStore, []>;
}
let Predicates = [IsBookE, HasDecoratedCacheBypass] in {
def STBDCBX : XForm_8<31, 642, (outs), (ins gprc:$RST, gprc:$RA, gprc:$RB),
                      "stbdcbx $RST, $RA, $RB", IIC_LdStStore, []>;
def STHDCBX : XForm_8<31, 674, (outs), (ins gprc:$RST, gprc:$RA, gprc:$RB),
                      "sthdcbx $RST, $RA, $RB", IIC_LdStStore, []>;
def STWDCBX : XForm_8<31, 706, (outs), (ins gprc:$RST, gprc:$RA, gprc:$RB),
                      "stwdcbx $RST, $RA, $RB", IIC_LdStStore, []>;
}
} // mayStore = 1
} // hasSideEffects = 1
