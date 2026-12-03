; RUN: llc -verify-machineinstrs -mtriple=powerpc-unknown-eabi -mcpu=e200z4 \
; RUN:   -mattr=+vle < %s | FileCheck %s
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle \
; RUN:   -filetype=obj < %s | llvm-objdump -d --no-show-raw-insn \
; RUN:   --mcpu=e200z4 --mattr=+vle - | FileCheck %s --check-prefix=OBJ

; llvm.ppc.fence emits no instruction, so it passes the asm printer's VLE
; check.

; CHECK-LABEL: fence:
; CHECK:      # %bb.0:
; CHECK-NEXT: #FENCE
; CHECK-NEXT: se_blr

; OBJ-LABEL: <fence>:
; OBJ-NEXT: se_blr

define void @fence() {
  call void @llvm.ppc.fence()
  ret void
}

declare void @llvm.ppc.fence()
