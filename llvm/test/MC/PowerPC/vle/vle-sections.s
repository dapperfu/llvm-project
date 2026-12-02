## In VLE mode every section that receives an instruction is marked
## SHF_PPC_VLE, a .PPC.EMB.apuinfo note names the VLE APU (0x0104, revision 1),
## and code is padded with se_nop (VLE Programming Interface Manual, Rev. 1,
## 2.2.1, 2.2.2 and Table A-23). This matches GNU as -mvle.

# RUN: llvm-mc -triple=powerpc -mattr=+vle -filetype=obj %s -o %t.o
# RUN: llvm-readelf -S %t.o | FileCheck %s --check-prefix=SEC
# RUN: llvm-objdump -s -j .PPC.EMB.apuinfo -j .text %t.o | \
# RUN:   FileCheck %s --check-prefix=DATA
# RUN: llvm-mc -triple=powerpc -filetype=obj %s -o %t.booke.o --defsym=BOOKE=1
# RUN: llvm-readelf -S %t.booke.o | FileCheck %s --check-prefix=BOOKE

# SEC: .text            PROGBITS {{.*}} AXV
# SEC: .foo             PROGBITS {{.*}} AXV
# SEC: .rodata          PROGBITS {{.*}} 00   A 
# SEC: .PPC.EMB.apuinfo NOTE     {{.*}} 00      0

# DATA:      Contents of section .text:
# DATA-NEXT:  0000 00014400 44004400 0001
# DATA:      Contents of section .PPC.EMB.apuinfo:
# DATA-NEXT:  0000 00000008 00000004 00000002 41505569
# DATA-NEXT:  0010 6e666f00 01040001

## Without VLE nothing is marked and there is no note.
# BOOKE-NOT: AXV
# BOOKE-NOT: .PPC.EMB.apuinfo

.ifndef BOOKE
  .text
  se_isync
  .p2align 3
  se_isync
  .section .foo,"ax",@progbits
  e_li 3, 1
.else
  .text
  nop
  .section .foo,"ax",@progbits
  nop
.endif
  .section .rodata,"a",@progbits
  .long 1
