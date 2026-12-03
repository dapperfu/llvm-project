//===-- PPCFeatures.td - PowerPC Feature Definitions -------*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

//===----------------------------------------------------------------------===//
// PowerPC Subtarget features.
//

//===----------------------------------------------------------------------===//
// CPU Directives                                                             //
//===----------------------------------------------------------------------===//

// These are only used for profitability decisions, so ignore during inlining.
class Directive<string enum_name>
  : SubtargetFeature<"", "CPUDirective", enum_name, "", [], InlineIgnore>;

def Directive440 : Directive<"PPC::DIR_440">;
def Directive601 : Directive<"PPC::DIR_601">;
def Directive602 : Directive<"PPC::DIR_602">;
def Directive603 : Directive<"PPC::DIR_603">;
def Directive604 : Directive<"PPC::DIR_603">;
def Directive620 : Directive<"PPC::DIR_603">;
def Directive7400: Directive<"PPC::DIR_7400">;
def Directive750 : Directive<"PPC::DIR_750">;
def Directive970 : Directive<"PPC::DIR_970">;
def Directive32  : Directive<"PPC::DIR_32">;
def Directive64  : Directive<"PPC::DIR_64">;
def DirectiveA2  : Directive<"PPC::DIR_A2">;
def DirectiveE200   : Directive<"PPC::DIR_E200">;
def DirectiveE500   : Directive<"PPC::DIR_E500">;
def DirectiveE500mc : Directive<"PPC::DIR_E500mc">;
def DirectiveE5500  : Directive<"PPC::DIR_E5500">;
def DirectivePwr3: Directive<"PPC::DIR_PWR3">;
def DirectivePwr4: Directive<"PPC::DIR_PWR4">;
def DirectivePwr5: Directive<"PPC::DIR_PWR5">;
def DirectivePwr5x : Directive<"PPC::DIR_PWR5X">;
def DirectivePwr6: Directive<"PPC::DIR_PWR6">;
def DirectivePwr6x : Directive<"PPC::DIR_PWR6X">;
def DirectivePwr7: Directive<"PPC::DIR_PWR7">;
def DirectivePwr8: Directive<"PPC::DIR_PWR8">;
def DirectivePwr9: Directive<"PPC::DIR_PWR9">;
def DirectivePwr10: Directive<"PPC::DIR_PWR10">;
def DirectivePwr11: Directive<"PPC::DIR_PWR11">;
def DirectivePwrFuture : Directive<"PPC::DIR_PWR_FUTURE">;

// Specifies that the selected CPU supports 64-bit instructions, regardless of
// whether we are in 32-bit or 64-bit mode.
def Feature64BitSupport : SubtargetFeature<"64bit-support", "Has64BitSupport", "true",
                                        "Supports 64-bit instructions">;
// 64-bit is enabled.
def Feature64Bit     : SubtargetFeature<"64bit", "IsPPC64", "true",
                                        "Enable 64-bit mode",
                                        [Feature64BitSupport],
                                        InlineMustMatch>;

def AIXOS: SubtargetFeature<"aix", "IsAIX", "true", "AIX OS">;
def FeatureModernAIXAs
    : SubtargetFeature<"modern-aix-as", "HasModernAIXAs", "true",
                       "AIX system assembler is modern enough to support new mnes">;
def FeatureHardFloat : SubtargetFeature<"hard-float", "HasHardFloat", "true",
                              "Enable floating-point instructions">;

// Specifies that we are in 64-bit mode or that we should use 64-bit registers
// in 32-bit mode when possible. Requires Feature64Bit to be enabled.
def Feature64BitRegs : SubtargetFeature<"64bitregs","Use64BitRegs", "true",
                              "Enable 64-bit registers usage for ppc32 [beta]">;

// Specify if we should store and manipulate i1 values in the individual
// condition register bits.
def FeatureCRBits    : SubtargetFeature<"crbits", "UseCRBits", "true",
                              "Use condition-register bits individually">;
def FeatureFPU       : SubtargetFeature<"fpu","HasFPU","true",
                                        "Enable classic FPU instructions",
                                        [FeatureHardFloat]>;
def FeatureAltivec   : SubtargetFeature<"altivec","HasAltivec", "true",
                                        "Enable Altivec instructions",
                                        [FeatureFPU]>;
def FeatureSPE       : SubtargetFeature<"spe","HasSPE", "true",
                                        "Enable SPE instructions",
                                        [FeatureHardFloat]>;
// The single-precision embedded floating-point APU (SPFP APU) of the e200z3
// and e200z6: the scalar and vector single-precision instructions, without the
// double-precision efd* ones (e200z3 RM 5.10.4, Table 107; e200z6 RM 3.6.4,
// Table 3-6). Double precision is then soft-float.
def FeatureSPFP : SubtargetFeature<"spfp", "HasSPFP", "true",
                    "Enable only single-precision SPE embedded floating point "
                    "(no efd* instructions)",
                    [FeatureSPE]>;
