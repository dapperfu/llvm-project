; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4251n3 < %s | FileCheck %s
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 < %s | \
; RUN:   FileCheck %s --check-prefix=BOOKE

; VLE instructions and branch targets are aligned on halfword boundaries (VLE
; Programming Environments Manual, Rev. 0, 2.2.1 and 2.3.2), so a VLE function
; optimized for size is aligned to 2 bytes. Other VLE functions prefer 4, so
; that they start on a fetch word, and Book E functions need 4.

define i32 @speed(i32 %a) {
; CHECK:       .p2align 1
; CHECK-NEXT:  .prefalign 2, .Lfunc_end0, nop
; CHECK-NEXT:  .type speed,@function
; BOOKE:       .p2align 2
; BOOKE-NEXT:  .type speed,@function
  %r = add i32 %a, 1
  ret i32 %r
}

define i32 @size(i32 %a) optsize {
; CHECK:       .p2align 1
; CHECK-NEXT:  .type size,@function
; BOOKE:       .p2align 2
; BOOKE-NEXT:  .type size,@function
  %r = add i32 %a, 1
  ret i32 %r
}

define i32 @minsize(i32 %a) minsize optsize {
; CHECK:       .p2align 1
; CHECK-NEXT:  .type minsize,@function
  %r = add i32 %a, 1
  ret i32 %r
}
