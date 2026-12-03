; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 < %s \
; RUN:   | FileCheck %s --check-prefix=BOOKE-ASM
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -filetype=obj < %s \
; RUN:   | llvm-readelf -S - | FileCheck %s --check-prefix=BOOKE-OBJ
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4251n3 < %s \
; RUN:   | FileCheck %s --check-prefix=VLE-ASM
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4251n3 -filetype=obj \
; RUN:   < %s | llvm-readelf -S - | FileCheck %s --check-prefix=VLE-OBJ
; RUN: sed 's/^;MIXED //' %s | not llc -mtriple=powerpc-unknown-eabi \
; RUN:   -mcpu=e200z4 -filetype=null 2>&1 | FileCheck %s --check-prefix=ERR

; SHF_PPC_VLE marks a whole section as VLE code (VLE Programming Interface
; Manual, Rev. 1, 2.2.2), so VLE and non-VLE functions never share a section.
; A function whose VLE mode differs from the module default, for example one
; with __attribute__((target("vle"))) or target("no-vle"), gets a section of
; its own; the others stay in .text.

; BOOKE-ASM:      .text
; BOOKE-ASM:      booke:
; BOOKE-ASM:      blr
; BOOKE-ASM:      .section .text.vle,"axv",@progbits
; BOOKE-ASM:      vle:
; BOOKE-ASM:      se_blr
; BOOKE-ASM:      .text
; BOOKE-ASM:      plain:
; BOOKE-ASM:      blr

; BOOKE-OBJ:      .text PROGBITS {{.*}} AX 0
; BOOKE-OBJ:      .text.vle PROGBITS {{.*}} AXV 0

; With VLE as the default (the e200z4251n3 implies VLE; llc -mattr would be
; appended to every function's target-features), the non-VLE function moves
; out of .text instead.
; VLE-ASM:        .section .text.booke,"ax",@progbits
; VLE-ASM:        booke:
; VLE-ASM:        blr
; VLE-ASM:        .text
; VLE-ASM:        vle:
; VLE-ASM:        se_blr
; VLE-ASM-NOT:    .section
; VLE-ASM:        plain:
; VLE-ASM:        se_blr

; VLE-OBJ:        .text PROGBITS {{.*}} AXV 0
; VLE-OBJ:        .text.booke PROGBITS {{.*}} AX 0

; An explicit section cannot hold both.
; ERR: error: {{.*}}section '.mixed' would hold both VLE and non-VLE code; a section is either VLE or not (SHF_PPC_VLE)

define i32 @booke(i32 %a) #0 {
  ret i32 %a
}

define i32 @vle(i32 %a) #1 {
  ret i32 %a
}

; No target-features: the TargetMachine's default mode.
define i32 @plain(i32 %a) {
  ret i32 %a
}

;MIXED define i32 @m1(i32 %a) #0 section ".mixed" {
;MIXED   ret i32 %a
;MIXED }
;MIXED define i32 @m2(i32 %a) #1 section ".mixed" {
;MIXED   ret i32 %a
;MIXED }

attributes #0 = { "target-cpu"="e200z4" "target-features"="-vle" }
attributes #1 = { "target-cpu"="e200z4" "target-features"="+vle" }
