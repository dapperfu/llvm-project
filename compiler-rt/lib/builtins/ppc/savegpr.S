//===-- savegpr.S - Save nonvolatile GPRs for 32-bit PowerPC --------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// The register saving functions _savegpr_14 to _savegpr_31 of the Power
// Architecture 32-bit ABI Supplement 1.0 Embedded (3.3.4, 6.1.2), which
// libgcc provides for GCC. _savegpr_m stores r(m) through r31 into the 32-bit
// general register save area, which ends at the back chain word whose address
// is in r11. r11 is not modified.
//
// The _g forms, which return through a blrl at _GLOBAL_OFFSET_TABLE_-4, are not
// provided.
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

DEFINE_ENTRY(_savegpr_14)
  STW 14, -72(11)
DEFINE_ENTRY(_savegpr_15)
  STW 15, -68(11)
DEFINE_ENTRY(_savegpr_16)
  STW 16, -64(11)
DEFINE_ENTRY(_savegpr_17)
  STW 17, -60(11)
DEFINE_ENTRY(_savegpr_18)
  STW 18, -56(11)
DEFINE_ENTRY(_savegpr_19)
  STW 19, -52(11)
DEFINE_ENTRY(_savegpr_20)
  STW 20, -48(11)
DEFINE_ENTRY(_savegpr_21)
  STW 21, -44(11)
DEFINE_ENTRY(_savegpr_22)
  STW 22, -40(11)
DEFINE_ENTRY(_savegpr_23)
  STW 23, -36(11)
DEFINE_ENTRY(_savegpr_24)
  STW 24, -32(11)
DEFINE_ENTRY(_savegpr_25)
  STW 25, -28(11)
DEFINE_ENTRY(_savegpr_26)
  STW 26, -24(11)
DEFINE_ENTRY(_savegpr_27)
  STW 27, -20(11)
DEFINE_ENTRY(_savegpr_28)
  STW 28, -16(11)
DEFINE_ENTRY(_savegpr_29)
  STW 29, -12(11)
DEFINE_ENTRY(_savegpr_30)
  STW 30, -8(11)
DEFINE_ENTRY(_savegpr_31)
  STW 31, -4(11)
  BLR

#endif

NO_EXEC_STACK_DIRECTIVE