// The embedded floating-point multiply-add instructions efsmadd, efsmsub,
// efsnmadd, efsnmsub and their vector forms evfsmadd, evfsmsub, evfsnmadd and
// evfsnmsub: on the e200z3 and on the e200z6 cores with VLE (EB689, Rev. 0,
// Tables 1 and 2; e200z3 RM Table 3), and part of EFPU2.
def FeatureEFPMulAdd : SubtargetFeature<"efp-madd", "HasEFPMulAdd", "true",
                         "Enable the embedded floating-point multiply-add "
                         "instructions",
                         [FeatureSPE]>;
// Embedded Floating-Point Unit, version 2 (EFPU2) of the e200z4 and e200z7:
// single precision only, with the multiply-add instructions and the
// additions of e200z4 RM Tables 6-16 and 6-17 (min, max, square root,
// half-precision conversions and the vector add/subtract and multiply
// variants). The e200z759n3 RM ch. 5 and the e200z7 RM ch. 5 have the same
// opcode tables.
def FeatureEFPU2 : SubtargetFeature<"efpu2", "HasEFPU2", "true",
                                        "Enable Embedded Floating-Point APU 2 instructions",
                                        [FeatureSPFP, FeatureEFPMulAdd]>;
// SPE2, the SPE 2.1 of the e200z760n3 (e200z7 RM ch. 6): the SPE 1.1
// instructions plus the byte and doubleword forms, dot products, modify-form
// loads and stores and the rest of SPE2PIM 3.7.1 (PPCInstrSPE2.td). NXP GCC
// spells it -mspe2.
def FeatureSPE2 : SubtargetFeature<"spe2", "HasSPE2", "true",
                                   "Enable SPE2 instructions",
                                   [FeatureSPE]>;
// The embedded floating point of the MPC57xx e200z4 cores, which have 32-bit
// GPRs and no SPE APU: the scalar single-precision efs* instructions of EFPU2
// only, without brinc, the SPE vector (ev*) instructions or efd* (AN4802,
// Rev. 0, Table 3: 32x32 GPRs, scalar floating point; MPC5744P RM, Rev. 6,
// 14.3 and Table 15-6). Code generation keeps single precision in the GPRs as
// with SPE, but the 64-bit SPE vector types are not legal.
def FeatureOnlyScalarEFP : SubtargetFeature<"efp-scalar-only",
                             "HasOnlyScalarEFP", "true",
                             "Has only the scalar single-precision embedded "
                             "floating-point instructions (no SPE vector or "
                             "efd* instructions)",
                             [FeatureSPFP]>;
def FeatureMFOCRF    : SubtargetFeature<"mfocrf","HasMFOCRF", "true",
                                        "Enable the MFOCRF instruction">;
def FeatureFSqrt     : SubtargetFeature<"fsqrt","HasFSQRT", "true",
                                        "Enable the fsqrt instruction",
                                        [FeatureFPU]>;
def FeatureFCPSGN    : SubtargetFeature<"fcpsgn", "HasFCPSGN", "true",
                                        "Enable the fcpsgn instruction",
                                        [FeatureFPU]>;
def FeatureFRE       : SubtargetFeature<"fre", "HasFRE", "true",
                                        "Enable the fre instruction",
                                        [FeatureFPU]>;
def FeatureFRES      : SubtargetFeature<"fres", "HasFRES", "true",
                                        "Enable the fres instruction",
                                        [FeatureFPU]>;
def FeatureFRSQRTE   : SubtargetFeature<"frsqrte", "HasFRSQRTE", "true",
                                        "Enable the frsqrte instruction",
                                        [FeatureFPU]>;
def FeatureFRSQRTES  : SubtargetFeature<"frsqrtes", "HasFRSQRTES", "true",
                                        "Enable the frsqrtes instruction",
                                        [FeatureFPU]>;
def FeatureRecipPrec : SubtargetFeature<"recipprec", "HasRecipPrec", "true",
                              "Assume higher precision reciprocal estimates">;
def FeatureSTFIWX    : SubtargetFeature<"stfiwx","HasSTFIWX", "true",
                                        "Enable the stfiwx instruction",
                                        [FeatureFPU]>;
def FeatureLFIWAX    : SubtargetFeature<"lfiwax","HasLFIWAX", "true",
                                        "Enable the lfiwax instruction",
                                        [FeatureFPU]>;
def FeatureFPRND     : SubtargetFeature<"fprnd", "HasFPRND", "true",
                                        "Enable the fri[mnpz] instructions",
                                        [FeatureFPU]>;
def FeatureFPCVT     : SubtargetFeature<"fpcvt", "HasFPCVT", "true",
  "Enable fc[ft]* (unsigned and single-precision) and lfiwzx instructions",
                                        [FeatureFPU]>;
def FeatureISEL      : SubtargetFeature<"isel","HasISEL", "true",
                                        "Enable the isel instruction">;
def FeatureBPERMD    : SubtargetFeature<"bpermd", "HasBPERMD", "true",
                                        "Enable the bpermd instruction">;
def FeatureExtDiv    : SubtargetFeature<"extdiv", "HasExtDiv", "true",
                                        "Enable extended divide instructions">;
def FeatureLDBRX     : SubtargetFeature<"ldbrx","HasLDBRX", "true",
                                        "Enable the ldbrx instruction">;
def FeatureCMPB      : SubtargetFeature<"cmpb", "HasCMPB", "true",
                                        "Enable the cmpb instruction">;
