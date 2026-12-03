# REQUIRES: ppc
## Linkers merge the .PPC.EMB.apuinfo notes of the input files, keeping each
## APU or extension once with its highest revision (VLE Programming Interface
## Manual, Rev. 1, 2.2.1).

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=powerpc -mattr=+vle vle.s -o vle.o
# RUN: llvm-mc -filetype=obj -triple=powerpc apu1.s -o apu1.o
# RUN: llvm-mc -filetype=obj -triple=powerpc apu2.s -o apu2.o

## The apuinfo notes of VLEPIM Example 2-1 and 2-2 merge into Example 2-3:
## APU #1 revision 2, VLE (0x0104) revision 1, APU #4 revision 1.
# RUN: ld.lld apu1.o apu2.o vle.o -o apu
# RUN: llvm-readelf -S apu | FileCheck %s --check-prefix=APUSEC
# RUN: llvm-objdump -s -j .PPC.EMB.apuinfo apu | FileCheck %s --check-prefix=APU
# APUSEC:   .PPC.EMB.apuinfo NOTE {{[0-9a-f]+}} {{[0-9a-f]+}} 000020 00 0 0 4
# APU:      Contents of section .PPC.EMB.apuinfo:
# APU-NEXT: 0000 00000008 0000000c 00000002 41505569
# APU-NEXT: 0010 6e666f00 00010002 01040001 00040001

## A malformed note.
# RUN: llvm-mc -filetype=obj -triple=powerpc bad.s -o bad.o
# RUN: not ld.lld bad.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=BAD
# BAD: error: bad.o:(.PPC.EMB.apuinfo): invalid .PPC.EMB.apuinfo note

#--- vle.s
.globl _start
_start:
  se_blr

#--- apu1.s
.section .PPC.EMB.apuinfo,"",@note
.long 8, 12, 2
.asciz "APUinfo"
.long 0x00010001, 0x01040001, 0x00040001

#--- apu2.s
.section .PPC.EMB.apuinfo,"",@note
.long 8, 8, 2
.asciz "APUinfo"
.long 0x00010002, 0x00040001

#--- bad.s
.section .PPC.EMB.apuinfo,"",@note
.long 8, 4, 1
.asciz "APUinfo"
.long 0x00010001
