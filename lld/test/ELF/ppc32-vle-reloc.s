# REQUIRES: ppc
## The VLE relocations of the VLE Programming Interface Manual (VLEPIM),
## Rev. 1, Table 2-4, and R_PPC_VLE_ADDR20 of the Power Architecture 32-bit
## ABI Supplement 1.0 Embedded, 4.13.5.

# RUN: llvm-mc -filetype=obj -triple=powerpc -mattr=+vle %s -o %t.o
# RUN: ld.lld %t.o --section-start=.text=0x10000000 \
# RUN:   --section-start=.data=0x12347ff0 --defsym=far=0x10fffffe \
# RUN:   --defsym=small=0x7ffff -o %t
# RUN: llvm-objdump -d --no-show-raw-insn %t | FileCheck %s

## Out of range and misaligned targets.
# RUN: not ld.lld %t.o --section-start=.text=0x10000000 \
# RUN:   --section-start=.data=0x12347ff0 --defsym=far=0x11000026 \
# RUN:   --defsym=small=0x80000 -o /dev/null 2>&1 | FileCheck %s --check-prefix=ERR
# RUN: not ld.lld %t.o --section-start=.text=0x10000000 \
# RUN:   --section-start=.data=0x12347ff0 --defsym=far=0x10000027 \
# RUN:   --defsym=small=0x7ffff -o /dev/null 2>&1 | FileCheck %s --check-prefix=ALIGN

## dat is 0x12348000: #ha is 0x1235, #hi 0x1234 and #lo 0x8000.
# CHECK-LABEL: <_start>:
## R_PPC_VLE_HA16A, R_PPC_ADDR16_LO
# CHECK-NEXT: 10000000: e_lis 3, 4661
# CHECK-NEXT: 10000004: e_add16i 3, 3, -32768
## R_PPC_VLE_HI16A, R_PPC_VLE_LO16A
# CHECK-NEXT: 10000008: e_lis 4, 4660
# CHECK-NEXT: 1000000c: e_or2i 4, 32768
## R_PPC_VLE_HA16D, R_PPC_VLE_LO16D, R_PPC_VLE_HI16D
# CHECK-NEXT: 10000010: e_add2is 5, 4661
# CHECK-NEXT: 10000014: e_add2i. 5, -32768
# CHECK-NEXT: 10000018: e_add2is 6, 4660
## R_PPC_VLE_REL24, R_PPC_VLE_REL15, R_PPC_VLE_REL8
# CHECK-NEXT: 1000001c: e_bl 0x10000030 <func>
# CHECK-NEXT: 10000020: e_beq 0x1000002e <near>
# CHECK-NEXT: 10000024: se_b 0x1000002e <near>
## R_PPC_VLE_REL24 at the end of its range (+16 MB - 2)
# CHECK-NEXT: 10000026: e_b 0x10fffffe
## R_PPC_VLE_ADDR20 at the top of its range
# CHECK-NEXT: 1000002a: e_li 7, 524287
# CHECK-LABEL: <near>:
# CHECK-LABEL: <func>:
## Backward R_PPC_VLE_REL15 and R_PPC_VLE_REL8
# CHECK-NEXT: 10000030: e_bdnz 0x10000000 <_start>
# CHECK-NEXT: 10000034: se_beq 0x10000030 <func>

# ERR-DAG: relocation R_PPC_VLE_REL24 out of range: 16777216 is not in [-16777216, 16777215]
# ERR-DAG: relocation R_PPC_VLE_ADDR20 out of range: 524288 is not in [-524288, 524287]
# ALIGN: improper alignment for relocation R_PPC_VLE_REL24: 0x1 is not aligned to 2 bytes

.section .text,"axv",@progbits
.globl _start
_start:
  e_lis 3, dat@ha
  e_add16i 3, 3, dat@l
  e_lis 4, dat@h
  e_or2i 4, dat@l
  e_add2is 5, dat@ha
  e_add2i. 5, dat@l
  e_add2is 6, dat@h
  e_bl func
  e_beq near
  se_b near
  e_b far
  .reloc ., R_PPC_VLE_ADDR20, small
  e_li 7, 0
near:
  se_blr

.section .text.func,"axv",@progbits
func:
  e_bdnz _start
  se_bc 1, 2, func
  se_blr

.data
.space 0x10
dat:
  .long 0
