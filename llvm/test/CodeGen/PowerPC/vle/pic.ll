; RUN: split-file %s %t
; RUN: not llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle \
; RUN:   -relocation-model=pic -ppc-min-jump-table-entries=4 \
; RUN:   < %t/got-plt.ll -o /dev/null 2>&1 | \
; RUN:   FileCheck %s --implicit-check-not=error:
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle \
; RUN:   -relocation-model=pic < %t/no-got-plt.ll | \
; RUN:   FileCheck %s --check-prefix=ASM
; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle \
; RUN:   -relocation-model=pic -filetype=obj < %t/no-got-plt.ll -o /dev/null

; Position-independent code is not supported in VLE code. The Power
; Architecture 32-bit ABI Supplement 1.0 Embedded defines the GOT and PLT
; relocations only for Book E fields (Table 4-9: R_PPC_GOT16* are half16,
; R_PPC_PLTREL24 and R_PPC_LOCAL24PC are the low24 field of the Book E branch),
; none of the VLE relocations 216-233 refers to the GOT or the PLT, EABI files
; have absolute load addresses (5.3), and the EABI excludes the secure PLT
; (B.2). Each access that needs the PIC base, the GOT or the PLT is diagnosed,
; and nothing else reports the Book E PIC sequence (lwz from .got2).

;--- got-plt.ll
; CHECK: error: {{.*}} in function load_global i32 (): position-independent code is not supported in VLE code
; CHECK: error: {{.*}} in function load_local i32 (): position-independent code is not supported in VLE code
; CHECK: error: {{.*}} in function func_address ptr (): position-independent code is not supported in VLE code
; CHECK: error: {{.*}} in function call_extern void (): position-independent code is not supported in VLE code
; CHECK: error: {{.*}} in function call_libcall i64 (i64, i64): position-independent code is not supported in VLE code
; CHECK: error: {{.*}} in function const_pool double (double): position-independent code is not supported in VLE code
; CHECK: error: {{.*}} in function block_address ptr (): position-independent code is not supported in VLE code
; CHECK: error: {{.*}} in function jump_table i32 (i32): position-independent code is not supported in VLE code

@g = global i32 0
@s = internal global i32 0

declare void @ext()

define i32 @load_global() {
  %v = load i32, ptr @g
  ret i32 %v
}

define i32 @load_local() {
  %v = load i32, ptr @s
  ret i32 %v
}

define ptr @func_address() {
  ret ptr @ext
}

define void @call_extern() {
  call void @ext()
  ret void
}

define i64 @call_libcall(i64 %a, i64 %b) {
  %q = sdiv i64 %a, %b
  ret i64 %q
}

define double @const_pool(double %x) {
  %r = fadd double %x, 1.5
  ret double %r
}

define ptr @block_address() {
entry:
  br label %bb
bb:
  ret ptr blockaddress(@block_address, %bb)
}

define i32 @jump_table(i32 %x) {
entry:
  switch i32 %x, label %d [
    i32 0, label %a
    i32 1, label %b
    i32 2, label %c
    i32 3, label %e
    i32 4, label %f
  ]
a:
  ret i32 10
b:
  ret i32 11
c:
  ret i32 12
e:
  ret i32 13
f:
  ret i32 14
d:
  ret i32 0
}

;--- no-got-plt.ll
; Code without global addresses or calls to preemptible functions is VLE
; code that needs no PIC base.

; ASM-LABEL: add:
; ASM-NOT:     mflr 30
; ASM:         se_add 3, 4
; ASM-NEXT:    se_blr
define i32 @add(i32 %a, i32 %b) {
  %r = add i32 %a, %b
  ret i32 %r
}

; ASM-LABEL: call_local:
; ASM:         e_bl local{{$}}
define void @call_local() {
  call void @local()
  ret void
}

; ASM-LABEL: call_indirect:
; ASM:         mtctr 3
; ASM-NEXT:    se_bctrl
define void @call_indirect(ptr %fp) {
  call void %fp()
  ret void
}

define dso_local void @local() {
  ret void
}
