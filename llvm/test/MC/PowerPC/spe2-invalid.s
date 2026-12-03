# RUN: not llvm-mc -triple powerpc-unknown-eabi -mattr=+spe2 %s 2>&1 \
# RUN:   | FileCheck %s
# RUN: not llvm-mc -triple powerpc-unknown-eabi -mattr=+spe %s 2>&1 \
# RUN:   | FileCheck --check-prefix=NOSPE2 %s
# RUN: not llvm-mc -triple powerpc-unknown-eabi -mcpu=e200z4 %s 2>&1 \
# RUN:   | FileCheck --check-prefix=NOSPE2 %s

# SPE2 instructions need -mattr=+spe2 (or -mcpu=e200z7).
# CHECK-NOT: [[@LINE+2]]:{{[0-9]+}}: error
# NOSPE2: [[@LINE+1]]:1: error: instruction use requires an option to be enabled
evaddb 1, 2, 3
# NOSPE2: [[@LINE+1]]:1: error: instruction use requires an option to be enabled
evdotpwcssiaaw 1, 2, 3
# NOSPE2: [[@LINE+1]]:1: error: instruction use requires an option to be enabled
evseteqb. 1, 2, 3
# NOSPE2: [[@LINE+1]]:1: error: instruction use requires an option to be enabled
evrndwh 1, 2

# Update forms: a displacement of 0 is illegal (SPE2PIM 3.2.2).
# CHECK: [[@LINE+1]]:11: error: invalid operand for instruction
evlddu 1, 0(2)
# CHECK: [[@LINE+1]]:17: error: invalid operand for instruction
evlbbsplatbu 1, 0(2)
# CHECK: [[@LINE+1]]:13: error: invalid operand for instruction
evstwhou 1, 0(2)

# Displacements are scaled by the access size and fit in 5 bits.
# CHECK: [[@LINE+1]]:11: error: invalid operand for instruction
evldbu 1, 4(2)
# CHECK: [[@LINE+1]]:11: error: invalid operand for instruction
evldbu 1, 256(2)
# CHECK: [[@LINE+1]]:16: error: invalid operand for instruction
evlbbsplatb 1, 32(2)

# The evxtrd offset is 1-7 (SPE2PIM p. 3-957).
# CHECK: [[@LINE+1]]:17: error: invalid operand for instruction
evxtrd 1, 2, 3, 0
# CHECK: [[@LINE+1]]:17: error: invalid operand for instruction
evxtrd 1, 2, 3, 8

# Literal ranges: 5-bit signed, 2-bit and 3-bit unsigned.
# CHECK: [[@LINE+1]]:14: error: invalid operand for instruction
evsplatib 1, 16
# CHECK: [[@LINE+1]]:14: error: invalid operand for instruction
evsplatib 1, -17
# CHECK: [[@LINE+1]]:16: error: invalid operand for instruction
evsplath 1, 2, 4
# CHECK: [[@LINE+1]]:14: error: invalid operand for instruction
evinsb 1, 2, 8, 0

# Modify forms: rA holds the mode and index and must not be r0 (SPE2PIM 3.2.3).
# CHECK: [[@LINE+1]]:12: error: invalid operand for instruction
evlddmx 1, 0, 3
# CHECK: [[@LINE+1]]:13: error: invalid operand for instruction
evstddmx 1, 0, 3
