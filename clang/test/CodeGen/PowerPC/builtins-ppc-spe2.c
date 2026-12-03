// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z7 \
// RUN:   -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z4 \
// RUN:   -fsyntax-only -verify -DNO_SPE2 %s

// The SPE2 builtins (SPE2PIM 3.7.1). Arguments follow the SPE2PIM prototype
// order, with literals as immediates. The update forms take the address of
// the pointer and store the new effective address there; the modify forms
// take the address of the 64-bit control word and update it in place.

typedef int v2i __attribute__((vector_size(8)));

#ifdef NO_SPE2
v2i add(v2i a, v2i b) {
  return __builtin_spe_evaddb(a, b); // expected-error {{'__builtin_spe_evaddb' needs target feature spe2}}
}
#else

// CHECK-LABEL: @ops(
// CHECK: call <2 x i32> @llvm.ppc.spe.evaddb(<2 x i32> %{{.*}}, <2 x i32> %{{.*}})
// CHECK: call <2 x i32> @llvm.ppc.spe.evabsb(<2 x i32> %{{.*}})
// CHECK: call <2 x i32> @llvm.ppc.spe.evseteqb.rc(<2 x i32> %{{.*}}, <2 x i32> %{{.*}})
v2i ops(v2i a, v2i b) {
  return __builtin_spe_evseteqb_rc(
      __builtin_spe_evaddb(a, b), __builtin_spe_evabsb(a));
}

// CHECK-LABEL: @imm(
// CHECK: call <2 x i32> @llvm.ppc.spe.evaddib(<2 x i32> %{{.*}}, i32 31)
// CHECK: call <2 x i32> @llvm.ppc.spe.evsubifb(<2 x i32> %{{.*}}, i32 2)
// CHECK: call <2 x i32> @llvm.ppc.spe.evrlbi(<2 x i32> %{{.*}}, i32 7)
// CHECK: call <2 x i32> @llvm.ppc.spe.evsplatib(i32 -16)
v2i imm(v2i a) {
  v2i r = __builtin_spe_evsubifb(__builtin_spe_evaddib(a, 31), 2);
  return __builtin_spe_evrlbi(r, 7) + __builtin_spe_evsplatib(-16);
}

// evinsb(a, b, c, s): byte c of b into byte s of a; evxtrb(a, b, c): byte c
// of a into byte b; evxtrd(a, b, c): offset c, 1-7.
// CHECK-LABEL: @bytes(
// CHECK: call <2 x i32> @llvm.ppc.spe.evinsb(<2 x i32> %{{.*}}, <2 x i32> %{{.*}}, i32 1, i32 6)
// CHECK: call <2 x i32> @llvm.ppc.spe.evxtrb(<2 x i32> %{{.*}}, i32 2, i32 5)
// CHECK: call <2 x i32> @llvm.ppc.spe.evxtrd(<2 x i32> %{{.*}}, <2 x i32> %{{.*}}, i32 7)
v2i bytes(v2i a, v2i b) {
  v2i r = __builtin_spe_evinsb(a, b, 1, 6);
  r = __builtin_spe_evxtrb(r, 2, 5);
  return __builtin_spe_evxtrd(r, b, 7);
}

// CHECK-LABEL: @acc(
// CHECK: call <2 x i32> @llvm.ppc.spe.evdotp4hgasmfaa3(<2 x i32> %{{.*}}, <2 x i32> %{{.*}}, <2 x i32> %{{.*}})
// CHECK: call <2 x i32> @llvm.ppc.spe.evmar()
v2i acc(v2i a, v2i b, v2i c) {
  __builtin_spe_evdotp4hgasmfaa3(a, b, c);
  return __builtin_spe_evmar();
}

// CHECK-LABEL: @ld(
// CHECK: call <2 x i32> @llvm.ppc.spe.evlbbsplatb(ptr %{{.*}})
// CHECK: call void @llvm.ppc.spe.evstdb(<2 x i32> %{{.*}}, ptr %{{.*}})
// CHECK: call <2 x i32> @llvm.ppc.spe.evlvsl(<2 x i32> %{{.*}}, <2 x i32> %{{.*}})
v2i ld(const unsigned char *p, v2i *q, v2i a, v2i b) {
  __builtin_spe_evstdb(__builtin_spe_evlbbsplatb(p + 3), q);
  return __builtin_spe_evlvsl(a, b);
}

// CHECK-LABEL: @ldu(
// CHECK: [[PP:%.*]] = load ptr, ptr %pp.addr
// CHECK: [[P:%.*]] = load ptr, ptr [[PP]], align 4
// CHECK: [[R:%.*]] = call { <2 x i32>, ptr } @llvm.ppc.spe.evlddu(ptr [[P]], i32 3)
// CHECK: [[NEW:%.*]] = extractvalue { <2 x i32>, ptr } [[R]], 1
// CHECK: store ptr [[NEW]], ptr [[PP]], align 4
// CHECK: extractvalue { <2 x i32>, ptr } [[R]], 0
v2i ldu(const v2i **pp) { return __builtin_spe_evlddu(pp, 3); }

// CHECK-LABEL: @stu(
// CHECK: [[PP:%.*]] = load ptr, ptr %pp.addr
// CHECK: [[P:%.*]] = load ptr, ptr [[PP]], align 4
// CHECK: [[NEW:%.*]] = call ptr @llvm.ppc.spe.evstddu(<2 x i32> %{{.*}}, ptr [[P]], i32 31)
// CHECK: store ptr [[NEW]], ptr [[PP]], align 4
void stu(v2i v, v2i **pp) { __builtin_spe_evstddu(v, pp, 31); }

// CHECK-LABEL: @ldmx(
// CHECK: [[PA:%.*]] = load ptr, ptr %pa.addr
// CHECK: [[A:%.*]] = load <2 x i32>, ptr [[PA]], align 8
// CHECK: [[R:%.*]] = call { <2 x i32>, <2 x i32> } @llvm.ppc.spe.evlddmx(<2 x i32> [[A]], i32 %{{.*}})
// CHECK: [[NEW:%.*]] = extractvalue { <2 x i32>, <2 x i32> } [[R]], 1
// CHECK: store <2 x i32> [[NEW]], ptr [[PA]], align 8
// CHECK: extractvalue { <2 x i32>, <2 x i32> } [[R]], 0
v2i ldmx(v2i *pa, int b) { return __builtin_spe_evlddmx(pa, b); }

// CHECK-LABEL: @stmx(
// CHECK: [[PA:%.*]] = load ptr, ptr %pa.addr
// CHECK: [[A:%.*]] = load <2 x i32>, ptr [[PA]], align 8
// CHECK: [[NEW:%.*]] = call <2 x i32> @llvm.ppc.spe.evstddmx(<2 x i32> %{{.*}}, <2 x i32> [[A]], i32 %{{.*}})
// CHECK: store <2 x i32> [[NEW]], ptr [[PA]], align 8
void stmx(v2i v, v2i *pa, int b) { __builtin_spe_evstddmx(v, pa, b); }

#endif
