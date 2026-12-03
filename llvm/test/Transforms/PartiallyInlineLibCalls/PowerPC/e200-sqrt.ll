; RUN: opt -S -passes=partially-inline-libcalls -mtriple=powerpc-unknown-eabi \
; RUN:   -mcpu=e200z4 < %s | FileCheck %s
; RUN: opt -S -passes=aggressive-instcombine -mtriple=powerpc-unknown-eabi \
; RUN:   -mcpu=e200z4 < %s | FileCheck %s

; With SPE, a sqrt call that may set errno stays a call. Testing the operand
; or the result to pick out the calls that need errno would itself be a
; soft-float library call, and efssqrt returns -0.0, not a NaN, for a negative
; operand (e200z4 RM efssqrt). llvm.sqrt still selects efssqrt.

define float @f(float %x) {
; CHECK-LABEL: @f(
; CHECK-NEXT:    [[R:%.*]] = call float @sqrtf(float [[X:%.*]])
; CHECK-NEXT:    ret float [[R]]
  %r = call float @sqrtf(float %x)
  ret float %r
}

declare float @sqrtf(float)
