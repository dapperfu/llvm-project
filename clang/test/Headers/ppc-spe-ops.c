// REQUIRES: powerpc-registered-target
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z4 -ffreestanding -O2 -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z4 -ffreestanding -O2 -S -o - %s | FileCheck --check-prefix=ASM %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z4 -ffreestanding -O0 -S -o /dev/null %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z4 -ffreestanding -fsyntax-only -Wall -Wextra -Werror -x c++ -std=c++17 %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e500 -ffreestanding -fsyntax-only -Wall -Werror -DNO_EFPU2 %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z3 -ffreestanding -emit-llvm -o /dev/null -verify=noefpu2 -DNO_EFPU2 -DUSE_EFPU2 %s

// The operation intrinsics of <spe.h> (SPE2PIM Rev. 1.0-2, 3.7), the
// fixed-point accessors (4.1, 5.2) and the accumulator (4.1.4.2), over the
// __builtin_spe_* builtins.

#include <spe.h>

// SPE2PIM 2.2.4.1: any __ev64_*__ type passes through __ev64_opaque__.
// CHECK-LABEL: define{{.*}} void @add(
// CHECK: [[R:%.*]] = tail call <2 x i32> @llvm.ppc.spe.evaddw(<2 x i32> %{{.*}}, <2 x i32> %{{.*}})
// ASM-LABEL: add:
// ASM: evaddw
void add(__ev64_u32__ *d, __ev64_u8__ *a, __ev64_s16__ *b) {
  *d = __ev_addw(*a, *b);
}

// The 5-bit literals (SPE2PIM 3.8); __ev_subifw takes its literal first
// (p. 3-914).
// CHECK-LABEL: define{{.*}} void @imm(
// CHECK: call <2 x i32> @llvm.ppc.spe.evaddiw(<2 x i32> %{{.*}}, i32 31)
// CHECK: call <2 x i32> @llvm.ppc.spe.evsubifw(<2 x i32> %{{.*}}, i32 3)
// CHECK: call <2 x i32> @llvm.ppc.spe.evsplati(i32 -16)
// ASM-LABEL: imm:
// ASM-DAG: evaddiw {{[0-9]+}}, {{[0-9]+}}, 31
// ASM-DAG: evsubifw {{[0-9]+}}, 3, {{[0-9]+}}
// ASM-DAG: evsplati {{[0-9]+}}, -16
void imm(__ev64_opaque__ *d) {
  d[0] = __ev_subifw(3, __ev_addiw(d[0], 31));
  d[1] = __ev_splati(-16);
}

// D-form loads and stores scale the literal by the access size; X forms take
// a byte offset (SPE2PIM pp. 3-417, 3-418, 3-847).
// CHECK-LABEL: define{{.*}} void @memory(
// CHECK: [[A:%.*]] = getelementptr inbounds nuw i8, ptr %p, i32 24
// CHECK: call <2 x i32> @llvm.ppc.spe.evldd(ptr {{.*}}[[A]])
// CHECK: [[B:%.*]] = getelementptr inbounds i8, ptr %p, i32 %n
// CHECK: call <2 x i32> @llvm.ppc.spe.evldd(ptr {{.*}}[[B]])
// CHECK: [[C:%.*]] = getelementptr inbounds nuw i8, ptr %h, i32 6
// CHECK: call <2 x i32> @llvm.ppc.spe.evlhhesplat(ptr {{.*}}[[C]])
// CHECK: [[D:%.*]] = getelementptr inbounds nuw i8, ptr %w, i32 12
// CHECK: call <2 x i32> @llvm.ppc.spe.evlwhe(ptr {{.*}}[[D]])
// CHECK: [[E:%.*]] = getelementptr inbounds nuw i8, ptr %p, i32 16
// CHECK: call void @llvm.ppc.spe.evstdd(<2 x i32> %{{.*}}, ptr {{.*}}[[E]])
// CHECK: [[F:%.*]] = getelementptr inbounds nuw i8, ptr %w, i32 4
// CHECK: call void @llvm.ppc.spe.evstwwo(<2 x i32> %{{.*}}, ptr {{.*}}[[F]])
// ASM-LABEL: memory:
// ASM-DAG: evldd {{[0-9]+}}, 24({{[0-9]+}})
// ASM-DAG: evlddx {{[0-9]+}}, {{[0-9]+}}, {{[0-9]+}}
// ASM-DAG: evlhhesplat {{[0-9]+}}, 6({{[0-9]+}})
// ASM-DAG: evlwhe {{[0-9]+}}, 12({{[0-9]+}})
// ASM-DAG: evstdd {{[0-9]+}}, 16({{[0-9]+}})
// ASM-DAG: evstwwo {{[0-9]+}}, 4({{[0-9]+}})
// ASM: blr
void memory(__ev64_u32__ *p, int32_t n, uint16_t *h, uint32_t *w) {
  __ev64_opaque__ a = __ev_ldd(p, 3);
  __ev64_opaque__ b = __ev_lddx(p, n);
  __ev64_opaque__ c = __ev_lhhesplat(h, 3);
  __ev64_opaque__ d = __ev_lwhe(w, 3);
  __ev_stdd(__ev_and(a, b), p, 2);
  __ev_stwwo(__ev_or(c, d), w, 1);
}

