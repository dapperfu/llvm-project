; RUN: not llc -mtriple=powerpc-unknown-eabi -mcpu=e200z1 \
; RUN:   -mattr=+vle,+hard-float < %s -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc -mtriple=powerpc-unknown-eabi -mcpu=e200z1 \
; RUN:   -mattr=+vle,+hard-float -filetype=obj < %s -o /dev/null 2>&1 \
; RUN:   | FileCheck %s

; VLE instructions cannot access the FPRs (VLE Programming Environments
; Manual, Rev. 0, 2.2.1), so there is no VLE form of fadd. The asm printer
; rejects it rather than emit a Book E instruction into a VLE section. The
; shared Book E instruction add passes the check.

; CHECK-NOT: instruction ADD4
; CHECK: error: instruction FADD in function fadd is not available in VLE code
; CHECK-NOT: instruction ADD4

define double @fadd(double %a, double %b, i32 %x, i32 %y, ptr %p) {
  %s = fadd double %a, %b
  %i = add i32 %x, %y
  store volatile i32 %i, ptr %p
  ret double %s
}
