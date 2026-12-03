//===-- restgpr.S - Restore nonvolatile GPRs for 32-bit PowerPC -----------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// The register restoring functions of the Power Architecture 32-bit ABI
// Supplement 1.0 Embedded (3.3.4, 6.1.2), which libgcc provides for
// GCC. Each loads r(m) through r31 from the 32-bit general register save area,
// which ends at the back chain word whose address is in r11:
//  - _restgpr_m returns.
//  - _restgpr_m_x also loads the LR save word into the LR, removes the stack
//    frame and returns to the caller's caller.
//  - _restgpr_m_t also loads the LR save word into r0 and removes the stack
//    frame, so that its caller can tail-call.
//
//===----------------------------------------------------------------------===//

#include "../assembly.h"

#if defined(__powerpc__) && !defined(__powerpc64__) && defined(__ELF__)

// VLE code calls these functions with e_bl, so a VLE build has VLE versions
// (VLE Programming Environments Manual, Rev. 0, ch. 3): e_lwz and e_stw for
// lwz and stw, se_blr for blr. mr and mtlr keep their encoding.
#if defined(__VLE__)
#define LWZ e_lwz
#define STW e_stw
#define BLR se_blr
#else
#define LWZ lwz
#define STW stw
#define BLR blr
#endif

// Each entry point falls through to the next one.
#define DEFINE_ENTRY(name)                                                     \
  .globl SYMBOL_NAME(name) SEPARATOR                                           \
  SYMBOL_IS_FUNC(SYMBOL_NAME(name)) SEPARATOR                                  \
  DECLARE_SYMBOL_VISIBILITY(name)                                              \
  SYMBOL_NAME(name):

  TEXT_SECTION
  .p2align 2

DEFINE_ENTRY(_restgpr_14)
  LWZ 14, -72(11)
DEFINE_ENTRY(_restgpr_15)
  LWZ 15, -68(11)
DEFINE_ENTRY(_restgpr_16)
  LWZ 16, -64(11)
DEFINE_ENTRY(_restgpr_17)
  LWZ 17, -60(11)
DEFINE_ENTRY(_restgpr_18)
  LWZ 18, -56(11)
DEFINE_ENTRY(_restgpr_19)
  LWZ 19, -52(11)
DEFINE_ENTRY(_restgpr_20)
  LWZ 20, -48(11)
DEFINE_ENTRY(_restgpr_21)
  LWZ 21, -44(11)
DEFINE_ENTRY(_restgpr_22)
  LWZ 22, -40(11)
DEFINE_ENTRY(_restgpr_23)
  LWZ 23, -36(11)
DEFINE_ENTRY(_restgpr_24)
  LWZ 24, -32(11)
DEFINE_ENTRY(_restgpr_25)
  LWZ 25, -28(11)
DEFINE_ENTRY(_restgpr_26)
  LWZ 26, -24(11)
DEFINE_ENTRY(_restgpr_27)
  LWZ 27, -20(11)
DEFINE_ENTRY(_restgpr_28)
  LWZ 28, -16(11)
DEFINE_ENTRY(_restgpr_29)
  LWZ 29, -12(11)
DEFINE_ENTRY(_restgpr_30)
  LWZ 30, -8(11)
DEFINE_ENTRY(_restgpr_31)
  LWZ 31, -4(11)
  BLR

DEFINE_ENTRY(_restgpr_14_x)
  LWZ 14, -72(11)
DEFINE_ENTRY(_restgpr_15_x)
  LWZ 15, -68(11)
DEFINE_ENTRY(_restgpr_16_x)
  LWZ 16, -64(11)
DEFINE_ENTRY(_restgpr_17_x)
  LWZ 17, -60(11)
DEFINE_ENTRY(_restgpr_18_x)
  LWZ 18, -56(11)
DEFINE_ENTRY(_restgpr_19_x)
  LWZ 19, -52(11)
DEFINE_ENTRY(_restgpr_20_x)
  LWZ 20, -48(11)
DEFINE_ENTRY(_restgpr_21_x)
  LWZ 21, -44(11)
DEFINE_ENTRY(_restgpr_22_x)
  LWZ 22, -40(11)
DEFINE_ENTRY(_restgpr_23_x)
  LWZ 23, -36(11)
DEFINE_ENTRY(_restgpr_24_x)
  LWZ 24, -32(11)
DEFINE_ENTRY(_restgpr_25_x)
  LWZ 25, -28(11)
DEFINE_ENTRY(_restgpr_26_x)
  LWZ 26, -24(11)
DEFINE_ENTRY(_restgpr_27_x)
  LWZ 27, -20(11)
DEFINE_ENTRY(_restgpr_28_x)
  LWZ 28, -16(11)
DEFINE_ENTRY(_restgpr_29_x)
  LWZ 29, -12(11)
DEFINE_ENTRY(_restgpr_30_x)
  LWZ 30, -8(11)
DEFINE_ENTRY(_restgpr_31_x)
  LWZ 31, -4(11)
  LWZ 0, 4(11)
  mr 1, 11
  mtlr 0
  BLR

DEFINE_ENTRY(_restgpr_14_t)
  LWZ 14, -72(11)
DEFINE_ENTRY(_restgpr_15_t)
  LWZ 15, -68(11)
DEFINE_ENTRY(_restgpr_16_t)
  LWZ 16, -64(11)
DEFINE_ENTRY(_restgpr_17_t)
  LWZ 17, -60(11)
DEFINE_ENTRY(_restgpr_18_t)
  LWZ 18, -56(11)
DEFINE_ENTRY(_restgpr_19_t)
  LWZ 19, -52(11)
DEFINE_ENTRY(_restgpr_20_t)
  LWZ 20, -48(11)
DEFINE_ENTRY(_restgpr_21_t)
  LWZ 21, -44(11)
DEFINE_ENTRY(_restgpr_22_t)
  LWZ 22, -40(11)
DEFINE_ENTRY(_restgpr_23_t)
  LWZ 23, -36(11)
DEFINE_ENTRY(_restgpr_24_t)
  LWZ 24, -32(11)
DEFINE_ENTRY(_restgpr_25_t)
  LWZ 25, -28(11)
DEFINE_ENTRY(_restgpr_26_t)
  LWZ 26, -24(11)
DEFINE_ENTRY(_restgpr_27_t)
  LWZ 27, -20(11)
DEFINE_ENTRY(_restgpr_28_t)
  LWZ 28, -16(11)
DEFINE_ENTRY(_restgpr_29_t)
  LWZ 29, -12(11)
DEFINE_ENTRY(_restgpr_30_t)
  LWZ 30, -8(11)
DEFINE_ENTRY(_restgpr_31_t)
  LWZ 31, -4(11)
  LWZ 0, 4(11)
  mr 1, 11
  BLR

#endif

NO_EXEC_STACK_DIRECTIVE
