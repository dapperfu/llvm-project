// REQUIRES: powerpc-registered-target
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +spe -ffreestanding -O2 -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +spe -ffreestanding -fsyntax-only -Wall -Wextra -Werror %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +spe -target-feature +vle -ffreestanding -fsyntax-only -Wall -Werror %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-feature +spe -ffreestanding -fsyntax-only -Wall -Werror -x c++ -std=c++17 %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -ffreestanding -fsyntax-only -verify=nospe %s

// <spe.h>: the data-manipulation intrinsics (SPE2PIM Rev. 1.0-2, 4.1), the
// SPEFSCR accessors (4.2.2.1) and the library prototypes (4.3.3).

// nospe-error@spe.h:* {{SPE is not enabled}}
#include <spe.h>

#ifdef __SPE__

// SPE2PIM 4.1, Figure 4-1: word 0 is the upper word of the register, which a
// big-endian load fills from the lower address.
// CHECK-LABEL: define{{.*}} i64 @create_u32(
// CHECK: ret i64 4294967298
uint64_t create_u32(void) { return __ev_convert_u64(__ev_create_u32(1, 2)); }

// Figure 4-2: halfwords A to D, then bytes 0 to 7, from the most significant.
// CHECK-LABEL: define{{.*}} i64 @create_u16(
// CHECK: ret i64 281483566841860
uint64_t create_u16(void) {
  return __ev_convert_u64(__ev_create_u16(1, 2, 3, 4));
}
// CHECK-LABEL: define{{.*}} i64 @create_s8(
// CHECK: ret i64 72623859790382856
int64_t create_s8(void) {
  return __ev_convert_s64(__ev_create_s8(1, 2, 3, 4, 5, 6, 7, 8));
}
// CHECK-LABEL: define{{.*}} i64 @create_u8(
// CHECK: ret i64 -1
uint64_t create_u8(void) {
  return __ev_convert_u64(
      __ev_create_u8(255, 255, 255, 255, 255, 255, 255, 255));
}
// CHECK-LABEL: define{{.*}} i64 @create_s16(
// CHECK: ret i64 -281474976710656
int64_t create_s16(void) {
  return __ev_convert_s64(__ev_create_s16(-1, 0, 0, 0));
}
// CHECK-LABEL: define{{.*}} i64 @create_s32(
// CHECK: ret i64 -4294967296
int64_t create_s32(void) { return __ev_convert_s64(__ev_create_s32(-1, 0)); }

// SPE2PIM 4.1.1: 0x3F800000 is 1.0f and 0x40000000 is 2.0f.
// CHECK-LABEL: define{{.*}} i64 @create_fs(
// CHECK: ret i64 4575657222482165760
uint64_t create_fs(void) { return __ev_convert_u64(__ev_create_fs(1.0f, 2.0f)); }

// CHECK-LABEL: define{{.*}} i64 @create_u64(
// CHECK: ret i64 17
uint64_t create_u64(void) { return __ev_convert_u64(__ev_create_u64(17)); }
// CHECK-LABEL: define{{.*}} i64 @create_s64(
// CHECK: ret i64 -23
int64_t create_s64(void) { return __ev_convert_s64(__ev_create_s64(-23)); }

// SPE2PIM 4.1.3: the get intrinsics read the same positions.
// CHECK-LABEL: define{{.*}} i32 @get_upper(
// CHECK: ret i32 1
uint32_t get_upper(void) {
  return __ev_get_upper_u32(__ev_create_u64(0x0000000100000002ULL));
}
// CHECK-LABEL: define{{.*}} i32 @get_lower(
// CHECK: ret i32 -2
int32_t get_lower(void) {
  return __ev_get_lower_s32(__ev_create_u64(0x00000001FFFFFFFEULL));
}
// CHECK-LABEL: define{{.*}} zeroext i16 @get_u16(
// CHECK: ret i16 3
uint16_t get_u16(void) {
  return __ev_get_u16(__ev_create_u64(0x0001000200030004ULL), 2);
}
// CHECK-LABEL: define{{.*}} signext i8 @get_s8(
// CHECK: ret i8 -8
int8_t get_s8(void) {
  return __ev_get_s8(__ev_create_u64(0x01020304050607F8ULL), 7);
}
// CHECK-LABEL: define{{.*}} float @get_lower_fs(
// CHECK: ret float 2.000000e+00
float get_lower_fs(void) {
  return __ev_get_lower_fs(__ev_create_u64(0x3F80000040000000ULL));
}

// A load of an __ev64_u32__ followed by a get reads that word of memory.
// CHECK-LABEL: define{{.*}} i32 @get_from_memory(
// CHECK: [[GEP:%.*]] = getelementptr inbounds nuw i8, ptr %p, i32 4
// CHECK: [[W:%.*]] = load i32, ptr [[GEP]]
// CHECK: ret i32 [[W]]
uint32_t get_from_memory(__ev64_u32__ *p) { return __ev_get_lower_u32(*p); }

