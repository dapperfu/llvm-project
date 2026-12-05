/// Integer types of the PowerPC embedded ABI: Power Architecture 32-bit ABI
/// Supplement 1.0 Embedded, 6.1.3, "Types Defined In Standard Header". NXP
/// GCC 4.9.4 (powerpc-eabivle) defines the same types.

// RUN: %clang_cc1 -E -dM -ffreestanding -triple=powerpc-unknown-eabi \
// RUN:   < /dev/null | FileCheck %s -match-full-lines --check-prefix=EABI
// RUN: %clang_cc1 -E -dM -ffreestanding -triple=powerpcle-unknown-eabi \
// RUN:   < /dev/null | FileCheck %s -match-full-lines --check-prefix=EABI
// RUN: %clang_cc1 -E -dM -ffreestanding -triple=powerpc-unknown-eabi \
// RUN:   -target-cpu e200z4251n3 < /dev/null | \
// RUN:   FileCheck %s -match-full-lines --check-prefix=EABI

/// Other 32-bit PowerPC targets keep their types.
// RUN: %clang_cc1 -E -dM -ffreestanding -triple=powerpc-unknown-linux-gnu \
// RUN:   < /dev/null | FileCheck %s -match-full-lines --check-prefix=LINUX
// RUN: %clang_cc1 -E -dM -ffreestanding -triple=powerpc-unknown-elf \
// RUN:   < /dev/null | FileCheck %s -match-full-lines --check-prefix=ELF

// EABI: #define __CHAR32_TYPE__ long unsigned int
// EABI: #define __INT32_C(c) c##L
// EABI: #define __INT32_C_SUFFIX__ L
// EABI: #define __INT32_FMTd__ "ld"
// EABI: #define __INT32_MAX__ 2147483647L
// EABI: #define __INT32_TYPE__ long int
// EABI: #define __INTPTR_MAX__ 2147483647
// EABI: #define __INTPTR_TYPE__ int
// EABI: #define __INT_FAST16_MAX__ 2147483647
// EABI: #define __INT_FAST16_TYPE__ int
// EABI: #define __INT_FAST32_TYPE__ int
// EABI: #define __INT_FAST64_TYPE__ long long int
// EABI: #define __INT_FAST8_MAX__ 2147483647
// EABI: #define __INT_FAST8_TYPE__ int
// EABI: #define __INT_LEAST16_TYPE__ short
// EABI: #define __INT_LEAST32_MAX__ 2147483647L
// EABI: #define __INT_LEAST32_TYPE__ long int
// EABI: #define __INT_LEAST8_TYPE__ signed char
// EABI: #define __PTRDIFF_TYPE__ int
// EABI: #define __SIZE_MAX__ 4294967295U
// EABI: #define __SIZE_TYPE__ unsigned int
// EABI: #define __UINT32_C(c) c##UL
// EABI: #define __UINT32_MAX__ 4294967295UL
// EABI: #define __UINT32_TYPE__ long unsigned int
// EABI: #define __UINTPTR_TYPE__ unsigned int
// EABI: #define __UINT_FAST16_TYPE__ unsigned int
// EABI: #define __UINT_FAST32_TYPE__ unsigned int
// EABI: #define __UINT_FAST8_TYPE__ unsigned int
// EABI: #define __UINT_LEAST32_TYPE__ long unsigned int
// EABI: #define __WCHAR_MAX__ 2147483647L
// EABI: #define __WCHAR_TYPE__ long int
// EABI: #define __WINT_TYPE__ unsigned int
// EABI: #define __WINT_UNSIGNED__ 1

// LINUX: #define __INT32_TYPE__ int
// LINUX: #define __INT_FAST8_TYPE__ signed char
// LINUX: #define __SIZE_TYPE__ unsigned int
// LINUX: #define __WCHAR_TYPE__ int

// ELF: #define __INT32_TYPE__ int
// ELF: #define __INT_FAST8_TYPE__ signed char
// ELF: #define __SIZE_TYPE__ long unsigned int
// ELF: #define __WCHAR_TYPE__ int
