## Out-of-range operands for the 16-bit VLE OIM5, IM5, IM7 and SD4 forms
## (VLE Programming Environments Manual, Rev. 0, Table 3-2 and Table A-1).

# RUN: not llvm-mc -triple=powerpc -mattr=+vle %s 2>&1 | \
# RUN:   FileCheck %s --implicit-check-not=error:

# CHECK: [[#@LINE+1]]:12: error: invalid operand for instruction
se_addi 3, 0

# CHECK: [[#@LINE+1]]:12: error: invalid operand for instruction
se_addi 3, 33

# CHECK: [[#@LINE+1]]:13: error: invalid operand for instruction
se_cmpli 3, 0

# CHECK: [[#@LINE+1]]:12: error: invalid operand for instruction
se_subi 3, 33

# CHECK: [[#@LINE+1]]:12: error: invalid operand for instruction
se_cmpi 3, 32

# CHECK: [[#@LINE+1]]:14: error: invalid operand for instruction
se_bmaski 3, -1

# CHECK: [[#@LINE+1]]:10: error: invalid operand for instruction
se_li 3, 128

# CHECK: [[#@LINE+1]]:7: error: invalid operand for instruction
se_li 8, 1

# CHECK: [[#@LINE+1]]:11: error: invalid operand for instruction
se_lbz 3, 16(4)

# CHECK: [[#@LINE+1]]:11: error: invalid operand for instruction
se_lhz 3, 31(4)

# CHECK: [[#@LINE+1]]:11: error: invalid operand for instruction
se_lhz 3, 32(4)

# CHECK: [[#@LINE+1]]:11: error: invalid operand for instruction
se_lwz 3, 2(4)

# CHECK: [[#@LINE+1]]:11: error: invalid operand for instruction
se_lwz 3, 64(4)

# CHECK: [[#@LINE+1]]:13: error: invalid operand for instruction
se_stw 3, 0(8)

# CHECK: [[#@LINE+1]]:8: error: invalid operand for instruction
se_stb 8, 0(3)
