//===-- PPCProcessors.td - PowerPC Processor Definitions ---*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

//===----------------------------------------------------------------------===//
// PowerPC processors supported.
//

def : Processor<"generic", G3Itineraries, [Directive32, FeatureHardFloat,
                                           FeatureMFTB]>;
def : ProcessorModel<"440", PPC440Model, [Directive440, FeatureISEL,
                                          FeatureFRES, FeatureFRSQRTE,
                                          FeatureICBT, FeatureBookE,
                                          FeatureMSYNC, FeatureMFTB]>;
def : ProcessorModel<"450", PPC440Model, [Directive440, FeatureISEL,
                                          FeatureFRES, FeatureFRSQRTE,
                                          FeatureICBT, FeatureBookE,
                                          FeatureMSYNC, FeatureMFTB]>;
def : Processor<"601", G3Itineraries, [Directive601, FeatureFPU]>;
def : Processor<"602", G3Itineraries, [Directive602, FeatureFPU,
                                       FeatureMFTB]>;
def : Processor<"603", G3Itineraries, [Directive603,
                                       FeatureFRES, FeatureFRSQRTE,
                                       FeatureMFTB]>;
def : Processor<"603e", G3Itineraries, [Directive603,
                                        FeatureFRES, FeatureFRSQRTE,
                                        FeatureMFTB]>;
def : Processor<"603ev", G3Itineraries, [Directive603,
                                         FeatureFRES, FeatureFRSQRTE,
                                         FeatureMFTB]>;
def : Processor<"604", G3Itineraries, [Directive604,
                                       FeatureFRES, FeatureFRSQRTE,
                                       FeatureMFTB]>;
def : Processor<"604e", G3Itineraries, [Directive604,
                                        FeatureFRES, FeatureFRSQRTE,
                                        FeatureMFTB]>;
def : Processor<"620", G3Itineraries, [Directive620,
                                       FeatureFRES, FeatureFRSQRTE,
                                       FeatureMFTB]>;
def : Processor<"750", G4Itineraries, [Directive750,
                                       FeatureFRES, FeatureFRSQRTE,
                                       FeatureMFTB]>;
def : Processor<"g3", G3Itineraries, [Directive750,
                                      FeatureFRES, FeatureFRSQRTE,
                                      FeatureMFTB]>;
def : Processor<"7400", G4Itineraries, [Directive7400, FeatureAltivec,
                                        FeatureFRES, FeatureFRSQRTE,
                                        FeatureMFTB]>;
def : Processor<"g4", G4Itineraries, [Directive7400, FeatureAltivec,
                                      FeatureFRES, FeatureFRSQRTE,
                                      FeatureMFTB]>;
def : Processor<"7450", G4PlusItineraries, [Directive7400, FeatureAltivec,
                                            FeatureFRES, FeatureFRSQRTE,
                                            FeatureMFTB]>;
def : Processor<"g4+", G4PlusItineraries, [Directive7400, FeatureAltivec,
                                           FeatureFRES, FeatureFRSQRTE,
                                           FeatureMFTB]>;

def : ProcessorModel<"970", G5Model,
                  [Directive970, FeatureAltivec,
                   FeatureMFOCRF, FeatureFSqrt,
                   FeatureFRES, FeatureFRSQRTE, FeatureSTFIWX,
                   Feature64BitSupport /*, Feature64BitRegs */,
                   FeatureMFTB]>;
def : ProcessorModel<"g5", G5Model,
                  [Directive970, FeatureAltivec,
                   FeatureMFOCRF, FeatureFSqrt, FeatureSTFIWX,
                   FeatureFRES, FeatureFRSQRTE,
                   Feature64BitSupport /*, Feature64BitRegs */,
                   FeatureMFTB, DeprecatedDST]>;
// e200 cores. Each feature list follows the "Instruction Model" chapter of the
// core's reference manual (RM). All of them are 32-bit Book E cores without the
// classic floating-point, string or 64-bit instructions ("Unsupported
// Instructions" in each RM). They implement isel, use msync/mbar rather than
// sync/lwsync ("Memory Synchronization and Reservation Instructions"), and read
// the time base through mfspr (TBL is SPR 268).
// The embedded floating-point units are single precision only; there are no
// efd* instructions (FeatureSPFP). The e200z3 and e200z6 have the SPE APU with
// the single-precision floating-point APU; the e200z4 and e200z7 have SPE 1.1
// with EFPU2. The e200z760n3 SPE is version 2.1 (e200z7 RM ch. 6), a superset
// of SPE 1.1 (FeatureSPE2). The e200z759n3 has SPE 1.1 only (AN4175 sec. 4),
// so code for it is built with -mattr=-spe2.
// FeatureVLE is not implied: the cores also execute Book E pages.

// e200z1 Power Architecture Core RM, Rev. 0: Table 3-1, 3.6, 3.9.1. No
// floating-point unit, so code is soft-float.
def : ProcessorModel<"e200z1", NoSchedModel,
                  [DirectiveE200, FeatureBookE, FeatureISEL, FeatureMSYNC,
                   FeatureMFTB]>;
