; Check that the e200 core definitions follow the instruction model chapter of
; each core's reference manual (RM).
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z1 < %s 2>&1 | \
; RUN:   FileCheck %s --check-prefixes=CHECK,SOFT,NOPART
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z3 < %s 2>&1 | \
; RUN:   FileCheck %s --check-prefixes=CHECK,EFPU,NOPART
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 < %s 2>&1 | \
; RUN:   FileCheck %s --check-prefixes=CHECK,EFPU,PART
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4251n3 < %s 2>&1 | \
; RUN:   FileCheck %s --check-prefixes=CHECK,EFPU,PART
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z6 < %s 2>&1 | \
; RUN:   FileCheck %s --check-prefixes=CHECK,EFPU,NOPART
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z7 < %s 2>&1 | \
; RUN:   FileCheck %s --check-prefixes=CHECK,EFPU,PART

; CHECK-NOT: is not a recognized processor

; All cores implement isel (e.g. e200z4 RM 3.10).
define i32 @select(i32 %a, i32 %b, i32 %c) {
; CHECK-LABEL: select:
; CHECK:       isel
  %cmp = icmp slt i32 %a, %b
  %r = select i1 %cmp, i32 %b, i32 %c
  ret i32 %r
}

; All cores use msync rather than sync/lwsync (e.g. e200z4 RM 3.6).
define void @fence() {
; CHECK-LABEL: fence:
; CHECK:       msync
  fence seq_cst
  ret void
}

; e200z1 has no floating-point unit (e200z1 RM, Table 3-1). The others have a
; single-precision embedded floating-point unit in the GPRs.
define float @fadd(float %a, float %b) {
; CHECK-LABEL: fadd:
; SOFT:        bl __addsf3
; EFPU:        efsadd 3, 3, 4
  %r = fadd float %a, %b
  ret float %r
}

; No core implements the double-precision efd* instructions.
define double @dadd(double %a, double %b) {
; CHECK-LABEL: dadd:
; CHECK:       bl __adddf3
  %r = fadd double %a, %b
  ret double %r
}

; e200z4 and e200z7 implement the enhanced reservations lbarx/stbcx.
; (e200z4 RM 3.14, e200z7 RM 3.13).
define i8 @cmpxchg8(ptr %p, i8 %old, i8 %new) {
; CHECK-LABEL: cmpxchg8:
; PART:        lbarx
; PART:        stbcx.
; NOPART:      lwarx
; NOPART:      stwcx.
  %pair = cmpxchg ptr %p, i8 %old, i8 %new seq_cst seq_cst
  %r = extractvalue { i8, i1 } %pair, 0
  ret i8 %r
}
