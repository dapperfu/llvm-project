// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +spe -emit-llvm -o - %s | FileCheck %s

// The IR types of the __ev64_*__ types of SPE2PIM 2.2.1: 64-bit vectors, with
// __ev64_u64__ and __ev64_s64__ as <1 x i64> rather than i64, so that the
// backend keeps each value in one 64-bit GPR. Conversions between the types
// change no bits (SPE2PIM 2.2.3.6). Pointers keep the calling convention out
// of the test.

// CHECK-LABEL: define{{.*}} void @to_opaque(
// CHECK: load <8 x i8>, ptr %{{.*}}, align 8
// CHECK: bitcast <8 x i8> %{{.*}} to <2 x i32>
// CHECK: load <8 x i8>, ptr %{{.*}}, align 8
// CHECK: bitcast <8 x i8> %{{.*}} to <2 x i32>
// CHECK: load <4 x i16>, ptr %{{.*}}, align 8
// CHECK: bitcast <4 x i16> %{{.*}} to <2 x i32>
// CHECK: load <4 x i16>, ptr %{{.*}}, align 8
// CHECK: bitcast <4 x i16> %{{.*}} to <2 x i32>
// CHECK: load <2 x i32>, ptr %{{.*}}, align 8
// CHECK: load <2 x i32>, ptr %{{.*}}, align 8
// CHECK: load <1 x i64>, ptr %{{.*}}, align 8
// CHECK: bitcast <1 x i64> %{{.*}} to <2 x i32>
// CHECK: load <1 x i64>, ptr %{{.*}}, align 8
// CHECK: bitcast <1 x i64> %{{.*}} to <2 x i32>
// CHECK: load <2 x float>, ptr %{{.*}}, align 8
// CHECK: bitcast <2 x float> %{{.*}} to <2 x i32>
// CHECK: store <2 x i32> %{{.*}}, ptr %{{.*}}, align 8
void to_opaque(__ev64_opaque__ *o, __ev64_u8__ *u8, __ev64_s8__ *s8,
               __ev64_u16__ *u16, __ev64_s16__ *s16, __ev64_u32__ *u32,
               __ev64_s32__ *s32, __ev64_u64__ *u64, __ev64_s64__ *s64,
               __ev64_fs__ *fs) {
  *o = *u8;
  *o = *s8;
  *o = *u16;
  *o = *s16;
  *o = *u32;
  *o = *s32;
  *o = *u64;
  *o = *s64;
  *o = *fs;
}

// CHECK-LABEL: define{{.*}} void @from_opaque(
// CHECK: [[O:%.*]] = load <2 x i32>, ptr %{{.*}}, align 8
// CHECK: [[F:%.*]] = bitcast <2 x i32> [[O]] to <2 x float>
// CHECK: store <2 x float> [[F]], ptr %{{.*}}, align 8
void from_opaque(__ev64_fs__ *fs, __ev64_opaque__ *o) { *fs = *o; }

// A cast between two typed __ev64_*__ types is a bitcast (SPE2PIM 2.2.3.6).
// CHECK-LABEL: define{{.*}} void @cast(
// CHECK: [[V:%.*]] = load <4 x i16>, ptr %{{.*}}, align 8
// CHECK: [[C:%.*]] = bitcast <4 x i16> [[V]] to <1 x i64>
// CHECK: store <1 x i64> [[C]], ptr %{{.*}}, align 8
void cast(__ev64_u64__ *u64, __ev64_s16__ *s16) {
  *u64 = (__ev64_u64__)*s16;
}

// SPE2PIM 2.2.2.2: members are aligned to 8 bytes.
struct S {
  char c;
  __ev64_fs__ v;
};
// CHECK-LABEL: define{{.*}} void @member(
// CHECK: getelementptr inbounds nuw %struct.S, ptr %{{.*}}, i32 0, i32 1
// CHECK: load <2 x float>, ptr %{{.*}}, align 8
void member(__ev64_fs__ *out, struct S *s) { *out = s->v; }