// ST UM0434 e200z3 PowerPC core RM: 3.1.1, 3.3. SPE APU (5.10.3) and
// single-precision scalar and vector embedded floating point (5.10.4), with
// the multiply-add instructions (Table 3; EB689).
def : ProcessorModel<"e200z3", NoSchedModel,
                  [DirectiveE200, FeatureBookE, FeatureISEL, FeatureMSYNC,
                   FeatureMFTB, FeatureSPFP, FeatureEFPMulAdd]>;
// e200z4 Power Architecture Core RM: Table 3-1, 3.6, 3.9, 3.10. Embedded
// Floating-Point Unit version 2 (ch. 6), SPE 1.1 (ch. 7), the enhanced
// reservations lbarx/lharx/stbcx./sthcx. (3.14), Debug Notify Halt (3.11.1)
// and Volatile Context Save/Restore (3.15).
def : ProcessorModel<"e200z4", NoSchedModel,
                  [DirectiveE200, FeatureBookE, FeatureISEL, FeatureMSYNC,
                   FeatureMFTB, FeatureEFPU2, FeaturePartwordAtomic,
                   FeatureDNH, FeatureVolatileContext]>;
// The e200z4251n3 of the MPC5744P (MPC5744P RM, Rev. 6, ch. 14 and 15; AN4802,
// Rev. 0, Tables 2, 3 and 5), the core NXP GCC builds for with -mcpu=e200z4
// -mvle. It is VLE only: "the base PowerISA 2.06 fixed-length 32-bit
// instruction set is not directly supported" (14.2), so FeatureVLE is implied.
// It has 32-bit GPRs, scalar EFPU2 without SPE (Table 15-6), the enhanced
// reservations, e_dnh, se_dnh and e_sc (Table 15-5), a core MPU in place of
// the MMU (15.9), and decorated storage with the cache-bypass forms for the
// Decorated Storage Memory Controller (ch. 34, Table 34-1; DMEMCTL0[DBYPDEC]).
// Table 15-5 omits e_lmv* and e_stmv*, but NXP's MPC5744P interrupt handlers
// use them and the e200z4 RM 3.15 defines them for the e200z4 family. Not
// modelled: the Lightweight Signal Processing (LSP) APU, e_dni/se_dni and
// dsncb, which no reference in this tree encodes, and the time base, which
// the core lacks (Figure 15-1 has no TBL or TBU).
// PPCE200Z4Model (PPCScheduleE200z4.td) has this core's timing. It is not
// attached yet: on the DEVKIT-MPC5744P sources it makes -Os code 1.1% larger
// (one function's register use), and no VLE execution environment exists to
// measure what it gains. Attaching it also needs a PPCE200Z4Model stub in
// PPCTargetParserDef.td.
def : ProcessorModel<"e200z4251n3", NoSchedModel,
                  [DirectiveE200, FeatureBookE, FeatureVLE, FeatureISEL,
                   FeatureMSYNC, FeatureMFTB, FeatureEFPU2,
                   FeatureOnlyScalarEFP, FeaturePartwordAtomic, FeatureDNH,
                   FeatureVolatileContext, FeatureVLESC, FeatureMPU,
                   FeatureDecoratedCacheBypass]>;
// e200z6 PowerPC Core RM, Rev. 0: Table 3-1, 3.3, 3.6.1, 3.6.3, 3.6.4. SPE
// APU and single-precision scalar and vector embedded floating point. This
// manual does not describe VLE. The multiply-add instructions are only on the
// e200z6 parts with VLE (EB689 Table 1), so FeatureEFPMulAdd is not set.
def : ProcessorModel<"e200z6", NoSchedModel,
                  [DirectiveE200, FeatureBookE, FeatureISEL, FeatureMSYNC,
                   FeatureMFTB, FeatureSPFP]>;
// e200z7 Power Architecture Core RM (e200z760): 3.1, 3.5, 3.8, 3.9, 3.13.
// Embedded floating-point unit (ch. 5), SPE 2.1 (ch. 6), the enhanced
// reservations, Debug Notify Halt (3.10.1) and Volatile Context Save/Restore
// (3.14).
def : ProcessorModel<"e200z7", NoSchedModel,
                  [DirectiveE200, FeatureBookE, FeatureISEL, FeatureMSYNC,
                   FeatureMFTB, FeatureEFPU2, FeatureSPE2,
                   FeaturePartwordAtomic, FeatureDNH,
                   FeatureVolatileContext]>;
def : ProcessorModel<"e500", PPCE500Model,
                  [DirectiveE500,
                   FeatureICBT, FeatureBookE,
                   FeatureISEL, FeatureMFTB, FeatureMSYNC, FeatureSPE]>;
