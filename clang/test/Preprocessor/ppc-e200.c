/// Predefined macros for e200 cores and PowerPC Variable-Length Encoding (VLE).
/// The macro names follow NXP GCC 4.9.4 for compatibility.

// RUN: %clang_cc1 -E -dM -ffreestanding -triple=powerpc-unknown-eabi \
// RUN:   -target-cpu e200z1 < /dev/null | \
// RUN:   FileCheck %s -match-full-lines --check-prefixes=SOFT,E200,Z1 \
// RUN:     --implicit-check-not=__SPE__ --implicit-check-not=VLE__
// RUN: %clang_cc1 -E -dM -ffreestanding -triple=powerpc-unknown-eabi \
// RUN:   -target-cpu e200z3 < /dev/null | \
// RUN:   FileCheck %s -match-full-lines --check-prefixes=E200,Z3,SPE \
// RUN:     --implicit-check-not=_SOFT_FLOAT --implicit-check-not=VLE__
// RUN: %clang_cc1 -E -dM -ffreestanding -triple=powerpc-unknown-eabi \
// RUN:   -target-cpu e200z4 < /dev/null | \
// RUN:   FileCheck %s -match-full-lines --check-prefixes=E200,Z4,SPE \
// RUN:     --implicit-check-not=_SOFT_FLOAT --implicit-check-not=VLE__
/// The e200z4251n3 of the MPC5744P is VLE only and has scalar embedded floating
/// point without the SPE APU (MPC5744P RM, Rev. 6, 14.2 and 14.3). NXP GCC
/// builds for it with -mcpu=e200z4 -mvle.
// RUN: %clang_cc1 -E -dM -ffreestanding -triple=powerpc-unknown-eabi \
// RUN:   -target-cpu e200z4251n3 < /dev/null | \
// RUN:   FileCheck %s -match-full-lines --check-prefixes=E200,Z4,VLE \
// RUN:     --implicit-check-not=_SOFT_FLOAT --implicit-check-not=__SPE__ \
// RUN:     --implicit-check-not=__PPCE200Z4251N3__
// RUN: %clang_cc1 -E -dM -ffreestanding -triple=powerpc-unknown-eabi \
// RUN:   -target-cpu e200z6 < /dev/null | \
// RUN:   FileCheck %s -match-full-lines --check-prefixes=E200,Z6,SPE \
// RUN:     --implicit-check-not=_SOFT_FLOAT --implicit-check-not=VLE__
// RUN: %clang_cc1 -E -dM -ffreestanding -triple=powerpc-unknown-eabi \
// RUN:   -target-cpu e200z7 < /dev/null | \
// RUN:   FileCheck %s -match-full-lines --check-prefixes=E200,Z7,SPE \
// RUN:     --implicit-check-not=_SOFT_FLOAT --implicit-check-not=VLE__
// RUN: %clang_cc1 -E -dM -ffreestanding -triple=powerpc-unknown-eabi \
// RUN:   -target-cpu e200z4 -target-feature +vle < /dev/null | \
// RUN:   FileCheck %s -match-full-lines --check-prefixes=E200,Z4,VLE,SPE \
// RUN:     --implicit-check-not=_SOFT_FLOAT

/// e200z1 has no floating-point unit (e200z1 RM, Table 3-1).
// SOFT: #define _SOFT_DOUBLE 1
// SOFT: #define _SOFT_FLOAT 1
// E200: #define __NO_FPRS__ 1
/// The cores implement msync but not lwsync (e.g. e200z4 RM 3.6).
// E200: #define __NO_LWSYNC__ 1
// Z1: #define __PPCE200Z1__ 1
// Z3: #define __PPCE200Z3__ 1
// Z4: #define __PPCE200Z4__ 1
// Z6: #define __PPCE200Z6__ 1
// Z7: #define __PPCE200Z7__ 1
// VLE: #define __PPCVLE__ 1
// SPE: #define __SPE__ 1
// VLE: #define __VLE__ 1