def FeatureICBT      : SubtargetFeature<"icbt","HasICBT", "true",
                                        "Enable icbt instruction">;
def FeatureBookE     : SubtargetFeature<"booke", "IsBookE", "true",
                                        "Enable Book E instructions",
                                        [FeatureICBT]>;
def FeatureMSYNC     : SubtargetFeature<"msync", "HasOnlyMSYNC", "true",
                              "Has only the msync instruction instead of sync",
                              [FeatureBookE]>;
def FeatureE500      : SubtargetFeature<"e500", "IsE500", "true",
                                        "Enable E500/E500mc instructions">;
// The Variable-Length Encoding (VLE) category: the 16- and 32-bit e_ and se_
// instructions of the VLE Programming Environments Manual (VLEPEM), Rev. 0.
// Code is generated in VLE when this is set, as with GCC's -mvle. Selecting a
// core that can run VLE pages does not set it, because those cores also run
// Book E pages (VLEPEM 2.2).
// VLE extends Book E implementations (VLE Programming Interface Manual, Rev. 1,
// ch. 3), so it implies Book E.
def FeatureVLE       : SubtargetFeature<"vle", "HasVLE", "true",
                         "Enable Variable-Length Encoding (VLE) instructions",
                         [FeatureBookE]>;
// The Volatile Context Save/Restore category of the e200z4 and e200z7: the VLE
// e_lmv* and e_stmv* instructions (e200z4 RM 3.15; e200z7 RM 3.14).
def FeatureVolatileContext : SubtargetFeature<"volatile-context",
                               "HasVolatileContext", "true",
                               "Enable the VLE volatile context save and "
                               "restore instructions">;
// The Debug Notify Halt instructions dnh, e_dnh and se_dnh of the Enhanced
// Debug category (e200z4 RM 3.11.1; e200z7 RM 3.10.1; Power ISA 2.07B, dnh).
def FeatureDNH       : SubtargetFeature<"dnh", "HasDNH", "true",
                         "Enable the Debug Notify Halt instructions">;
// The 32-bit VLE system call e_sc (Power ISA 2.07B Book VLE 4.3), which
// VLEPEM Rev. 0 and the e200z1-z7 RMs do not have; the MPC57xx e200z4251n3
// lists it (MPC5744P RM, Rev. 6, Table 15-5).
def FeatureVLESC     : SubtargetFeature<"vle-esc", "HasVLESC", "true",
                         "Enable the 32-bit VLE system call e_sc",
                         [FeatureVLE]>;
// The core memory protection unit (MPU) of the MPC57xx e200z4 cores, which
// replaces the MMU: mpure, mpuwe and mpusync read, write and synchronize its
// region descriptors through the MAS registers (MPC5744P RM, Rev. 6, 15.9.2 to
// 15.9.5).
def FeatureMPU       : SubtargetFeature<"mpu", "HasMPU", "true",
                         "Enable the e200 core MPU instructions mpure, mpuwe "
                         "and mpusync",
                         [FeatureBookE]>;
// The Decorated Storage category: loads and stores that send a decoration
// (rA) with the address (rB) to the device, and the notify dsn (Power ISA
// 2.07B Book II ch. 8; EREF 2.0 4.6.1.2.9). The MPC57xx e200z4 cores issue
// them to the Decorated Storage Memory Controller (MPC5744P RM, Rev. 6,
// ch. 34).
def FeatureDecoratedStorage : SubtargetFeature<"decorated-storage",
                         "HasDecoratedStorage", "true",
                         "Enable the decorated storage instructions",
                         [FeatureBookE]>;
// The cache-bypass decorated loads and stores l[bhw]dcbx and st[bhw]dcbx of
// the MPC57xx e200z4 cores (MPC5744P RM, Rev. 6, 34.1, Table 34-1), which the
// Power ISA and the EREF do not define.
def FeatureDecoratedCacheBypass : SubtargetFeature<"decorated-cache-bypass",
                         "HasDecoratedCacheBypass", "true",
                         "Enable the cache-bypass decorated loads and stores",
                         [FeatureDecoratedStorage]>;
def FeatureSecurePlt : SubtargetFeature<"secure-plt","IsSecurePlt", "true",
                                        "Enable secure plt mode">;
def FeaturePPC4xx    : SubtargetFeature<"ppc4xx", "IsPPC4xx", "true",
                                        "Enable PPC 4xx instructions">;
def FeaturePPC6xx    : SubtargetFeature<"ppc6xx", "IsPPC6xx", "true",
                                        "Enable PPC 6xx instructions">;
def FeatureVSX       : SubtargetFeature<"vsx","HasVSX", "true",
                                        "Enable VSX instructions",
                                        [FeatureAltivec]>;
def FeatureTwoConstNR :
  SubtargetFeature<"two-const-nr", "NeedsTwoConstNR", "true",
                   "Requires two constant Newton-Raphson computation">;
def FeatureP8Altivec : SubtargetFeature<"power8-altivec", "HasP8Altivec", "true",
                                        "Enable POWER8 Altivec instructions",
                                        [FeatureAltivec]>;
