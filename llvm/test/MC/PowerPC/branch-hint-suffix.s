## A '+' or '-' attached to a mnemonic is a branch prediction hint. After a
## space it starts the first operand, which VLE instructions such as e_stmvgprw
## and e_b can need.

# RUN: llvm-mc -triple=powerpc -show-encoding %s | FileCheck %s
# RUN: llvm-mc -triple=powerpc -mcpu=e200z4 -mattr=+vle -show-encoding \
# RUN:   --defsym=VLE=1 %s | FileCheck %s --check-prefix=VLE

.ifndef VLE
# CHECK: beq- 0, {{.*}} # encoding: [0x41,0xc2,
beq- 0, .+8
# CHECK: bdnz+ {{.*}} # encoding: [0x43,0x20,
bdnz+ .+8
.else
# VLE: e_stmvgprw -8(1) # encoding: [0x18,0x01,0x11,0xf8]
e_stmvgprw -8(1)
# VLE: e_b .-8 # encoding: [0x79,0xff,0xff,0xf8]
e_b -8
# VLE: se_b .+4 # encoding: [0xe8,0x02]
se_b +4
.endif
