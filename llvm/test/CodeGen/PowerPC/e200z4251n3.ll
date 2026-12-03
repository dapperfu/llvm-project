; The e200z4251n3 of the MPC5744P (MPC5744P RM, Rev. 6, ch. 14 and 15): VLE
; only, so VLE code without -mattr=+vle; scalar single-precision EFPU2 in the
; 32-bit GPRs; no SPE vector registers.
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4251n3 < %s | FileCheck %s
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4251n3 -filetype=obj \
; RUN:   < %s | llvm-readelf -S - | FileCheck %s --check-prefix=ELF

; ELF: .text PROGBITS {{.*}} AXV

define i32 @add(i32 %a, i32 %b) {
; CHECK-LABEL: add:
; CHECK:       add 3, 3, 4
; CHECK-NEXT:  se_blr
  %r = add i32 %a, %b
  ret i32 %r
}

define float @fadd(float %a, float %b) {
; CHECK-LABEL: fadd:
; CHECK:       efsadd 3, 3, 4
  %r = fadd float %a, %b
  ret float %r
}

; EFPU2 multiply-add (Table 15-6).
define float @fmuladd(float %a, float %b, float %c) {
; CHECK-LABEL: fmuladd:
; CHECK:       efsmadd 5, 3, 4
; CHECK-NEXT:  mr 3, 5
  %r = call float @llvm.fmuladd.f32(float %a, float %b, float %c)
  ret float %r
}

; No efd*: double precision is soft-float.
define double @dadd(double %a, double %b) {
; CHECK-LABEL: dadd:
; CHECK:       e_bl __adddf3
  %r = fadd double %a, %b
  ret double %r
}

; The 64-bit SPE vector types are not legal: a <2 x i32> is two words in two
; GPRs, with no ev* instructions (-mcpu=e200z4 uses evmergehi/evmergelo).
define <2 x i32> @vadd(<2 x i32> %a, <2 x i32> %b) {
; CHECK-LABEL: vadd:
; CHECK-NOT:   ev
; CHECK:       add 3, 3, 5
; CHECK-NEXT:  add 4, 4, 6
; CHECK-NEXT:  se_blr
  %r = add <2 x i32> %a, %b
  ret <2 x i32> %r
}

; Word loads and stores, not evldd/evstdd.
define void @vcopy(ptr %d, ptr %s) {
; CHECK-LABEL: vcopy:
; CHECK-NOT:   ev
; CHECK-COUNT-2: e_lwz
; CHECK-COUNT-2: e_stw
; CHECK-NOT:   ev
; CHECK:       se_blr
  %v = load <2 x float>, ptr %s
  store <2 x float> %v, ptr %d
  ret void
}

; The enhanced reservations (Table 15-5).
define i8 @cmpxchg8(ptr %p, i8 %old, i8 %new) {
; CHECK-LABEL: cmpxchg8:
; CHECK:       lbarx
; CHECK:       stbcx.
  %pair = cmpxchg ptr %p, i8 %old, i8 %new seq_cst seq_cst
  %r = extractvalue { i8, i1 } %pair, 0
  ret i8 %r
}

declare float @llvm.fmuladd.f32(float, float, float)