def FeatureP8Crypto : SubtargetFeature<"crypto", "HasP8Crypto", "true",
                                       "Enable POWER8 Crypto instructions",
                                       [FeatureP8Altivec]>;
def FeatureP8Vector  : SubtargetFeature<"power8-vector", "HasP8Vector", "true",
                                        "Enable POWER8 vector instructions",
                                        [FeatureVSX, FeatureP8Altivec]>;
def FeatureDirectMove :
  SubtargetFeature<"direct-move", "HasDirectMove", "true",
                   "Enable Power8 direct move instructions",
                   [FeatureVSX]>;
def FeaturePartwordAtomic : SubtargetFeature<"partword-atomics",
                                             "HasPartwordAtomics", "true",
                                             "Enable l[bh]arx and st[bh]cx.">;
def FeatureQuadwordAtomic : SubtargetFeature<"quadword-atomics",
                                             "HasQuadwordAtomics", "true",
                                             "Enable lqarx and stqcx.">;
// Set on CPUs that keep the larx reservation across a fence before the stcx.
def FeatureFenceKeepsReservation :
  SubtargetFeature<"fence-keeps-reservation", "FenceKeepsReservation", "true",
                   "A fence between larx and stcx. keeps the reservation", [],
                   InlineIgnore>;
def FeatureInvariantFunctionDescriptors :
  SubtargetFeature<"invariant-function-descriptors",
                   "HasInvariantFunctionDescriptors", "true",
                   "Assume function descriptors are invariant",
                   [], InlineInverse>;
def FeatureLongCall : SubtargetFeature<"longcall", "UseLongCalls", "true",
                                       "Always use indirect calls">;
def FeatureHTM : SubtargetFeature<"htm", "HasHTM", "true",
                                  "Enable Hardware Transactional Memory instructions">;
def FeatureMFTB   : SubtargetFeature<"", "IsFeatureMFTB", "true",
                                        "Implement mftb using the mfspr instruction">;
def FeatureFusion : SubtargetFeature<"fusion", "HasFusion", "true",
                                     "Target supports instruction fusion">;
def FeatureAddiLoadFusion : SubtargetFeature<"fuse-addi-load",
                                             "HasAddiLoadFusion", "true",
                                             "Power8 Addi-Load fusion",
                                             [FeatureFusion]>;
def FeatureAddisLoadFusion : SubtargetFeature<"fuse-addis-load",
                                              "HasAddisLoadFusion", "true",
                                              "Power8 Addis-Load fusion",
                                              [FeatureFusion]>;
def FeatureStoreFusion : SubtargetFeature<"fuse-store", "HasStoreFusion", "true",
                                          "Target supports store clustering",
                                          [FeatureFusion]>;
def FeatureArithAddFusion :
  SubtargetFeature<"fuse-arith-add", "HasArithAddFusion", "true",
                   "Target supports Arithmetic Operations with Add fusion",
                   [FeatureFusion]>;
def FeatureAddLogicalFusion :
  SubtargetFeature<"fuse-add-logical", "HasAddLogicalFusion", "true",
                   "Target supports Add with Logical Operations fusion",
                   [FeatureFusion]>;
def FeatureLogicalAddFusion :
  SubtargetFeature<"fuse-logical-add", "HasLogicalAddFusion", "true",
                   "Target supports Logical with Add Operations fusion",
                   [FeatureFusion]>;
def FeatureLogicalFusion :
  SubtargetFeature<"fuse-logical", "HasLogicalFusion", "true",
                   "Target supports Logical Operations fusion",
                   [FeatureFusion]>;
def FeatureSha3Fusion :
  SubtargetFeature<"fuse-sha3", "HasSha3Fusion", "true",
                   "Target supports SHA3 assist fusion",
                   [FeatureFusion]>;
def FeatureCompareFusion:
  SubtargetFeature<"fuse-cmp", "HasCompareFusion", "true",
                   "Target supports Comparison Operations fusion",
                   [FeatureFusion]>;
def FeatureWideImmFusion:
  SubtargetFeature<"fuse-wideimm", "HasWideImmFusion", "true",
                   "Target supports Wide-Immediate fusion",
                   [FeatureFusion]>;
def FeatureZeroMoveFusion:
  SubtargetFeature<"fuse-zeromove", "HasZeroMoveFusion", "true",
                   "Target supports move to SPR with branch fusion",
                   [FeatureFusion]>;
def FeatureBack2BackFusion:
  SubtargetFeature<"fuse-back2back", "HasBack2BackFusion", "true",
                   "Target supports general back to back fusion",
                   [FeatureFusion]>;
def FeatureUnalignedFloats :
  SubtargetFeature<"allow-unaligned-fp-access", "AllowsUnalignedFPAccess",
                   "true", "CPU does not trap on unaligned FP access">;
def FeaturePPCPreRASched:
  SubtargetFeature<"ppc-prera-sched", "UsePPCPreRASchedStrategy", "true",
                   "Use PowerPC pre-RA scheduling strategy",
                   [], InlineIgnore>;
def FeaturePPCPostRASched:
  SubtargetFeature<"ppc-postra-sched", "UsePPCPostRASchedStrategy", "true",
                   "Use PowerPC post-RA scheduling strategy",
                   [], InlineIgnore>;
