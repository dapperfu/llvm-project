## VLE relocations for the split16a, split16d and low21 fields (VLE
## Programming Interface Manual (VLEPIM), Rev. 1, Figure 2-2, Table 2-2 and
## Table 2-4). The @sda21, @sda21@l and @sdarel@{l,h,ha} spellings follow GNU
## as. D-form immediates keep the standard R_PPC_ADDR16_* relocations.

# RUN: llvm-mc -triple=powerpc -mattr=+vle -filetype=obj %s -o %t.o
# RUN: llvm-readobj -r %t.o | FileCheck %s
# RUN: llvm-objdump -d --mattr=+vle --no-show-raw-insn %t.o | \
# RUN:   FileCheck %s --check-prefix=RESOLVED

  .section .sdata,"aw"
x:
  .long 0

  .text
# CHECK:      Section ({{.*}}) .rela.text {
## I16L instructions use the split16a (rA) field.
# CHECK-NEXT:   0x0 R_PPC_VLE_HA16A y 0x0
# CHECK-NEXT:   0x4 R_PPC_VLE_HI16A y 0x0
# CHECK-NEXT:   0x8 R_PPC_VLE_LO16A y 0x0
# CHECK-NEXT:   0xC R_PPC_VLE_LO16A y 0x0
# CHECK-NEXT:   0x10 R_PPC_VLE_HA16A y 0x0
# CHECK-NEXT:   0x14 R_PPC_VLE_LO16A y 0x0
# CHECK-NEXT:   0x18 R_PPC_VLE_HI16A y 0x0
  e_lis 3, y@ha
  e_lis 3, y@h
  e_lis 3, y@l
  e_or2i 3, y@l
  e_or2is 3, y@ha
  e_and2i. 3, y@l
  e_and2is. 3, y@h

## I16A instructions use the split16d (rD) field.
# CHECK-NEXT:   0x1C R_PPC_VLE_LO16D y 0x0
# CHECK-NEXT:   0x20 R_PPC_VLE_HA16D y 0x0
# CHECK-NEXT:   0x24 R_PPC_VLE_LO16D y 0x0
# CHECK-NEXT:   0x28 R_PPC_VLE_HI16D y 0x0
# CHECK-NEXT:   0x2C R_PPC_VLE_LO16D y 0x0
# CHECK-NEXT:   0x30 R_PPC_VLE_LO16D y 0x0
# CHECK-NEXT:   0x34 R_PPC_VLE_LO16D y 0x0
  e_add2i. 3, y@l
  e_add2is 3, y@ha
  e_cmp16i 3, y@l
  e_mull2i 3, y@h
  e_cmpl16i 3, y@l
  e_cmph16i 3, y@l
  e_cmphl16i 3, y@l

## D-form immediates use the usual 16-bit relocations at bits 16:31.
# CHECK-NEXT:   0x3A R_PPC_ADDR16_LO y 0x0
# CHECK-NEXT:   0x3E R_PPC_ADDR16_HA y 0x0
# CHECK-NEXT:   0x42 R_PPC_ADDR16_LO y 0x0
  e_add16i 3, 3, y@l
  e_add16i 3, 3, y@ha
  e_lwz 3, y@l(3)

## Small-data relocations (VLEPIM Rev. 1, Table 2-5). R_PPC_VLE_SDA21[_LO]
## apply to the low21 field of e_add16i, from the start of the instruction.
# CHECK-NEXT:   0x44 R_PPC_VLE_SDA21 .sdata 0x0
# CHECK-NEXT:   0x48 R_PPC_VLE_SDA21_LO .sdata 0x0
# CHECK-NEXT:   0x4C R_PPC_VLE_SDAREL_HA16A .sdata 0x0
# CHECK-NEXT:   0x50 R_PPC_VLE_SDAREL_HI16A .sdata 0x0
# CHECK-NEXT:   0x54 R_PPC_VLE_SDAREL_LO16A .sdata 0x0
# CHECK-NEXT:   0x58 R_PPC_VLE_SDAREL_HA16D .sdata 0x0
# CHECK-NEXT:   0x5C R_PPC_VLE_SDAREL_LO16D .sdata 0x0
## Loads and stores take the EABI relocation R_PPC_EMB_SDA21 instead (VLEPIM
## Rev. 1, note after Table 2-5; PowerPC EABI v1.0, Table 4-2).
# CHECK-NEXT:   0x60 R_PPC_EMB_SDA21 .sdata 0x0
# CHECK-NEXT:   0x64 R_PPC_EMB_SDA21 .sdata 0x1
# CHECK-NEXT: }
  e_add16i 3, 13, x@sda21
  e_add16i 3, 13, x@sda21@l
  e_lis 3, x@sdarel@ha
  e_lis 3, x@sdarel@h
  e_or2i 3, x@sdarel@l
  e_add2is 3, x@sdarel@ha
  e_add2i. 3, x@sdarel@l
  e_lwz 3, x@sda21(0)
  e_stb 3, x@sda21+1(0)

## Values resolved at assembly time are split across the instruction.
# RESOLVED: e_or2i 3, 4660
# RESOLVED: e_add2i. 4, 4660
a:
  .space 0x1234
b:
  e_or2i 3, b-a
  e_add2i. 4, b-a
