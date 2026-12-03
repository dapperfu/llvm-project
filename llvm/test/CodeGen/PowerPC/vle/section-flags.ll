; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle \
; RUN:   -function-sections < %s | FileCheck %s --check-prefix=ASM
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle \
; RUN:   -function-sections -filetype=obj < %s | llvm-readelf -S - \
; RUN:   | FileCheck %s --check-prefix=OBJ
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle \
; RUN:   -function-sections < %s | llvm-mc -triple=powerpc-unknown-eabi \
; RUN:   -mcpu=e200z4 -mattr=+vle -filetype=obj | llvm-readelf -S - \
; RUN:   | FileCheck %s --check-prefix=OBJ

; Sections that hold VLE code are marked SHF_PPC_VLE (VLE Programming
; Interface Manual, Rev. 1, 2.2.2). The section directive carries the flag,
; so reassembling the output keeps the flags.

; ASM: .section .text.f,"axv",@progbits
; ASM: .section .text.startup,"axv",@progbits

; OBJ: .text.f PROGBITS {{.*}} AXV
; OBJ: .text.startup PROGBITS {{.*}} AXV

define i32 @f(i32 %a) {
  ret i32 %a
}

define i32 @g(i32 %a) section ".text.startup" {
  ret i32 %a
}