def FeatureFloat128 :
  SubtargetFeature<"float128", "HasFloat128", "true",
                   "Enable the __float128 data type for IEEE-754R Binary128.",
                   [FeatureVSX]>;
def FeaturePOPCNTD   : SubtargetFeature<"popcntd","HasPOPCNTD",
                                        "POPCNTD_Fast",
                                        "Enable the popcnt[dw] instructions">;
// Note that for the a2 processor models we should not use popcnt[dw] by
// default. These processors do support the instructions, but they're
// microcoded, and the software emulation is about twice as fast.
def FeatureSlowPOPCNTD : SubtargetFeature<"slow-popcntd","HasPOPCNTD",
                                          "POPCNTD_Slow",
                                          "Has slow popcnt[dw] instructions",
                                          [], InlineIgnore>;

def DeprecatedDST    : SubtargetFeature<"", "IsDeprecatedDST", "true",
  "Treat vector data stream cache control instructions as deprecated">;

def FeatureISA2_06 : SubtargetFeature<"isa-v206-instructions", "IsISA2_06",
                                      "true",
                                      "Enable instructions in ISA 2.06.">;
def FeatureISA2_07 : SubtargetFeature<"isa-v207-instructions", "IsISA2_07",
                                      "true",
                                      "Enable instructions in ISA 2.07.",
                                      [FeatureISA2_06]>;
def FeatureISA3_0 : SubtargetFeature<"isa-v30-instructions", "IsISA3_0",
                                     "true",
                                     "Enable instructions in ISA 3.0.",
                                     [FeatureISA2_07]>;
def FeatureISA3_1 : SubtargetFeature<"isa-v31-instructions", "IsISA3_1",
                                     "true",
                                     "Enable instructions in ISA 3.1.",
                                     [FeatureISA3_0]>;
def FeatureISAFuture : SubtargetFeature<"isa-future-instructions",
                                        "IsISAFuture", "true",
                                        "Enable instructions for Future ISA.",
                                        [FeatureISA3_1]>;
def FeatureP9Altivec : SubtargetFeature<"power9-altivec", "HasP9Altivec", "true",
                                        "Enable POWER9 Altivec instructions",
                                        [FeatureISA3_0, FeatureP8Altivec]>;
def FeatureP9Vector  : SubtargetFeature<"power9-vector", "HasP9Vector", "true",
                                        "Enable POWER9 vector instructions",
                                        [FeatureISA3_0, FeatureP8Vector,
                                         FeatureP9Altivec]>;
def FeatureP10Vector  : SubtargetFeature<"power10-vector", "HasP10Vector",
                                         "true",
                                         "Enable POWER10 vector instructions",
                                         [FeatureISA3_1, FeatureP9Vector]>;
def FeatureFutureVector : SubtargetFeature<"future-vector", "HasFutureVector",
                                           "true",
                                           "Enable Future vector instructions",
                                           [FeatureISAFuture, FeatureP10Vector]>;
// A separate feature for this even though it is equivalent to P9Vector
// because this is a feature of the implementation rather than the architecture
// and may go away with future CPU's.
def FeatureVectorsUseTwoUnits : SubtargetFeature<"vectors-use-two-units",
                                                 "VectorsUseTwoUnits",
                                                 "true",
                                                 "Vectors use two units",
                                                 [], InlineIgnore>;
def FeaturePrefixInstrs : SubtargetFeature<"prefix-instrs", "HasPrefixInstrs",
                                           "true",
                                           "Enable prefixed instructions",
                                           [FeatureISA3_1]>;
def FeaturePCRelativeMemops :
  SubtargetFeature<"pcrelative-memops", "HasPCRelativeMemops", "true",
                   "Enable PC relative Memory Ops",
                   [FeatureISA3_0, FeaturePrefixInstrs]>;
def FeaturePairedVectorMemops:
  SubtargetFeature<"paired-vector-memops", "PairedVectorMemops", "true",
                   "32Byte load and store instructions",
                   [FeatureISA3_0, FeatureVSX]>;
def FeatureMMA : SubtargetFeature<"mma", "HasMMA", "true",
                                  "Enable MMA instructions",
                                  [FeatureP8Vector, FeatureP9Altivec,
                                   FeaturePairedVectorMemops]>;
def FeatureROPProtect :
  SubtargetFeature<"rop-protect", "HasROPProtect", "true",
                   "Add ROP protect">;

def FeaturePrivileged :
  SubtargetFeature<"privileged", "HasPrivileged", "true",
                   "Add privileged instructions">;

// Specifies that local-exec TLS accesses in any function with this target
// attribute should use the optimized TOC-free sequence (where the offset is an
// immediate off of R13 for which the linker might add fix-up code if the
// immediate is too large).
// Clearly, this isn't really a feature of the subtarget, but is used as a
// convenient way to affect code generation for individual functions.
def FeatureAIXLocalExecTLS :
  SubtargetFeature<"aix-small-local-exec-tls", "HasAIXSmallLocalExecTLS", "true",
                   "Produce a TOC-free local-exec TLS sequence for this function "
                   "for 64-bit AIX">;

