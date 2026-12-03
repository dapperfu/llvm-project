## GOT and PLT operands on VLE instructions (Power Architecture 32-bit ABI
## Supplement 1.0 Embedded, Table 4-9 and Table 4-11).

# RUN: llvm-mc -triple=powerpc-unknown-eabi -mattr=+vle -filetype=obj %s \
# RUN:   -o %t.o
# RUN: llvm-readobj -r %t.o | FileCheck %s --check-prefix=RELOC
# RUN: not llvm-mc -triple=powerpc-unknown-eabi -mattr=+vle -filetype=obj \
# RUN:   --defsym=ERR=1 %s -o /dev/null 2>&1 | \
# RUN:   FileCheck %s --check-prefix=ERR --implicit-check-not=error:

## R_PPC_GOT16 and R_PPC_GOT16_LO are half16 relocations, the bits 16-31 that
## also hold the D field of e_lwz and the SI field of e_add16i (VLEPEM ch. 3).
# RELOC:      0x2 R_PPC_GOT16 g 0x0
# RELOC-NEXT: 0x6 R_PPC_GOT16_LO g 0x0
# RELOC-NEXT: 0xA R_PPC_GOT16_LO g 0x0
e_lwz 3, g@got(30)
e_lwz 3, g@got@l(3)
e_add16i 3, 3, g@got@l

.ifdef ERR
## R_PPC_PLTREL24 and R_PPC_LOCAL24PC are low24, bits 6-29 of the Book E
## branch. No VLE relocation calls through the PLT: the VLE branch relocations
## R_PPC_VLE_REL8/15/24 are S + A - P.
# ERR: [[#@LINE+1]]:6: error: unsupported relocation type
e_bl ext@plt
# ERR: [[#@LINE+1]]:13: error: unsupported relocation type
e_bl ext@plt+32768
# ERR: [[#@LINE+1]]:33: error: unsupported relocation type
e_bl _GLOBAL_OFFSET_TABLE_@local-4
# ERR: [[#@LINE+1]]:7: error: unsupported relocation type
se_bl ext@plt

## The split16 fields of e_lis, e_add2is and e_or2i have no GOT forms: the VLE
## split relocations 219-232 are S + A or X + A, never G.
# ERR: [[#@LINE+1]]:10: error: unsupported relocation type
e_lis 3, g@got@ha
# ERR: [[#@LINE+1]]:13: error: unsupported relocation type
e_add2is 3, g@got@ha
# ERR: [[#@LINE+1]]:11: error: unsupported relocation type
e_or2i 3, g@got@l
.endif
