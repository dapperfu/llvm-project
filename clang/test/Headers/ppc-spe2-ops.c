// REQUIRES: powerpc-registered-target
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z7 -ffreestanding -O2 -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z7 -ffreestanding -O2 -S -o - %s | FileCheck --check-prefix=ASM %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z7 -ffreestanding -O0 -S -o /dev/null %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z7 -ffreestanding -fsyntax-only -Wall -Wextra -Werror -x c++ -std=c++17 %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z4 -ffreestanding -fsyntax-only -verify=macro -DNO_SPE2 -DNO_SPE2_MACRO %s
// RUN: %clang_cc1 -triple powerpc-unknown-eabi -target-cpu e200z4 -ffreestanding -emit-llvm -o /dev/null -verify=func -DNO_SPE2 -DNO_SPE2_FUNC %s

// The SPE2 intrinsics of <spe.h> (SPE2PIM Rev. 1.0-2, 3.7.1) over the SPE2
// __builtin_spe_* builtins.

#include <spe.h>

#ifndef NO_SPE2
// CHECK-LABEL: define{{.*}} void @ops(
// CHECK: call <2 x i32> @llvm.ppc.spe.evabsb(
// CHECK: call <2 x i32> @llvm.ppc.spe.circinc(
// CHECK: call <2 x i32> @llvm.ppc.spe.evmar()
// CHECK: call <2 x i32> @llvm.ppc.spe.evrndw(
// CHECK: call <2 x i32> @llvm.ppc.spe.evseteqb.rc(
// ASM-LABEL: ops:
// ASM-DAG: evabsb
// ASM-DAG: circinc
// ASM-DAG: evmar
// ASM-DAG: evrndw
// ASM-DAG: evseteqb.
// ASM: blr
void ops(__ev64_opaque__ *d) {
  d[0] = __ev_absb(d[0]);
  d[1] = __ev_circinc(d[1], d[2]);
  d[2] = __ev_mar();
  // __ev_rndwh is evrndw (SPE2PIM p. 3-743).
  d[3] = __ev_rndwh(d[3]);
  // The record form (p. 3-787).
  d[4] = __ev_seteqb_rc(d[4], d[5]);
}

// "d=a": rD is also parameter a (SPE2PIM p. 3-134, p. 3-403).
// CHECK-LABEL: define{{.*}} void @tied(
// CHECK: call <2 x i32> @llvm.ppc.spe.evdotp4hgasmfaa3(<2 x i32> [[A:%.*]], <2 x i32> {{%.*}}, <2 x i32> {{%.*}})
// CHECK: call <2 x i32> @llvm.ppc.spe.evinsb(<2 x i32> {{%.*}}, <2 x i32> {{%.*}}, i32 3, i32 5)
// ASM-LABEL: tied:
// ASM: evdotp4hgasmfaa3
// ASM: evinsb {{[0-9]+}}, {{[0-9]+}}, 5, 3
void tied(__ev64_opaque__ *d) {
  d[0] = __ev_dotp4hgasmfaa3(d[0], d[1], d[2]);
  // Byte 3 of d[2] into byte 5 of d[1]; the instruction is evinsb d,b,s,c.
  d[1] = __ev_insb(d[1], d[2], 3, 5);
}

// The literals (SPE2PIM pp. 3-53, 3-821, 3-912, 3-955, 3-956).
// CHECK-LABEL: define{{.*}} void @literals(
// CHECK: call <2 x i32> @llvm.ppc.spe.evaddib(<2 x i32> {{%.*}}, i32 31)
// CHECK: call <2 x i32> @llvm.ppc.spe.evsplatib(i32 -16)
// CHECK: call <2 x i32> @llvm.ppc.spe.evsubifb(<2 x i32> {{%.*}}, i32 7)
// CHECK: call <2 x i32> @llvm.ppc.spe.evxtrb(<2 x i32> {{%.*}}, i32 1, i32 6)
// CHECK: call <2 x i32> @llvm.ppc.spe.evxtrd(<2 x i32> {{%.*}}, <2 x i32> {{%.*}}, i32 7)
void literals(__ev64_opaque__ *d) {
  d[0] = __ev_addib(d[0], 31);
  d[1] = __ev_splatib(-16);
  d[2] = __ev_subifb(7, d[2]);
  d[3] = __ev_xtrb(d[3], 1, 6);
  d[4] = __ev_xtrd(d[4], d[5], 7);
}

