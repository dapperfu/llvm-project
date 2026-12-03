# REQUIRES: ppc
## Small data relocations: R_PPC_EMB_SDA21 (PowerPC EABI Table 4-2; low21 in
## the Power Architecture 32-bit ABI Supplement 1.0 Embedded, 4.13) and the
## VLE R_PPC_VLE_SDA21[_LO] and R_PPC_VLE_SDAREL_* (VLE Programming Interface
## Manual, Rev. 1, Table 2-4 and 2-5). _SDA_BASE_ and _SDA2_BASE_ lie 32 KB
## into .sdata/.sbss and .sdata2/.sbss2; .PPC.EMB.sdata0 is reached from 0.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=powerpc -mattr=+vle vle.s -o vle.o
# RUN: llvm-mc -filetype=obj -triple=powerpc booke.s -o booke.o
# RUN: llvm-mc -filetype=obj -triple=powerpc data.s -o data.o
# RUN: ld.lld -T lds vle.o booke.o data.o -o out
# RUN: llvm-objdump -d --no-show-raw-insn out | FileCheck %s
# RUN: llvm-nm out | FileCheck %s --check-prefix=SYM

# SYM: 00028000 r _SDA2_BASE_
# SYM: 00038000 d _SDA_BASE_
# SYM: 00030000 D a
# SYM: 00030104 B b
# SYM: 00020000 R c
# SYM: 00007f00 D z

## a = _SDA_BASE_ - 0x8000, b = _SDA_BASE_ - 0x7efc, c = _SDA2_BASE_ - 0x8000.
# CHECK-LABEL: <_start>:
# CHECK-NEXT: e_lis 13, 4
# CHECK-NEXT: e_add16i 13, 13, -32768
# CHECK-NEXT: e_lwz 3, -32768(13)
# CHECK-NEXT: e_stw 3, -32508(13)
# CHECK-NEXT: e_lwz 4, -32768(2)
# CHECK-NEXT: e_add16i 5, 13, -32768
# CHECK-NEXT: e_add16i 6, 2, -32768
## .PPC.EMB.sdata0: e_add16i becomes e_li (split20).
# CHECK-NEXT: e_li 7, 32512
# CHECK-NEXT: e_add16i 8, 13, -32768
# CHECK-NEXT: e_lis 9, 0
# CHECK-NEXT: e_add2i. 9, -32508
# CHECK-NEXT: e_lis 10, 65535
# CHECK-LABEL: <booke>:
# CHECK-NEXT: lwz 3, -32768(13)
# CHECK-NEXT: lwz 4, -32768(2)
# CHECK-NEXT: lwz 5, 32512(0)

## Without a linker script, .sdata and .sbss are adjacent.
# RUN: llvm-mc -filetype=obj -triple=powerpc -mattr=+vle order.s -o order.o
# RUN: ld.lld order.o -o default
# RUN: llvm-readelf -S default | FileCheck %s --check-prefix=ORDER
# ORDER:      .sdata PROGBITS
# ORDER-NEXT: .sbss NOBITS
# ORDER-NEXT: .bss NOBITS

## Errors: a symbol outside the small data sections, an offset out of range,
## and position-independent output.
# RUN: llvm-mc -filetype=obj -triple=powerpc -mattr=+vle err.s -o err.o
# RUN: not ld.lld -T lds err.o data.o -o /dev/null 2>&1 | \
# RUN:   FileCheck %s --check-prefix=ERR
# ERR: error: err.o:(.text+0x0): relocation R_PPC_VLE_SDA21 against d, which is not in a small data section
# ERR: error: err.o:(.text+0x4): relocation R_PPC_EMB_SDA21 out of range: 33032 is not in [-32768, 32767]; references 'far'
# RUN: not ld.lld -pie vle.o data.o -o /dev/null 2>&1 | \
# RUN:   FileCheck %s --check-prefix=PIC
# PIC: error: vle.o:(.text+0x{{[0-9a-f]+}}): relocation R_PPC_EMB_SDA21 cannot be used for position-independent output

#--- vle.s
.globl _start
_start:
  e_lis 13, _SDA_BASE_@ha
  e_add16i 13, 13, _SDA_BASE_@l
  e_lwz 3, a@sda21(0)
  e_stw 3, b@sda21(0)
  e_lwz 4, c@sda21(0)
  e_add16i 5, 0, a@sda21
  e_add16i 6, 0, c@sda21
  e_add16i 7, 0, z@sda21
  e_add16i 8, 0, a@sda21@l
  e_lis 9, b@sdarel@ha
  e_add2i. 9, b@sdarel@l
  e_lis 10, b@sdarel@h
  e_lis 11, _SDA2_BASE_@ha
  se_blr

#--- booke.s
.section .text.booke,"ax",@progbits
booke:
  lwz 3, a@sda21(0)
  lwz 4, c@sda21(0)
  lwz 5, z@sda21(0)
  blr

#--- data.s
.section .sdata,"aw",@progbits
.globl a
a: .long 1
.section .sbss,"aw",@nobits
.space 0x100
.globl b
b: .long 0
.globl far
.space 0x10000
far: .long 0
.section .sdata2,"a",@progbits
.globl c
c: .long 2
.section .PPC.EMB.sdata0,"aw",@progbits
.globl z
z: .long 3
.data
.globl d
d: .long 4

#--- order.s
.globl _start
_start:
  e_lwz 3, x@sda21(0)
  e_lwz 4, y@sda21(0)
.data
.long 5
.section .sdata,"aw",@progbits
x: .long 1
.bss
.space 0x1000
.section .sbss,"aw",@nobits
y: .long 0

#--- err.s
  e_add16i 3, 0, d@sda21
  e_lwz 3, far@sda21(0)

#--- lds
SECTIONS {
  . = 0x7f00;
  .PPC.EMB.sdata0 : { *(.PPC.EMB.sdata0) }
  . = 0x10000;
  .text : { *(.text) }
  .booke : { *(.text.booke) }
  . = 0x20000;
  .sdata2 : { *(.sdata2) }
  . = 0x30000;
  .sdata : { *(.sdata) }
  .sbss : { *(.sbss) }
  .data : { *(.data) }
}
