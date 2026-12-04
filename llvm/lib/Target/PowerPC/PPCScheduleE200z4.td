//===-- PPCScheduleE200z4.td - e200z4251n3 Scheduling Defs -*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// This file defines the itinerary class data for the e200z4251n3, the core
// of the MPC5744P.
//
// All information is derived from the "MPC5744P Reference Manual", Rev. 6,
// 06/2016: 14.4 (microarchitecture), 15.3 and Table 15-2 (dual issue), and
// 15.4 with Tables 15-3 to 15-6 (instruction timing).
//
//===----------------------------------------------------------------------===//
// The core issues up to two instructions per cycle, in order (15.3). Table
// 15-2: two integer execution units, of which only the second multiplies and
// divides (14.4.2); one load/store unit; one branch unit; one embedded
// floating-point unit. A divide blocks the units until it finishes.
def E200Z4_EU0 : FuncUnit; // Integer execution unit 0
def E200Z4_EU1 : FuncUnit; // Integer execution unit 1, with multiply and divide
def E200Z4_LSU : FuncUnit; // Load/store unit
def E200Z4_BU  : FuncUnit; // Branch unit
def E200Z4_FPU : FuncUnit; // EFPU2

// Operand cycles are [latency of each result, 1 for each source]: the manual
// gives one latency per instruction and the core forwards every result.
def PPCE200Z4Itineraries : ProcessorItineraries<
  [E200Z4_EU0, E200Z4_EU1, E200Z4_LSU, E200Z4_BU, E200Z4_FPU], [], [
  InstrItinData<IIC_IntSimple,     [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1, 1]>,
  InstrItinData<IIC_IntGeneral,    [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1, 1]>,
  InstrItinData<IIC_IntCompare,    [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1, 1]>,
  InstrItinData<IIC_IntRotate,     [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1, 1]>,
  InstrItinData<IIC_IntShift,      [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1, 1]>,
  InstrItinData<IIC_IntISEL,       [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1, 1, 1]>,
  InstrItinData<IIC_BrCR,          [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1, 1]>,
  InstrItinData<IIC_BrMCR,         [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1, 1]>,
  InstrItinData<IIC_BrMCRX,        [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1, 1]>,
  InstrItinData<IIC_IntMulHW,      [InstrStage<1, [E200Z4_EU1]>],
                                 [2, 1, 1]>, // multiply: latency 2, throughput 1
  InstrItinData<IIC_IntMulHWU,     [InstrStage<1, [E200Z4_EU1]>],
                                 [2, 1, 1]>, // multiply: latency 2, throughput 1
  InstrItinData<IIC_IntMulLI,      [InstrStage<1, [E200Z4_EU1]>],
                                 [2, 1, 1]>, // multiply: latency 2, throughput 1
  InstrItinData<IIC_IntDivW,       [InstrStage<14, [E200Z4_EU1]>],
                                 [14, 1, 1]>, // divide: 4-14, blocking
  InstrItinData<IIC_IntTrapW,      [InstrStage<4, [E200Z4_EU0, E200Z4_EU1]>],
                                 [4, 1, 1]>, // trap taken
  InstrItinData<IIC_BrB,           [InstrStage<1, [E200Z4_BU]>],
                                 [1, 1]>, // 3/2/1 by prediction; see MispredictPenalty
  InstrItinData<IIC_LdStLoad,      [InstrStage<1, [E200Z4_LSU]>],
                                 [2, 1, 1]>, // loads: latency 2, throughput 1
  InstrItinData<IIC_LdStLHA,       [InstrStage<1, [E200Z4_LSU]>],
                                 [2, 1, 1]>, // loads: latency 2, throughput 1
  InstrItinData<IIC_LdStLWARX,     [InstrStage<1, [E200Z4_LSU]>],
                                 [2, 1, 1]>, // loads: latency 2, throughput 1
  InstrItinData<IIC_LdStLoadUpd,   [InstrStage<1, [E200Z4_LSU]>],
                                 [2, 1, 1, 1]>,
  InstrItinData<IIC_LdStLoadUpdX,  [InstrStage<1, [E200Z4_LSU]>],
                                 [2, 1, 1, 1]>,
  InstrItinData<IIC_LdStLHAU,      [InstrStage<1, [E200Z4_LSU]>],
                                 [2, 1, 1, 1]>,
  InstrItinData<IIC_LdStLHAUX,     [InstrStage<1, [E200Z4_LSU]>],
                                 [2, 1, 1, 1]>,
  InstrItinData<IIC_LdStStore,     [InstrStage<1, [E200Z4_LSU]>],
                                 [2, 1, 1, 1]>, // stores: latency 2, throughput 1
  InstrItinData<IIC_LdStSTWCX,     [InstrStage<1, [E200Z4_LSU]>],
                                 [2, 1, 1, 1]>, // stores: latency 2, throughput 1
  InstrItinData<IIC_LdStSTU,       [InstrStage<1, [E200Z4_LSU]>],
                                 [1, 1, 1, 1]>,
  InstrItinData<IIC_LdStSTUX,      [InstrStage<1, [E200Z4_LSU]>],
                                 [1, 1, 1, 1]>,
  InstrItinData<IIC_LdStLMW,       [InstrStage<16, [E200Z4_LSU]>],
                                 [17, 1, 1]>, // 2 + n/2, at most 32 words
  InstrItinData<IIC_LdStDCBF,      [InstrStage<1, [E200Z4_LSU]>],
                                 [1, 1, 1]>,
  InstrItinData<IIC_LdStDCBI,      [InstrStage<1, [E200Z4_LSU]>],
                                 [1, 1, 1]>,
  InstrItinData<IIC_LdStICBI,      [InstrStage<1, [E200Z4_LSU]>],
                                 [1, 1, 1]>,
  InstrItinData<IIC_LdStSync,      [InstrStage<1, [E200Z4_LSU]>],
                                 [1]>, // msync, mbar: plus synchronization
  InstrItinData<IIC_SprMFCR,       [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1]>,
  InstrItinData<IIC_SprMFCRF,      [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1]>,
  InstrItinData<IIC_SprMFMSR,      [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1]>,
  InstrItinData<IIC_SprMFSPR,      [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1]>,
  InstrItinData<IIC_SprMFTB,       [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1]>,
  InstrItinData<IIC_SprMTSPR,      [InstrStage<1, [E200Z4_EU0, E200Z4_EU1]>],
                                 [1, 1]>,
  InstrItinData<IIC_SprMFPMR,      [InstrStage<4, [E200Z4_EU0, E200Z4_EU1]>],
                                 [4, 1]>, // optional unit registers: 4, serialized
  InstrItinData<IIC_SprMTPMR,      [InstrStage<4, [E200Z4_EU0, E200Z4_EU1]>],
                                 [4, 1]>, // optional unit registers: 4, serialized
  InstrItinData<IIC_SprMTMSR,      [InstrStage<3, [E200Z4_EU0, E200Z4_EU1]>],
                                 [3, 1]>, // mtmsr, wrtee, wrteei: 3, serialized
  InstrItinData<IIC_SprISYNC,      [InstrStage<6, [E200Z4_EU0, E200Z4_EU1]>],
                                 [6]>, // refetch
  InstrItinData<IIC_SprRFI,        [InstrStage<3, [E200Z4_BU]>],
                                 [3]>,
  InstrItinData<IIC_SprSC,         [InstrStage<4, [E200Z4_BU]>],
                                 [4]>,
  InstrItinData<IIC_FPGeneral,     [InstrStage<1, [E200Z4_FPU]>],
                                 [2, 1, 1]>, // efs*: latency 2, throughput 1
  InstrItinData<IIC_FPSGeneral,    [InstrStage<1, [E200Z4_FPU]>],
                                 [2, 1, 1]>, // efs*: latency 2, throughput 1
  InstrItinData<IIC_FPDGeneral,    [InstrStage<1, [E200Z4_FPU]>],
                                 [2, 1, 1]>, // efs*: latency 2, throughput 1
  InstrItinData<IIC_FPAddSub,      [InstrStage<1, [E200Z4_FPU]>],
                                 [2, 1, 1]>, // efs*: latency 2, throughput 1
  InstrItinData<IIC_FPCompare,     [InstrStage<1, [E200Z4_FPU]>],
                                 [2, 1, 1]>, // efs*: latency 2, throughput 1
  InstrItinData<IIC_FPFused,       [InstrStage<1, [E200Z4_FPU]>],
                                 [2, 1, 1, 1]>, // efsmadd family; rD is also a source
  InstrItinData<IIC_FPDivS,        [InstrStage<13, [E200Z4_FPU]>],
                                 [13, 1, 1]>, // efsdiv: blocking
  InstrItinData<IIC_FPDivD,        [InstrStage<13, [E200Z4_FPU]>],
                                 [13, 1, 1]>, // efsdiv: blocking
  InstrItinData<IIC_FPSqrtS,       [InstrStage<11, [E200Z4_FPU]>],
                                 [11, 1]> // efssqrt: blocking
]>;

// ===---------------------------------------------------------------------===//
// e200z4251n3 machine model for scheduling and other instruction cost
// heuristics.

def PPCE200Z4Model : SchedMachineModel {
  let IssueWidth = 2;        // Dual issue (15.3).
  let LoadLatency = 2;       // Table 15-3. Overridden by OperandCycles when
                             // the itineraries are queried.
  let MispredictPenalty = 3; // Table 15-3: worst-case mispredicted branch.

  let CompleteModel = 0;

  let Itineraries = PPCE200Z4Itineraries;
}
