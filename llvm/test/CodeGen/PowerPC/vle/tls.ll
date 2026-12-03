; RUN: not llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle \
; RUN:   < %s -o /dev/null 2>&1 | FileCheck %s

; The VLE relocations have no TLS forms for the split immediate fields (VLE
; Programming Interface Manual, Rev. 1, Table 2-4), and the embedded ABI does
; not support TLS (Power Architecture 32-bit ABI Supplement 1.0 Embedded,
; B.2).

; CHECK: error: {{.*}} in function get i32 (): thread-local storage is not supported in VLE code

@t = thread_local global i32 0

define i32 @get() {
  %v = load i32, ptr @t
  ret i32 %v
}
