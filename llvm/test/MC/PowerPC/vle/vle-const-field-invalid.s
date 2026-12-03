## A symbol in a field that only a constant can fill is an invalid operand
## rather than an assembler abort, in VLE code and in Book E code. mtspr,
## mfspr, mtcrf and wrteei are Book E instructions that VLE code uses (VLE
## Programming Environments Manual, Rev. 0, Table 3-1). No relocation field
## covers their SPRN, FXM or E field (Power Architecture 32-bit ABI
## Supplement 1.0 Embedded, 4.13.1-4.13.3).

# RUN: not llvm-mc -triple=powerpc -mcpu=e200z4 -mattr=+vle -filetype=obj %s \
# RUN:   -o /dev/null 2>&1 | FileCheck %s --implicit-check-not=error:
# RUN: not llvm-mc -triple=powerpc -mcpu=e500 -filetype=obj %s -o /dev/null \
# RUN:   2>&1 | FileCheck %s --implicit-check-not=error:
## The operand is rejected when it is parsed, not when it is encoded.
# RUN: not llvm-mc -triple=powerpc -mcpu=e500 %s -o /dev/null 2>&1 | \
# RUN:   FileCheck %s --implicit-check-not=error:

## CTR is an undefined symbol here, not an SPR number.
# CHECK: [[#@LINE+1]]:7: error: invalid operand for instruction
mtspr CTR, %r1
# CHECK: [[#@LINE+1]]:10: error: invalid operand for instruction
mfspr 3, CTR
# CHECK: [[#@LINE+1]]:7: error: invalid operand for instruction
mtcrf mask, 3
# CHECK: [[#@LINE+1]]:8: error: invalid operand for instruction
wrteei enable

## A symbol defined later is not a constant when the instruction is parsed.
# CHECK: [[#@LINE+1]]:7: error: invalid operand for instruction
mtspr later, 3
.set later, 9

## A symbol defined earlier is.
.set SPRG0, 272
mtspr SPRG0, 3
