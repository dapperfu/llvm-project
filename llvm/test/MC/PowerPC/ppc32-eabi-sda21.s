## @sda21 on a D-form load or store, or on addi (also written li and la), takes
## the EABI relocation R_PPC_EMB_SDA21, which covers rA and the displacement
## from the start of the instruction (PowerPC Embedded ABI v1.0, Table 4-2;
## Power Architecture 32-bit ABI Supplement 1.0 - Embedded, 4.13.6). The
## @sda21 spelling follows GNU as.

# RUN: llvm-mc -triple=powerpc -filetype=obj %s -o %t.o
# RUN: llvm-readobj -r %t.o | FileCheck %s
# RUN: not llvm-mc -triple=powerpc -filetype=obj --defsym=ERR=1 %s \
# RUN:   -o /dev/null 2>&1 | FileCheck %s --check-prefix=ERR \
# RUN:     --implicit-check-not=error:

  .section .sdata,"aw"
x:
  .long 0
  .section .PPC.EMB.sdata2,"a"
z:
  .long 0

  .text
# CHECK:      Section ({{.*}}) .rela.text {
# CHECK-NEXT:   0x0 R_PPC_EMB_SDA21 .sdata 0x0
# CHECK-NEXT:   0x4 R_PPC_EMB_SDA21 .PPC.EMB.sdata2 0x0
# CHECK-NEXT:   0x8 R_PPC_EMB_SDA21 .sdata 0x0
# CHECK-NEXT:   0xC R_PPC_EMB_SDA21 .sdata 0x2
# CHECK-NEXT:   0x10 R_PPC_EMB_SDA21 .sdata 0x0
# CHECK-NEXT:   0x14 R_PPC_EMB_SDA21 .sdata 0x0
# CHECK-NEXT: }
  lwz 3, x@sda21(0)
  stw 3, z@sda21(0)
  addi 3, 0, x@sda21
  lbz 4, x@sda21+2(0)
  la 5, x@sda21(0)
  li 6, x@sda21

.ifdef ERR
## The EABI has no R_PPC_EMB_SDA21 counterpart of R_PPC_VLE_SDA21_LO, and the
## low21 field of ori is not rA (Power.org ABI supplement, 4.13.6).
# ERR: [[#@LINE+1]]:10: error: unsupported relocation type
  lwz 3, x@sda21@l(0)
# ERR: [[#@LINE+1]]:13: error: unsupported relocation type
  ori 3, 3, x@sda21
.endif
