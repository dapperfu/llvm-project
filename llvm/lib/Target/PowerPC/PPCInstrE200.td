//===-- PPCInstrE200.td - e200 core-specific instructions --*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Instructions of particular e200 core variants that are not part of Book E,
// VLE or an APU with a file of its own.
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
