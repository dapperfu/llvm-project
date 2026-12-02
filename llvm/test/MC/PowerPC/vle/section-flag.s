## The "v" section flag sets SHF_PPC_VLE, which marks sections that hold VLE
## instructions (VLE Programming Interface Manual, Rev. 1, section 2.2.2).
## The flag letter follows GNU as.

# RUN: llvm-mc -triple=powerpc %s | FileCheck %s --check-prefix=ASM
# RUN: llvm-mc -triple=powerpc -filetype=obj %s -o %t.o
# RUN: llvm-readobj -S %t.o | FileCheck %s --check-prefix=OBJ
# RUN: not llvm-mc -triple=powerpc64 %s -o /dev/null 2>&1 | \
# RUN:   FileCheck %s --check-prefix=ERR --implicit-check-not=error:
# RUN: not llvm-mc -triple=powerpcle %s -o /dev/null 2>&1 | \
# RUN:   FileCheck %s --check-prefix=ERR --implicit-check-not=error:

# ASM: .section .text_vle,"axv",@progbits
# ERR: {{.*}}.s:[[# @LINE+1]]:25: error: unknown flag
.section .text_vle,"axv",@progbits

# OBJ:      Name: .text_vle
# OBJ-NEXT: Type: SHT_PROGBITS
# OBJ-NEXT: Flags [ (0x10000006)
# OBJ-NEXT:   SHF_ALLOC (0x2)
# OBJ-NEXT:   SHF_EXECINSTR (0x4)
# OBJ-NEXT:   SHF_PPC_VLE (0x10000000)
# OBJ-NEXT: ]