// Specifies that local-dynamic TLS accesses in any function with this target
// attribute should use the optimized sequence (where the offset is an immediate
// off the module-handle for which the linker might add fix-up code for if the
// immediate is too large).
def FeatureAIXLocalDynamicTLS :
  SubtargetFeature<"aix-small-local-dynamic-tls", "HasAIXSmallLocalDynamicTLS",
                   "true", "Produce a faster local-dynamic TLS sequence for this "
                   "function for 64-bit AIX">;

def FeatureAIXSharedLibTLSModelOpt :
  SubtargetFeature<"aix-shared-lib-tls-model-opt",
                   "HasAIXShLibTLSModelOpt", "true",
                   "Tune TLS model at function level in shared library loaded "
                   "with the main program (for 64-bit AIX only)">;

def FeaturePredictableSelectIsExpensive :
  SubtargetFeature<"predictable-select-expensive",
                   "PredictableSelectIsExpensive",
                   "true",
                   "Prefer likely predicted branches over selects",
                   [], InlineIgnore>;

def FeatureFastMFLR : SubtargetFeature<"fast-MFLR", "HasFastMFLR", "true",
                                       "MFLR is a fast instruction",
                                       [], InlineIgnore>;

// When enabled indirect calls will place the address of the descriptor
// into r11 and do a direct branch to the ._ptrgl routine.
def FeaturePointerGlueHelper :
 SubtargetFeature<"use-ptrgl-helper", "UsePointerGlueHelper", "true",
                  "Use ._ptrgl for indirect calls",
                  [], InlineMustMatch>;

//===----------------------------------------------------------------------===//
// PowerPC Instruction Predicate Definitions.

def IsLittleEndian : Predicate<"Subtarget->isLittleEndian()">;
def IsBigEndian : Predicate<"!Subtarget->isLittleEndian()">;
def IsPPC32 : Predicate<"!Subtarget->isPPC64()">;
def IsPPC64 : Predicate<"Subtarget->isPPC64()">;
def IsBookE  : Predicate<"Subtarget->isBookE()">;
def IsNotBookE  : Predicate<"!Subtarget->isBookE()">;
def HasOnlyMSYNC : Predicate<"Subtarget->hasOnlyMSYNC()">;
def HasSYNC   : Predicate<"!Subtarget->hasOnlyMSYNC()">;
def IsPPC4xx  : Predicate<"Subtarget->isPPC4xx()">;
def IsPPC6xx  : Predicate<"Subtarget->isPPC6xx()">;
def IsE500  : Predicate<"Subtarget->isE500()">;
def HasSPE  : Predicate<"Subtarget->hasSPE()">;
// SPE.Embedded Float Scalar Double (efd*), which single-precision units lack.
def HasSPEFloatDouble : Predicate<"!Subtarget->hasSPFP()">,
                        AssemblerPredicate<(all_of (none_of FeatureSPFP))>;
// brinc and the SPE vector instructions, including the vector floating-point
// ones, which cores with only scalar embedded floating point lack.
def HasSPEVector : Predicate<"!Subtarget->hasOnlyScalarEFP()">,
                   AssemblerPredicate<(all_of (none_of FeatureOnlyScalarEFP))>;
def HasEFPMulAdd : Predicate<"Subtarget->hasEFPMulAdd()">,
                   AssemblerPredicate<(all_of FeatureEFPMulAdd), "efp-madd">;
def HasEFPU2 : Predicate<"Subtarget->hasEFPU2()">,
               AssemblerPredicate<(all_of FeatureEFPU2), "efpu2">;
def HasSPE2 : Predicate<"Subtarget->hasSPE2()">,
              AssemblerPredicate<(all_of FeatureSPE2), "spe2">;
// CR bits are allocatable (i1 in CRBITRC); PPCTargetMachine turns them on
// from -O2.
def UseCRBits : Predicate<"Subtarget->useCRBits()">;
def NoCRBits : Predicate<"!Subtarget->useCRBits()">;
def HasVLE  : Predicate<"Subtarget->hasVLE()">,
              AssemblerPredicate<(all_of FeatureVLE), "vle">;
def NotVLE  : Predicate<"!Subtarget->hasVLE()">;
def HasVolatileContext : Predicate<"Subtarget->hasVolatileContext()">,
    AssemblerPredicate<(all_of FeatureVolatileContext), "volatile-context">;
def HasDNH  : Predicate<"Subtarget->hasDNH()">,
              AssemblerPredicate<(all_of FeatureDNH), "dnh">;
def HasVLESC : Predicate<"Subtarget->hasVLESC()">,
               AssemblerPredicate<(all_of FeatureVLESC), "vle-esc">;
def HasMPU  : Predicate<"Subtarget->hasMPU()">,
              AssemblerPredicate<(all_of FeatureMPU), "mpu">;
def HasDecoratedStorage : Predicate<"Subtarget->hasDecoratedStorage()">,
    AssemblerPredicate<(all_of FeatureDecoratedStorage), "decorated-storage">;
def HasDecoratedCacheBypass : Predicate<"Subtarget->hasDecoratedCacheBypass()">,
    AssemblerPredicate<(all_of FeatureDecoratedCacheBypass),
                       "decorated-cache-bypass">;