// SPE2PIM 4.1.4: set replaces one element.
// CHECK-LABEL: define{{.*}} i64 @set_lower(
// CHECK: ret i64 4294967301
uint64_t set_lower(void) {
  return __ev_convert_u64(__ev_set_lower_u32(__ev_create_u32(1, 2), 5));
}
// CHECK-LABEL: define{{.*}} i64 @set_upper_fs(
// CHECK: ret i64 4575657221408423936
uint64_t set_upper_fs(void) {
  return __ev_convert_u64(__ev_set_upper_fs(__ev_create_u64(0), 1.0f));
}
// CHECK-LABEL: define{{.*}} i64 @set_u16(
// CHECK: ret i64 4294901760
uint64_t set_u16(void) {
  return __ev_convert_u64(__ev_set_u16(__ev_create_u64(0), 0xFFFF, 2));
}
// CHECK-LABEL: define{{.*}} i64 @set_s8(
// CHECK: ret i64 255
uint64_t set_s8(void) {
  return __ev_convert_u64(__ev_set_s8(__ev_create_u64(0), -1, 7));
}

// The "maps to" aliases of SPE2PIM 4.1.
// CHECK-LABEL: define{{.*}} i32 @aliases(
// CHECK: ret i32 3
uint32_t aliases(void) {
  __ev64_opaque__ a = __ev_create_ufix32_u32(1, 2);
  a = __ev_set_lower_sfix32_s32(a, 2);
  return __ev_get_upper_ufix32_u32(a) + __ev_get_sfix32_s32(a, 1);
}

// The intrinsics take any __ev64_*__ type through __ev64_opaque__, and their
// result converts back (SPE2PIM 2.2.3.2).
uint32_t typed(__ev64_u32__ v) {
  __ev64_s16__ h = __ev_set_u32(v, 1, 0);
  return __ev_get_u32(h, 0);
}

// SPE2PIM 4.2.2.1: SPEFSCR is SPR 512, and field bit n (32 to 63) is bit
// 63 - n of the word.
// CHECK-LABEL: define{{.*}} i32 @get_sovh(
// CHECK: [[R:%.*]] = tail call i32 asm sideeffect "mfspr $0, 512", "=r"()
// CHECK: [[S:%.*]] = lshr i32 [[R]], 31
// CHECK: ret i32 [[S]]
uint32_t get_sovh(void) { return __ev_get_spefscr_sovh(); }
// CHECK-LABEL: define{{.*}} i32 @get_finxs(
// CHECK: [[R:%.*]] = tail call i32 asm sideeffect "mfspr $0, 512", "=r"()
// CHECK: [[S:%.*]] = lshr i32 [[R]], 21
// CHECK: and i32 [[S]], 1
uint32_t get_finxs(void) { return __ev_get_spefscr_finxs(); }
// CHECK-LABEL: define{{.*}} i32 @get_fovfe(
// CHECK: lshr i32 %{{.*}}, 2
// CHECK: and i32 %{{.*}}, 1
uint32_t get_fovfe(void) { return __ev_get_spefscr_fovfe(); }
// CHECK-LABEL: define{{.*}} i32 @get_frmc(
// CHECK: [[R:%.*]] = tail call i32 asm sideeffect "mfspr $0, 512", "=r"()
// CHECK: and i32 [[R]], 3
uint32_t get_frmc(void) { return __ev_get_spefscr_frmc(); }

// CHECK-LABEL: define{{.*}} void @clr_sov(
// CHECK: [[R:%.*]] = tail call i32 asm sideeffect "mfspr $0, 512", "=r"()
// CHECK: [[C:%.*]] = and i32 [[R]], -32769
// CHECK: tail call void asm sideeffect "mtspr 512, $0", "r"(i32 [[C]])
void clr_sov(void) { __ev_clr_spefscr_sov(); }
// CHECK-LABEL: define{{.*}} void @clr_sovh(
// CHECK: and i32 %{{.*}}, 2147483647
void clr_sovh(void) { __ev_clr_spefscr_sovh(); }

// CHECK-LABEL: define{{.*}} void @set_frmc(
// CHECK: [[R:%.*]] = tail call i32 asm sideeffect "mfspr $0, 512", "=r"()
// CHECK-DAG: [[K:%.*]] = and i32 [[R]], -4
// CHECK-DAG: [[N:%.*]] = and i32 %rnd, 3
// CHECK: [[V:%.*]] = or {{.*}}i32 {{.*}}
// CHECK: tail call void asm sideeffect "mtspr 512, $0", "r"(i32 [[V]])
void set_frmc(uint32_t rnd) { __ev_set_spefscr_frmc(rnd); }

// SPE2PIM 4.3.3: the library routines are declared.
int64_t parse(const char *s, char **end) {
  return atosfix64(s) + strtoufix32(s, end);
}
// CHECK: declare{{.*}} i64 @atosfix64(ptr
// CHECK: declare{{.*}} i32 @strtoufix32(ptr

#endif
