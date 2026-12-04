// RUN: %clang -### --target=powerpc-unknown-eabi -msdata=eabi -c %s 2>&1 \
// RUN:   | FileCheck %s --check-prefix=EABI8
// RUN: %clang -### --target=powerpc-unknown-eabi -msdata=eabi -G 16 -c %s 2>&1 \
// RUN:   | FileCheck %s --check-prefix=EABI16
// RUN: %clang -### --target=powerpc-unknown-eabi -G 16 -c %s 2>&1 \
// RUN:   | FileCheck %s --check-prefix=NONE
// RUN: %clang -### --target=powerpc-unknown-eabi -msdata=eabi -msdata=none \
// RUN:   -c %s 2>&1 | FileCheck %s --check-prefix=NONE
// RUN: not %clang -### --target=powerpc-unknown-eabi -msdata=sysv -c %s 2>&1 \
// RUN:   | FileCheck %s --check-prefix=SYSV
// RUN: not %clang -### --target=powerpc64-unknown-linux-gnu -msdata=eabi -c %s \
// RUN:   2>&1 | FileCheck %s --check-prefix=PPC64

// EABI8: "-msmall-data-limit" "8"
// EABI16: "-msmall-data-limit" "16"
// NONE-NOT: "-msmall-data-limit"
// NONE-NOT: error:
// SYSV: error: unsupported argument 'sysv' to option '-msdata='
// PPC64: error: unsupported option '-msdata=' for target 'powerpc64-unknown-linux-gnu'
