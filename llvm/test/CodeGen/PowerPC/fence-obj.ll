; RUN: llc -mtriple=powerpc64le-unknown-linux-gnu -mcpu=pwr8 -filetype=obj \
; RUN:   < %s | llvm-objdump -d --no-show-raw-insn - | FileCheck %s
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e500 -filetype=obj \
; RUN:   < %s | llvm-objdump -d --no-show-raw-insn - | FileCheck %s

; llvm.ppc.fence is a compiler barrier. It prints as a #FENCE comment and
; must not emit anything into an object file.

; CHECK-LABEL: <fence>:
; CHECK-NEXT: blr
; CHECK-NOT: <unknown>

define void @fence() {
  call void @llvm.ppc.fence()
  ret void
}

declare void @llvm.ppc.fence()
