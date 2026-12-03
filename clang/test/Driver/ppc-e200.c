/// e200 cores and the PowerPC Variable-Length Encoding (VLE) option.

// RUN: %clang -### -c --target=powerpc-unknown-eabi %s -mcpu=e200z1 2>&1 | \
// RUN:   FileCheck %s --check-prefixes=Z1,SOFT
// RUN: %clang -### -c --target=powerpc-unknown-eabi %s -mcpu=e200z3 2>&1 | \
// RUN:   FileCheck %s --check-prefixes=Z3,HARD
// RUN: %clang -### -c --target=powerpc-unknown-eabi %s -mcpu=e200z4 2>&1 | \
// RUN:   FileCheck %s --check-prefixes=Z4,HARD
// RUN: %clang -### -c --target=powerpc-unknown-eabi %s -mcpu=e200z4251n3 \
// RUN:   2>&1 | FileCheck %s --check-prefixes=Z4251N3,HARD
// RUN: %clang -### -c --target=powerpc-unknown-eabi %s -mcpu=e200z6 2>&1 | \
// RUN:   FileCheck %s --check-prefixes=Z6,HARD
// RUN: %clang -### -c --target=powerpc-unknown-eabi %s -mcpu=e200z7 2>&1 | \
// RUN:   FileCheck %s --check-prefixes=Z7,HARD

// Z1: "-target-cpu" "e200z1"
// Z3: "-target-cpu" "e200z3"
// Z4: "-target-cpu" "e200z4"
// Z4251N3: "-target-cpu" "e200z4251n3"
// Z6: "-target-cpu" "e200z6"
// Z7: "-target-cpu" "e200z7"

/// e200z1 has no floating-point unit (e200z1 RM, Table 3-1), so it defaults to
/// soft-float. The other cores do floating point in GPRs through the embedded
/// floating-point APU.
// SOFT: "-target-feature" "-hard-float"
// SOFT-SAME: "-msoft-float" "-mfloat-abi" "soft"
// HARD: "-mfloat-abi" "hard"

/// An explicit float ABI still wins.
// RUN: %clang -### -c --target=powerpc-unknown-eabi %s -mcpu=e200z4 \
// RUN:   -msoft-float 2>&1 | FileCheck %s --check-prefix=SOFT

// RUN: %clang -### -c --target=powerpc-unknown-eabi %s -mcpu=e200z4 -mvle \
// RUN:   2>&1 | FileCheck %s --check-prefix=VLE
// RUN: %clang -### -c --target=powerpc-unknown-eabi %s -mcpu=e200z4 -mvle \
// RUN:   -mno-vle 2>&1 | FileCheck %s --check-prefix=NOVLE
// VLE: "-target-feature" "+vle"
// NOVLE: "-target-feature" "-vle"

// The PowerPC EABI targets link with ld.lld and compiler-rt, so no GNU
// toolchain is needed.
// RUN: %clang -### --target=powerpc-unknown-eabi -mcpu=e200z4 -mvle %s \
// RUN:   --sysroot= 2>&1 | FileCheck %s --check-prefix=LINK
// LINK-NOT: "-fno-integrated-as"
// LINK: "{{[^"]*}}ld.lld{{(\.exe)?}}" "-Bstatic" "-m" "elf32ppc"
// LINK-SAME: "{{[^"]*}}libclang_rt.builtins.a"
// LINK-NOT: libgcc
