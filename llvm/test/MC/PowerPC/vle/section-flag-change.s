## SHF_PPC_VLE marks sections that hold VLE code (VLE Programming Interface
## Manual, Rev. 1, 2.2.2), and the ELF streamer adds it to any section that
## receives VLE instructions. So a section directive may add the "v" flag to
## an existing section or leave it out once the section has it, as with GNU
## as; other flag changes are still errors.

# RUN: llvm-mc -triple=powerpc -mattr=+vle -filetype=obj %s -o %t.o
# RUN: llvm-readelf -S %t.o | FileCheck %s
# RUN: not llvm-mc -triple=powerpc -mattr=+vle -filetype=obj --defsym ERR=1 \
# RUN:   %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=ERR

## .text is predefined without the flag; the directive adds it.
# CHECK: .text PROGBITS {{.*}} AXV
.section .text,"axv",@progbits
se_blr

## .text.a gets the flag from the streamer; the directive leaves it out.
# CHECK: .text.a PROGBITS {{.*}} AXV
.section .text.a,"ax",@progbits
se_blr
.section .text.a,"ax",@progbits
se_blr

.ifdef ERR
# ERR: error: changed section flags for .text.a, expected: 0x10000006
.section .text.a,"awx",@progbits
.endif
