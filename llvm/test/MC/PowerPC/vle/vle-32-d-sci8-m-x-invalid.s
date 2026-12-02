## Out-of-range operands for the 32-bit VLE D, D8, SCI8, M, X and XL forms
## (VLE Programming Environments Manual, Rev. 0, Table 3-2 and Table A-1).

# RUN: not llvm-mc -triple=powerpc -mattr=+vle %s 2>&1 | \
# RUN:   FileCheck %s --implicit-check-not=error:

# CHECK: [[#@LINE+1]]:14: error: invalid operand for instruction
e_addi 3, 4, 0x101

# CHECK: [[#@LINE+1]]:14: error: invalid operand for instruction
e_andi 3, 4, 0xff00ff00

# CHECK: [[#@LINE+1]]:13: error: invalid operand for instruction
e_ori 3, 4, 0x100000000

# CHECK: [[#@LINE+1]]:8: error: invalid operand for instruction
e_cmpi 4, 4, 0

# CHECK: [[#@LINE+1]]:9: error: invalid operand for instruction
e_cmpli 7, 4, 1

# CHECK: [[#@LINE+1]]:11: error: invalid operand for instruction
e_lbzu 3, 128(4)

# CHECK: [[#@LINE+1]]:11: error: invalid operand for instruction
e_stwu 1, -129(1)

# CHECK: [[#@LINE+1]]:11: error: invalid operand for instruction
e_lmw 29, 256(1)

# CHECK: [[#@LINE+1]]:10: error: invalid operand for instruction
e_lbz 3, 32768(4)

# CHECK: [[#@LINE+1]]:16: error: invalid operand for instruction
e_add16i 3, 4, 32768

# CHECK: [[#@LINE+1]]:16: error: invalid operand for instruction
e_rlwinm 3, 4, 32, 0, 0

# CHECK: [[#@LINE+1]]:14: error: invalid operand for instruction
e_slwi 3, 4, 32

# CHECK: [[#@LINE+1]]:9: error: invalid operand for instruction
e_crand 32, 0, 0

## e_li takes only a constant: VLEPIM Rev. 1 defines no relocation for the
## LI20 field other than through e_add16i small-data relocations.
# CHECK: [[#@LINE+1]]:9: error: invalid operand for instruction
e_li 3, x
# CHECK: [[#@LINE+1]]:9: error: invalid operand for instruction
e_li 3, 524288
