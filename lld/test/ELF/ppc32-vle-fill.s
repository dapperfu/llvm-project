# REQUIRES: ppc
## VLE code is a sequence of halfwords, so a gap in it can start in the middle
## of the Book E trap word 0x7fe00008, and half of that word is not a VLE
## instruction (0x0008 is se_rfi). Gaps in VLE code are filled with
## se_illegal (0x0000) instead, which raises a program interrupt at any
## halfword (VLE Programming Environments Manual, ch. 3, se_illegal). Book E
## code keeps the trap word.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=powerpc -mattr=+vle a.s -o a.o
# RUN: llvm-mc -filetype=obj -triple=powerpc -mattr=+vle b.s -o b.o
# RUN: llvm-mc -filetype=obj -triple=powerpc booke.s -o booke.o

## A 2-byte gap between two input sections of one VLE output section.
# RUN: ld.lld -T default.lds a.o b.o booke.o -o out
# RUN: llvm-objdump -d --no-show-raw-insn out | FileCheck %s --check-prefix=DIS
# RUN: llvm-readelf -S out | FileCheck %s --check-prefix=SEC
# RUN: od -An -t x1 -j0x10000 -N16 out | FileCheck %s --check-prefix=GAP

# DIS:      <a>:
# DIS-NEXT:   10000: se_blr
# DIS-NEXT:   10002: se_illegal
# DIS-EMPTY:
# DIS-NEXT: <b>:
# DIS-NEXT:   10004: se_blr

# SEC: .text  PROGBITS 00010000 010000 000006 00 AXV 0 0 4
# SEC: .vle2  PROGBITS 00010008 010008 000002 00 AXV 0 0 8
# SEC: .booke PROGBITS 00020000 020000 000004 00 AX 0 0 4

## Between .text and .vle2 (0x10006) nothing fills the gap without
## -z separate-code, so it is 0 as well.
# GAP: 00 04 00 00 00 04 00 00 00 04 00 00 00 00 00 00

## With -z separate-code, lld also fills the gap between .text and .vle2
## (0x10006) and the rest of the VLE segment's page from 0x1000a, both of
## which start at a halfword. The Book E segment keeps the trap word.
# RUN: ld.lld -T default.lds -z separate-code a.o b.o booke.o -o sep
# RUN: llvm-readelf -l sep | FileCheck %s --check-prefix=PHDR
# RUN: od -An -t x1 -j0x10000 -N16 sep | FileCheck %s --check-prefix=SEP
# RUN: od -An -t x1 -j0x20000 -N16 sep | FileCheck %s --check-prefix=BOOKE

# PHDR: LOAD 0x010000 0x00010000 0x00010000 0x0000a 0x0000a R E 0x10000
# PHDR: LOAD 0x020000 0x00020000 0x00020000 0x10000 0x10000 R E 0x10000

# SEP:   00 04 00 00 00 04 00 00 00 04 00 00 00 00 00 00
# BOOKE: 4e 80 00 20 7f e0 00 08 7f e0 00 08 7f e0 00 08

#--- a.s
	.globl a
	.type a, @function
a:
	se_blr
	.size a, 2

#--- b.s
	.p2align 2
	.globl b
	.type b, @function
b:
	se_blr
	.size b, 2

	.section .vle2, "axv"
	.p2align 3
	.globl c
	.type c, @function
c:
	se_blr
	.size c, 2

#--- booke.s
	.section .booke, "ax"
	.globl _start
_start:
	blr

#--- default.lds
SECTIONS {
  . = 0x10000;
  .text : { a.o(.text) b.o(.text) }
  .vle2 : { *(.vle2) }
  . = 0x20000;
  .booke : { *(.booke) booke.o(.text) }
}