// Book E and Power ISA 3.0 define different wait instructions: extended opcode
// 62 with WC and WH in the EREF (Wait category) and the e200 reference manuals,
// and extended opcode 30 with L in Power ISA 3.0.
def HasBookEWait : Predicate<"Subtarget->isBookE()">,
                   AssemblerPredicate<(all_of FeatureBookE), "booke">;
def NotBookEWait : Predicate<"!Subtarget->isBookE()">,
                   AssemblerPredicate<(all_of (none_of FeatureBookE))>;
def HasICBT : Predicate<"Subtarget->hasICBT()">;
def HasPartwordAtomics : Predicate<"Subtarget->hasPartwordAtomics()">;
def HasQuadwordAtomics : Predicate<"Subtarget->hasQuadwordAtomics()">;
def HasBPERMD : Predicate<"Subtarget->hasBPERMD()">;
def HasExtDiv : Predicate<"Subtarget->hasExtDiv()">;
def HasFPU : Predicate<"Subtarget->hasFPU()">;
def HasHTM : Predicate<"Subtarget->hasHTM()">;
def HasDirectMove : Predicate<"Subtarget->hasDirectMove()">;
def HasP8Crypto : Predicate<"Subtarget->hasP8Crypto()">;
def PCRelativeMemops : Predicate<"Subtarget->hasPCRelativeMemops()">;
def PrefixInstrs : Predicate<"Subtarget->hasPrefixInstrs()">;
def PairedVectorMemops : Predicate<"Subtarget->pairedVectorMemops()">;
def MMA : Predicate<"Subtarget->hasMMA()">;

// Vector support predicates
def HasVSX : Predicate<"Subtarget->hasVSX()">;
def NoP8Vector : Predicate<"!Subtarget->hasP8Vector()">;
def HasP8Vector : Predicate<"Subtarget->hasP8Vector()">;
def HasAltivec : Predicate<"Subtarget->hasAltivec()">;
def HasP8Altivec : Predicate<"Subtarget->hasP8Altivec()">;
def NoP9Vector : Predicate<"!Subtarget->hasP9Vector()">;
def HasP9Vector : Predicate<"Subtarget->hasP9Vector()">;
def NoP9Altivec : Predicate<"!Subtarget->hasP9Altivec()">;
def HasP9Altivec : Predicate<"Subtarget->hasP9Altivec()">;
def HasOnlySwappingMemOps : Predicate<"!Subtarget->hasP9Vector()">;
def NoP10Vector : Predicate<"!Subtarget->hasP10Vector()">;
def HasP10Vector : Predicate<"Subtarget->hasP10Vector()">;
def HasFutureVector : Predicate<"Subtarget->hasFutureVector()">;

// Predicates used to differenciate between different ISAs.
def IsISA2_06 : Predicate<"Subtarget->isISA2_06()">;
def IsISA2_07 : Predicate<"Subtarget->isISA2_07()">;
def IsISA3_0 : Predicate<"Subtarget->isISA3_0()">;
def IsNotISA3_0 : Predicate<"!Subtarget->isISA3_0()">;
def IsISA3_1 : Predicate<"Subtarget->isISA3_1()">;
def IsNotISA3_1 : Predicate<"!Subtarget->isISA3_1()">;
def IsISAFuture : Predicate<"Subtarget->isISAFuture()">;
def IsNotISAFuture : Predicate<"!Subtarget->isISAFuture()">;

// AIX assembler may not be modern enough to support some extended mne.
def ModernAs: Predicate<"!Subtarget->isAIXABI() || Subtarget->HasModernAIXAs">,
                 AssemblerPredicate<(any_of (none_of AIXOS),
                                            FeatureModernAIXAs)>;
def IsAIX : Predicate<"Subtarget->isAIXABI()">;
def NotAIX : Predicate<"!Subtarget->isAIXABI()">;

// Since new processors generally contain a superset of features of those that
// came before them, the idea is to make implementations of new processors
// less error prone and easier to read.
// Namely:
//     list<SubtargetFeature> P8InheritableFeatures = ...
//     list<SubtargetFeature> FutureProcessorAddtionalFeatures =
//         [ features that Power8 does not support but inheritable ]
//     list<SubtargetFeature> FutureProcessorSpecificFeatures =
//         [ features that Power8 does not support and not inheritable ]
//     list<SubtargetFeature> FutureProcessorInheritableFeatures =
//         !listconcat(P8InheritableFeatures, FutureProcessorAddtionalFeatures)
//     list<SubtargetFeature> FutureProcessorFeatures =
//         !listconcat(FutureProcessorInheritableFeatures,
//                     FutureProcessorSpecificFeatures)

