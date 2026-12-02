## Register operands that the 16-bit VLE formats cannot encode (VLE Programming
## Environments Manual, Rev. 0, Table A-1): RX, RY and RZ name GPR0-GPR7 and
## GPR24-GPR31, and ARX and ARY name GPR8-GPR23.

# RUN: not llvm-mc -triple=powerpc -mattr=+vle %s 2>&1 | \
# RUN:   FileCheck %s --implicit-check-not=error:
# RUN: echo "se_blr" | not llvm-mc -triple=powerpc 2>&1 | \
# RUN:   FileCheck %s --check-prefix=NOVLE

# CHECK: [[#@LINE+1]]:7: error: invalid operand for instruction
se_mr 8, 3
# CHECK: [[#@LINE+1]]:11: error: invalid operand for instruction
se_add 3, 23
# CHECK: [[#@LINE+1]]:8: error: invalid operand for instruction
se_not 16
# CHECK: [[#@LINE+1]]:9: error: invalid operand for instruction
se_mtar 3, 4
# CHECK: [[#@LINE+1]]:9: error: invalid operand for instruction
se_mtar 24, 4
# CHECK: [[#@LINE+1]]:12: error: invalid operand for instruction
se_mfar 3, 24
# CHECK: [[#@LINE+1]]:12: error: invalid operand for instruction
se_mfar 3, 7

## The VLE instructions need the vle feature.
# NOVLE: error: instruction use requires an option to be enabled