def : ProcessorModel<"e500mc", PPCE500mcModel,
                  [DirectiveE500mc,
                   FeatureSTFIWX, FeatureICBT, FeatureBookE,
                   FeatureISEL, FeatureMFTB]>;
def : ProcessorModel<"e5500", PPCE5500Model,
                  [DirectiveE5500, FeatureMFOCRF, Feature64BitSupport,
                   FeatureSTFIWX, FeatureICBT, FeatureBookE,
                   FeatureISEL, FeatureMFTB]>;
def : ProcessorModel<"a2", PPCA2Model,
                  [DirectiveA2, FeatureICBT, FeatureBookE, FeatureMFOCRF,
                   FeatureFCPSGN, FeatureFSqrt, FeatureFRE, FeatureFRES,
                   FeatureFRSQRTE, FeatureFRSQRTES, FeatureRecipPrec,
                   FeatureSTFIWX, FeatureLFIWAX,
                   FeatureFPRND, FeatureFPCVT, FeatureISEL,
                   FeatureSlowPOPCNTD, FeatureCMPB, FeatureLDBRX,
                   Feature64BitSupport /*, Feature64BitRegs */, FeatureMFTB,
                   FeatureISA2_06]>;
def : ProcessorModel<"pwr3", G5Model,
                  [DirectivePwr3, FeatureAltivec,
                   FeatureFRES, FeatureFRSQRTE, FeatureMFOCRF,
                   FeatureSTFIWX, Feature64BitSupport]>;
def : ProcessorModel<"pwr4", G5Model,
                  [DirectivePwr4, FeatureAltivec, FeatureMFOCRF,
                   FeatureFSqrt, FeatureFRES, FeatureFRSQRTE,
                   FeatureSTFIWX, Feature64BitSupport, FeatureMFTB]>;
def : ProcessorModel<"pwr5", G5Model,
                  [DirectivePwr5, FeatureAltivec, FeatureMFOCRF,
                   FeatureFSqrt, FeatureFRE, FeatureFRES,
                   FeatureFRSQRTE, FeatureFRSQRTES,
                   FeatureSTFIWX, Feature64BitSupport,
                   FeatureMFTB, DeprecatedDST]>;
def : ProcessorModel<"pwr5x", G5Model,
                  [DirectivePwr5x, FeatureAltivec, FeatureMFOCRF,
                   FeatureFSqrt, FeatureFRE, FeatureFRES,
                   FeatureFRSQRTE, FeatureFRSQRTES,
                   FeatureSTFIWX, FeatureFPRND, Feature64BitSupport,
                   FeatureMFTB, DeprecatedDST]>;
def : ProcessorModel<"pwr6", G5Model,
                  [DirectivePwr6, FeatureAltivec,
                   FeatureMFOCRF, FeatureFCPSGN, FeatureFSqrt, FeatureFRE,
                   FeatureFRES, FeatureFRSQRTE, FeatureFRSQRTES,
                   FeatureRecipPrec, FeatureSTFIWX, FeatureLFIWAX, FeatureCMPB,
                   FeatureFPRND, Feature64BitSupport /*, Feature64BitRegs */,
                   FeatureMFTB, DeprecatedDST]>;
def : ProcessorModel<"pwr6x", G5Model,
                  [DirectivePwr5x, FeatureAltivec, FeatureMFOCRF,
                   FeatureFCPSGN, FeatureFSqrt, FeatureFRE, FeatureFRES,
                   FeatureFRSQRTE, FeatureFRSQRTES, FeatureRecipPrec,
                   FeatureSTFIWX, FeatureLFIWAX, FeatureCMPB,
                   FeatureFPRND, Feature64BitSupport,
                   FeatureMFTB, DeprecatedDST]>;
def : ProcessorModel<"pwr7", P7Model, ProcessorFeatures.P7Features>;
def : ProcessorModel<"pwr8", P8Model, ProcessorFeatures.P8Features>;
def : ProcessorModel<"pwr9", P9Model, ProcessorFeatures.P9Features>;
def : ProcessorModel<"pwr10", P10Model, ProcessorFeatures.P10Features>;
def : ProcessorModel<"pwr11", P10Model, ProcessorFeatures.P11Features>;
// No scheduler model for future CPU.
def : ProcessorModel<"future", NoSchedModel,
                  ProcessorFeatures.FutureFeatures>;
def : Processor<"ppc", G3Itineraries, [Directive32, FeatureHardFloat,
                                       FeatureMFTB]>;
def : Processor<"ppc32", G3Itineraries, [Directive32, FeatureHardFloat,
                                         FeatureMFTB]>;
def : ProcessorModel<"ppc64", G5Model,
                  [Directive64, FeatureAltivec,
                   FeatureMFOCRF, FeatureFSqrt, FeatureFRES,
                   FeatureFRSQRTE, FeatureSTFIWX,
                   Feature64BitSupport /*, Feature64BitRegs */,
                   FeatureMFTB]>;
def : ProcessorModel<"ppc64le", P8Model, ProcessorFeatures.P8Features>;