// Makes it explicit and obvious what is new in FutureProcessor vs. Power8 as
// well as providing a single point of definition if the feature set will be
// used elsewhere.
def ProcessorFeatures {
  // Power7
  list<SubtargetFeature> P7InheritableFeatures = [DirectivePwr7,
                                                  FeatureAltivec,
                                                  FeatureVSX,
                                                  FeatureMFOCRF,
                                                  FeatureFCPSGN,
                                                  FeatureFSqrt,
                                                  FeatureFRE,
                                                  FeatureFRES,
                                                  FeatureFRSQRTE,
                                                  FeatureFRSQRTES,
                                                  FeatureRecipPrec,
                                                  FeatureSTFIWX,
                                                  FeatureLFIWAX,
                                                  FeatureFPRND,
                                                  FeatureFPCVT,
                                                  FeatureISEL,
                                                  FeaturePOPCNTD,
                                                  FeatureCMPB,
                                                  FeatureLDBRX,
                                                  Feature64BitSupport,
                                                  /* Feature64BitRegs, */
                                                  FeatureBPERMD,
                                                  FeatureExtDiv,
                                                  FeatureMFTB,
                                                  DeprecatedDST,
                                                  FeatureTwoConstNR,
                                                  FeatureUnalignedFloats,
                                                  FeatureISA2_06,
                                                  FeatureFenceKeepsReservation];
  list<SubtargetFeature> P7SpecificFeatures = [];
  list<SubtargetFeature> P7Features =
    !listconcat(P7InheritableFeatures, P7SpecificFeatures);

  // Power8
  list<SubtargetFeature> P8AdditionalFeatures =
    [DirectivePwr8,
     FeatureP8Altivec,
     FeatureP8Vector,
     FeatureP8Crypto,
     FeatureDirectMove,
     FeatureICBT,
     FeaturePartwordAtomic,
     FeatureQuadwordAtomic,
     FeaturePredictableSelectIsExpensive,
     FeatureISA2_07,
     FeatureCRBits
    ];

  list<SubtargetFeature> P8SpecificFeatures = [FeatureAddiLoadFusion,
                                               FeatureHTM,
                                               FeatureAddisLoadFusion];
  list<SubtargetFeature> P8InheritableFeatures =
    !listconcat(P7InheritableFeatures, P8AdditionalFeatures);
  list<SubtargetFeature> P8Features =
    !listconcat(P8InheritableFeatures, P8SpecificFeatures);

  // Power9
  list<SubtargetFeature> P9AdditionalFeatures =
    [DirectivePwr9,
     FeatureP9Altivec,
     FeatureP9Vector,
     FeaturePPCPreRASched,
     FeaturePPCPostRASched,
     FeatureISA3_0
    ];

  // Some features are unique to Power9 and there is no reason to assume
  // they will be part of any future CPUs. One example is the narrower
  // dispatch for vector operations than scalar ones. For the time being,
  // this list also includes scheduling-related features since we do not have
  // enough info to create custom scheduling strategies for future CPUs.
  list<SubtargetFeature> P9SpecificFeatures = [FeatureVectorsUseTwoUnits, FeatureHTM];
  list<SubtargetFeature> P9InheritableFeatures =
    !listconcat(P8InheritableFeatures, P9AdditionalFeatures);
  list<SubtargetFeature> P9Features =
    !listconcat(P9InheritableFeatures, P9SpecificFeatures);

  // Power10
  // For P10 CPU we assume that all of the existing features from Power9
  // still exist with the exception of those we know are Power9 specific.
  list<SubtargetFeature> FusionFeatures = [
    FeatureStoreFusion, FeatureAddLogicalFusion, FeatureLogicalAddFusion,
    FeatureLogicalFusion, FeatureArithAddFusion, FeatureSha3Fusion,
  ];
  list<SubtargetFeature> P10AdditionalFeatures =
    !listconcat(FusionFeatures, [
       DirectivePwr10, FeatureISA3_1, FeaturePrefixInstrs,
       FeaturePCRelativeMemops, FeatureP10Vector, FeatureMMA,
       FeaturePairedVectorMemops, FeatureFastMFLR]);
  list<SubtargetFeature> P10SpecificFeatures = [];
  list<SubtargetFeature> P10InheritableFeatures =
    !listconcat(P9InheritableFeatures, P10AdditionalFeatures);
  list<SubtargetFeature> P10Features =
    !listconcat(P10InheritableFeatures, P10SpecificFeatures);

  // Power11
  // For P11 CPU we assume that all the existing features from Power10
  // still exist with the exception of those we know are Power10 specific.
  list<SubtargetFeature> P11AdditionalFeatures =
    [DirectivePwr11];
  list<SubtargetFeature> P11SpecificFeatures =
    [];
  list<SubtargetFeature> P11InheritableFeatures =
    !listconcat(P10InheritableFeatures, P11AdditionalFeatures);
  list<SubtargetFeature> P11Features =
    !listconcat(P11InheritableFeatures, P11SpecificFeatures);

  // Future
  // For future CPU we assume that all of the existing features from Power11
  // still exist with the exception of those we know are Power11 specific.
  list<SubtargetFeature> FutureAdditionalFeatures = [DirectivePwrFuture,
                                                     FeatureISAFuture,
                                                     FeatureFutureVector];
  list<SubtargetFeature> FutureSpecificFeatures = [];
  list<SubtargetFeature> FutureInheritableFeatures =
    !listconcat(P11InheritableFeatures, FutureAdditionalFeatures);
  list<SubtargetFeature> FutureFeatures =
    !listconcat(FutureInheritableFeatures, FutureSpecificFeatures);
}

// Note: Future features to add when support is extended to more
// recent ISA levels:
//
// DFP          p6, p6x, p7        decimal floating-point instructions
// POPCNTB      p5 through p7      popcntb and related instructions
