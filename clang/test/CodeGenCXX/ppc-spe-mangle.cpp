// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +spe -emit-llvm -o - %s | FileCheck %s

// The __ev64_*__ types of SPE2PIM 2.2.1 mangle as the GCC vectors with the
// same elements. SPE2PIM does not cover mangling; this is what NXP GCC 4.9
// emits, __ev64_opaque__ included (as a vector of two int). Pointers keep the
// calling convention out of the test.

// CHECK: define{{.*}} void @_Z2u8PDv8_h(
void u8(__ev64_u8__ *) {}
// CHECK: define{{.*}} void @_Z2s8PDv8_a(
void s8(__ev64_s8__ *) {}
// CHECK: define{{.*}} void @_Z3u16PDv4_t(
void u16(__ev64_u16__ *) {}
// CHECK: define{{.*}} void @_Z3s16PDv4_s(
void s16(__ev64_s16__ *) {}
// CHECK: define{{.*}} void @_Z3u32PDv2_j(
void u32(__ev64_u32__ *) {}
// CHECK: define{{.*}} void @_Z3s32PDv2_i(
void s32(__ev64_s32__ *) {}
// CHECK: define{{.*}} void @_Z3u64PDv1_y(
void u64(__ev64_u64__ *) {}
// CHECK: define{{.*}} void @_Z3s64PDv1_x(
void s64(__ev64_s64__ *) {}
// CHECK: define{{.*}} void @_Z2fsPDv2_f(
void fs(__ev64_fs__ *) {}
// CHECK: define{{.*}} void @_Z6opaquePDv2_i(
void opaque(__ev64_opaque__ *) {}
