// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z4 \
// RUN:   -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z3 \
// RUN:   -fsyntax-only -verify -DNO_EFPU2 %s

// The SPE builtins (SPE2PIM 3.7.1, 3.7.2) on 64-bit vectors, which are
// <2 x i32> in IR. Loads and stores take the effective address; predicates
// take the kind first (0 all, 1 any, 2 upper, 3 lower).

typedef int v2i __attribute__((vector_size(8)));

#ifdef NO_EFPU2
v2i efpu2(v2i a, v2i b) {
  return __builtin_spe_evfsmax(a, b); // expected-error {{'__builtin_spe_evfsmax' needs target feature efpu2}}
}
#else

// CHECK-LABEL: @add(
// CHECK: call <2 x i32> @llvm.ppc.spe.evaddw(<2 x i32> %{{.*}}, <2 x i32> %{{.*}})
v2i add(v2i a, v2i b) { return __builtin_spe_evaddw(a, b); }

// CHECK-LABEL: @imm(
// CHECK: call <2 x i32> @llvm.ppc.spe.evaddiw(<2 x i32> %{{.*}}, i32 31)
// CHECK: call <2 x i32> @llvm.ppc.spe.evsubifw(<2 x i32> %{{.*}}, i32 3)
v2i imm(v2i a) {
  return __builtin_spe_evsubifw(__builtin_spe_evaddiw(a, 31), 3);
}

// CHECK-LABEL: @splat(
// CHECK: call <2 x i32> @llvm.ppc.spe.evsplati(i32 -16)
v2i splat(void) { return __builtin_spe_evsplati(-16); }

// CHECK-LABEL: @acc(
// CHECK: call <2 x i32> @llvm.ppc.spe.evmra(
// CHECK: call <2 x i32> @llvm.ppc.spe.evmhessfaaw(
v2i acc(v2i a, v2i b) {
  __builtin_spe_evmra(a);
  return __builtin_spe_evmhessfaaw(a, b);
}

// CHECK-LABEL: @load(
// CHECK: call <2 x i32> @llvm.ppc.spe.evlhhesplat(ptr %{{.*}})
v2i load(const unsigned short *p) { return __builtin_spe_evlhhesplat(p + 3); }

// CHECK-LABEL: @store(
// CHECK: call void @llvm.ppc.spe.evstwhe(<2 x i32> %{{.*}}, ptr %{{.*}})
void store(v2i v, unsigned *p) { __builtin_spe_evstwhe(v, p); }

// CHECK-LABEL: @pred(
// CHECK: call i32 @llvm.ppc.spe.evcmpgts(i32 1, <2 x i32> %{{.*}}, <2 x i32> %{{.*}})
int pred(v2i a, v2i b) { return __builtin_spe_evcmpgts(1, a, b); }

// CHECK-LABEL: @sel(
// CHECK: call <2 x i32> @llvm.ppc.spe.evsel.fsgt(
v2i sel(v2i a, v2i b, v2i c, v2i d) {
  return __builtin_spe_evsel_fsgt(a, b, c, d);
}

// CHECK-LABEL: @bitrev(
// CHECK: call i32 @llvm.ppc.spe.brinc(i32 %{{.*}}, i32 %{{.*}})
unsigned bitrev(unsigned a, unsigned b) { return __builtin_spe_brinc(a, b); }

// CHECK-LABEL: @efpu2(
// CHECK: call <2 x i32> @llvm.ppc.spe.evfsmax(
v2i efpu2(v2i a, v2i b) { return __builtin_spe_evfsmax(a, b); }

#endif
