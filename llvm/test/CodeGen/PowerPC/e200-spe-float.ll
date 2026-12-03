; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z3 < %s \
; RUN:   | FileCheck %s --check-prefixes=CHECK,SINGLE
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 < %s \
; RUN:   | FileCheck %s --check-prefixes=CHECK,SINGLE
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z6 < %s \
; RUN:   | FileCheck %s --check-prefixes=CHECK,SINGLE
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z7 < %s \
; RUN:   | FileCheck %s --check-prefixes=CHECK,SINGLE
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle < %s \
; RUN:   | FileCheck %s --check-prefixes=CHECK,SINGLE
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e500 < %s \
; RUN:   | FileCheck %s --check-prefixes=CHECK,DOUBLE

; The embedded floating-point units of the e200 cores are single precision
; only (e200z3 RM 5.10.4; e200z6 RM 3.6.4; e200z4 RM ch. 6): float uses efs*
; and double is soft-float. The e500 has efd*.

define float @fadd(float %a, float %b) {
; CHECK-LABEL: fadd:
; CHECK: efsadd 3, 3, 4
  %r = fadd float %a, %b
  ret float %r
}

define double @dadd(double %a, double %b) {
; CHECK-LABEL: dadd:
; SINGLE: bl __adddf3
; SINGLE-NOT: efd
; DOUBLE: efdadd
  %r = fadd double %a, %b
  ret double %r
}
