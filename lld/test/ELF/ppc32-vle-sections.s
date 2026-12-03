# REQUIRES: ppc
## VLE Programming Interface Manual, Rev. 1, 2.2.2: VLE code (SHF_PPC_VLE)
## stays apart from Book E code, and its segments are marked PF_PPC_VLE.

# RUN: rm -rf %t && split-file %s %t && cd %t
# RUN: llvm-mc -filetype=obj -triple=powerpc -mattr=+vle vle.s -o vle.o
# RUN: llvm-mc -filetype=obj -triple=powerpc booke.s -o booke.o
# RUN: llvm-mc -filetype=obj -triple=powerpc booke-text.s -o booke-text.o
# RUN: llvm-mc -filetype=obj -triple=powerpc data.s -o data.o

## VLE and Book E code get their own segments; only the VLE one has
## PF_PPC_VLE. The empty .text of data.o does not count as Book E code.
# RUN: ld.lld vle.o booke.o data.o -o out
# RUN: llvm-readobj -l out | FileCheck %s --check-prefix=PHDR
# RUN: llvm-readelf -S out | FileCheck %s --check-prefix=SEC

# SEC: .text  PROGBITS {{.*}} AXV
# SEC: .booke PROGBITS {{.*}} 00 AX 0 0 1

# PHDR:      Type: PT_LOAD
# PHDR:      Type: PT_LOAD
# PHDR:      Flags [ (0x10000005)
# PHDR-NEXT:   PF_PPC_VLE (0x10000000)
# PHDR-NEXT:   PF_R (0x4)
# PHDR-NEXT:   PF_X (0x1)
# PHDR-NEXT: ]
# PHDR:      Type: PT_LOAD
# PHDR:      Flags [ (0x5)
# PHDR-NEXT:   PF_R (0x4)
# PHDR-NEXT:   PF_X (0x1)
# PHDR-NEXT: ]

## VLE and Book E code in one output section.
# RUN: not ld.lld vle.o booke-text.o -o /dev/null 2>&1 | \
# RUN:   FileCheck %s --check-prefix=MIX
# MIX: error: cannot place VLE code vle.o:(.text) and Book E code booke-text.o:(.text) in the same output section .text

## A PHDRS command that puts Book E code into the VLE segment.
# RUN: not ld.lld vle.o booke.o -T phdrs.lds -o /dev/null 2>&1 | \
# RUN:   FileCheck %s --check-prefix=SEG
# SEG: error: cannot place Book E code in .booke into a PF_PPC_VLE segment

## With -N there is one segment, which holds VLE code.
# RUN: ld.lld -N vle.o data.o -o omagic
# RUN: llvm-readobj -l omagic | FileCheck %s --check-prefix=OMAGIC
# OMAGIC: Type: PT_LOAD
# OMAGIC: Flags [ (0x10000007)

#--- vle.s
.globl _start
_start:
  se_blr

#--- booke.s
.section .booke,"ax",@progbits
.globl booke
booke:
  blr

#--- booke-text.s
.text
  blr

#--- data.s
.data
.long 1

#--- phdrs.lds
PHDRS { text PT_LOAD; }
SECTIONS {
  .text : { *(.text) } :text
  .booke : { *(.booke) } :text
}
