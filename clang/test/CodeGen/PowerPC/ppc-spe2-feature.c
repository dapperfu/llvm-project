// REQUIRES: powerpc-registered-target
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z7 -emit-llvm -o - %s | FileCheck %s --check-prefixes=SPE2,Z7
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +spe2 -emit-llvm -o - %s | FileCheck %s --check-prefix=SPE2
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z7 -target-feature -spe2 -emit-llvm -o - %s | FileCheck %s --check-prefix=SPE1
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z7 -target-feature -spe -emit-llvm -o - %s | FileCheck %s --check-prefix=NOSPE

// The spe2 target feature: the SPE2 instructions of SPE2PIM 3.7.1, which
// include SPE 1.1, so spe2 turns spe on and -spe turns spe2 off. The
// e200z760 has SPE2 (e200z760 RM ch. 6); the e200z759n3 has SPE 1.1 only
// (AN4175 sec. 4). SPE2PIM 2.2.5 names no macro but __SPE__.

#ifndef __SPE__
#define SPE 0
#else
#define SPE __SPE__
#endif

// SPE2: @spe = {{.*}}global i32 1
// SPE1: @spe = {{.*}}global i32 1
// NOSPE: @spe = {{.*}}global i32 0
int spe = SPE;

// Z7: "target-cpu"="e200z7"
// SPE2: "target-features"="{{[^"]*}}+spe{{[,"]}}
// SPE2-SAME: +spe2
// SPE1: "target-features"="{{[^"]*}}+spe{{[,"]}}
// SPE1-SAME: -spe2
// NOSPE: "target-features"="{{[^"]*}}-spe{{[,"]}}
// NOSPE-SAME: -spe2
void f(void) {}
