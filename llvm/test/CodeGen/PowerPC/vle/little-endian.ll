; RUN: not llc -mtriple=powerpcle-unknown-eabi -mcpu=e200z4 -mattr=+vle \
; RUN:   -filetype=null < %s 2>&1 | FileCheck %s
; RUN: not llc -mtriple=powerpcle-unknown-eabi -mcpu=e200z4251n3 \
; RUN:   -filetype=null < %s 2>&1 | FileCheck %s

; VLE instructions execute only from big-endian pages: fetching them from a
; little-endian page is an instruction storage interrupt (VLE Programming
; Environments Manual, Rev. 0, 2.5.5).

; CHECK: LLVM ERROR: VLE is only supported for big-endian targets.

define void @f() {
  ret void
}