// D-form byte loads and stores scale the literal by the access size; the X
// forms take a byte offset (SPE2PIM pp. 3-413, 3-415, 3-416, 3-845).
// CHECK-LABEL: define{{.*}} void @memory(
// CHECK: [[A:%.*]] = getelementptr inbounds nuw i8, ptr %p, i32 24
// CHECK: call <2 x i32> @llvm.ppc.spe.evldb(ptr {{.*}}[[A]])
// CHECK: [[B:%.*]] = getelementptr inbounds i8, ptr %p, i32 %n
// CHECK: call <2 x i32> @llvm.ppc.spe.evldb(ptr {{.*}}[[B]])
// CHECK: [[C:%.*]] = getelementptr inbounds nuw i8, ptr %b, i32 5
// CHECK: call <2 x i32> @llvm.ppc.spe.evlbbsplatb(ptr {{.*}}[[C]])
// CHECK: [[D:%.*]] = getelementptr inbounds nuw i8, ptr %p, i32 16
// CHECK: call void @llvm.ppc.spe.evstdb(<2 x i32> %{{.*}}, ptr {{.*}}[[D]])
// ASM-LABEL: memory:
// ASM-DAG: evldb {{[0-9]+}}, 24({{[0-9]+}})
// ASM-DAG: evldbx {{[0-9]+}}, {{[0-9]+}}, {{[0-9]+}}
// ASM-DAG: evlbbsplatb {{[0-9]+}}, 5({{[0-9]+}})
// ASM-DAG: evstdb {{[0-9]+}}, 16({{[0-9]+}})
void memory(__ev64_opaque__ *p, int32_t n, uint8_t *b) {
  __ev64_opaque__ x = __ev_ldb(p, 3);
  __ev64_opaque__ y = __ev_ldbx(p, n);
  __ev64_opaque__ z = __ev_lbbsplatb(b, 5);
  __ev_stdb(__ev_and(__ev_or(x, y), z), p, 2);
}

// The update forms store the new address back to the pointer (SPE2PIM
// 3.2.2, pp. 3-417, 3-847).
// CHECK-LABEL: define{{.*}} ptr @update(
// CHECK: call { <2 x i32>, ptr } @llvm.ppc.spe.evlddu(ptr %p, i32 2)
// CHECK: call ptr @llvm.ppc.spe.evstddu(<2 x i32> {{%.*}}, ptr {{%.*}}, i32 1)
// ASM-LABEL: update:
// ASM: evlddu {{[0-9]+}}, 16(3)
// ASM: evstddu {{[0-9]+}}, 8(3)
__ev64_opaque__ *update(__ev64_opaque__ *p) {
  __ev64_opaque__ v = __ev_lddu(p, 2);
  __ev_stddu(v, p, 1);
  return p;
}

// The modify forms in linear mode (SPE2PIM 3.2.3.1, pp. 3-448, 3-862): rA is
// {0, p}, EA = p + b, then p = p + b.
// CHECK-LABEL: define{{.*}} ptr @modify(
// CHECK: [[P:%.*]] = ptrtoint ptr %w to i32
// CHECK: [[RA:%.*]] = insertelement <2 x i32> <i32 0, i32 poison>, i32 [[P]], i64 1
// CHECK: call { <2 x i32>, <2 x i32> } @llvm.ppc.spe.evlwhemx(<2 x i32> [[RA]], i32 %n)
// CHECK: [[RA2:%.*]] = {{.*}}call <2 x i32> @llvm.ppc.spe.evstwhemx(
// CHECK: [[W:%.*]] = extractelement <2 x i32> [[RA2]], i64 1
// CHECK: inttoptr i32 [[W]] to ptr
// ASM-LABEL: modify:
// ASM: evlwhemx {{[0-9]+}}, 3, 4
// ASM: evstwhemx {{[0-9]+}}, 3, 4
uint32_t *modify(uint32_t *w, int32_t n) {
  __ev64_opaque__ v = __ev_lwhemx(w, n);
  __ev_stwhemx(v, w, n);
  return w;
}
#endif

// The SPE2 operations need spe2, which e200z4 does not have: the functions
// carry the feature, and the macros' builtins check it.
#ifdef NO_SPE2_FUNC
void no_spe2(__ev64_opaque__ *d) {
  d[0] = __ev_absb(d[0]); // func-error {{always_inline function '__ev_absb' requires target feature 'spe2', but would be inlined into function 'no_spe2' that is compiled without support for 'spe2'}}
}
#endif
#ifdef NO_SPE2_MACRO
void no_spe2(__ev64_opaque__ *d) {
  d[0] = __ev_splatib(1); // macro-error {{'__builtin_spe_evsplatib' needs target feature spe2}}
}
#endif
