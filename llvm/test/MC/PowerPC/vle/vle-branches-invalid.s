## Invalid VLE branch operands (VLE Programming Environments Manual, Rev. 0,
## 2.3.2 and Table 3-2; VLE Programming Interface Manual, Rev. 1, A.5.2).

# RUN: not llvm-mc -triple=powerpc -mattr=+vle %s 2>&1 | \
# RUN:   FileCheck %s --implicit-check-not=error:
# RUN: not llvm-mc -triple=powerpc -mattr=+vle -filetype=obj --defsym=OBJ=1 \
# RUN:   %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=FIXUP \
# RUN:     --implicit-check-not=error:

.ifndef OBJ
## The 16-bit forms test CR0 only.
# CHECK: [[#@LINE+1]]:8: error: invalid operand for instruction
se_beq 1, x
# CHECK: [[#@LINE+1]]:10: error: invalid operand for instruction
se_bc 1, 4, x
## The 32-bit forms test CR0-CR3.
# CHECK: [[#@LINE+1]]:10: error: invalid operand for instruction
e_beq 4, x
# CHECK: [[#@LINE+1]]:9: error: invalid operand for instruction
e_bc 1, 16, x
## Immediate displacements must be even and in range.
# CHECK: [[#@LINE+1]]:5: error: invalid operand for instruction
e_b 3
# CHECK: [[#@LINE+1]]:6: error: invalid operand for instruction
se_b 256
# CHECK: [[#@LINE+1]]:12: error: invalid operand for instruction
e_bc 1, 2, 32768
.else
a:
  .space 300
# FIXUP: [[#@LINE+1]]:8: error: branch target out of range (-300 not between -256 and 254)
  se_b a
# FIXUP: [[#@LINE+1]]:14: error: branch target out of range (65540 not between -32768 and 32766)
  e_bc 1, 2, b
  .space 0x10000
b:
.endif