// SPE2PIM 2.2.4.2: the predicate forms and select.
// CHECK-LABEL: define{{.*}} i32 @predicates(
// CHECK: call i32 @llvm.ppc.spe.evcmpgts(i32 0,
// CHECK: call i32 @llvm.ppc.spe.evcmpgts(i32 1,
// CHECK: call i32 @llvm.ppc.spe.evcmpltu(i32 2,
// CHECK: call i32 @llvm.ppc.spe.evfststeq(i32 3,
int predicates(__ev64_s32__ a, __ev64_s32__ b) {
  return __ev_all_gts(a, b) + __ev_any_gts(a, b) + __ev_upper_ltu(a, b) +
         __ev_lower_fs_tst_eq(a, b);
}
// CHECK-LABEL: define{{.*}} void @select(
// CHECK: call <2 x i32> @llvm.ppc.spe.evsel.lts(
// CHECK: call <2 x i32> @llvm.ppc.spe.evsel.fsgt(
// ASM-LABEL: select:
// ASM: evcmplts [[CR:[0-9]+]],
// ASM: evsel {{[0-9]+}}, {{[0-9]+}}, {{[0-9]+}}, [[CR]]
void select(__ev64_opaque__ *d) {
  d[0] = __ev_select_lts(d[0], d[1], d[2], d[3]);
  d[1] = __ev_select_fs_gt(d[0], d[1], d[2], d[3]);
}

// CHECK-LABEL: define{{.*}} i32 @bit_reverse(
// CHECK: call i32 @llvm.ppc.spe.brinc(
uint32_t bit_reverse(uint32_t a, uint32_t b) { return __brinc(a, b); }

// SPE2PIM 4.1 and 5.2.1: the fixed-point accessors convert like __ev_fsctsf
// and __ev_fscfsf. 0.5f is 0x3F000000 and -0.125f is 0xBE000000.
// CHECK-LABEL: define{{.*}} void @fixed(
// CHECK: call <2 x i32> @llvm.ppc.spe.evfsctsf(<2 x i32> <i32 1056964608, i32 -1107296256>)
// CHECK: call <2 x i32> @llvm.ppc.spe.evfsctuf(
// CHECK: call <2 x i32> @llvm.ppc.spe.evfscfsf(
// CHECK: [[V:%.*]] = bitcast <2 x i32> %{{.*}} to <2 x float>
// CHECK: extractelement <2 x float> [[V]], i64 0
// ASM-LABEL: fixed:
// ASM: evfsctsf
// ASM: evfscfsf
void fixed(__ev64_s32__ *s, __ev64_u32__ *u, float *f) {
  *s = __ev_create_sfix32_fs(0.5f, -0.125f);
  *u = __ev_set_upper_ufix32_fs(*u, 1.5f);
  *f = __ev_get_upper_sfix32_fs(*s);
}

// SPE2PIM 4.1.4.2: evmra sets the accumulator, which the multiply-accumulate
// intrinsics then read.
// CHECK-LABEL: define{{.*}} void @accumulate(
// CHECK: call <2 x i32> @llvm.ppc.spe.evmra(
// CHECK: call <2 x i32> @llvm.ppc.spe.evmhessfaaw(
// ASM-LABEL: accumulate:
// ASM: evmra
// ASM: evmhessfaaw
void accumulate(__ev64_opaque__ *d) {
  __ev_set_acc_u64(0);
  d[0] = __ev_mhessfaaw(d[0], d[1]);
}

// The 3.8 aliases and compositions: __ev_mwhgsmfaa is __ev_mwhsmf, then
// __ev_mwsmiaa by {1, 1} (SPE2PIM p. 3-1039).
// CHECK-LABEL: define{{.*}} void @composed(
// CHECK: [[M:%.*]] = {{.*}}call <2 x i32> @llvm.ppc.spe.evmwhsmf(
// CHECK: call <2 x i32> @llvm.ppc.spe.evmwsmiaa(<2 x i32> [[M]], <2 x i32> splat (i32 1))
// CHECK: call <2 x i32> @llvm.ppc.spe.evaddsmiaaw(
void composed(__ev64_opaque__ *d) {
  d[0] = __ev_mwhgsmfaa(d[0], d[1]);
  d[1] = __ev_addsmfaaw(d[1]);
}

#ifndef NO_EFPU2
// CHECK-LABEL: define{{.*}} void @efpu2(
// CHECK: call <2 x i32> @llvm.ppc.spe.evfsmax(
void efpu2(__ev64_fs__ *d) { d[0] = __ev_fsmax(d[0], d[1]); }
#endif

#ifdef USE_EFPU2
// The EFPU2 operations need efpu2, which e200z3 does not have.
void no_efpu2(__ev64_fs__ *d) {
  d[0] = __ev_fsmax(d[0], d[1]); // noefpu2-error {{always_inline function '__ev_fsmax' requires target feature 'efpu2', but would be inlined into function 'no_efpu2' that is compiled without support for 'efpu2'}}
}
#endif
