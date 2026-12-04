// RUN: %clang --target=powerpc-unknown-eabi %s -S -emit-llvm -o - \
// RUN:   | FileCheck %s --check-prefix=NONE
// RUN: %clang --target=powerpc-unknown-eabi %s -S -emit-llvm -G4 -o - \
// RUN:   | FileCheck %s --check-prefix=NONE
// RUN: %clang --target=powerpc-unknown-eabi %s -S -emit-llvm -msdata=none -G4 \
// RUN:   -o - | FileCheck %s --check-prefix=NONE
// RUN: %clang --target=powerpc-unknown-eabi %s -S -emit-llvm -msdata=eabi -o - \
// RUN:   | FileCheck %s --check-prefix=EABI8
// RUN: %clang --target=powerpc-unknown-eabi %s -S -emit-llvm -msdata=eabi -G4 \
// RUN:   -o - | FileCheck %s --check-prefix=EABI4
// RUN: %clang --target=powerpc-unknown-eabi -mcpu=e200z4 -mvle %s -S \
// RUN:   -msdata=eabi -o - | FileCheck %s --check-prefix=VLE

// -msdata=eabi (with -G, default 8) puts small objects in the 32-bit PowerPC
// EABI small data areas, as GCC does; -G alone changes nothing.

int x;
int get(void) { return x; }

// NONE-NOT: SmallDataLimit
// EABI8: !{i32 8, !"SmallDataLimit", i32 8}
// EABI4: !{i32 8, !"SmallDataLimit", i32 4}
// VLE: e_lwz 3, x@sda21(0)
// VLE: .section .sbss,"aw",@nobits
