# RUN: llvm-mc -triple powerpc-unknown-eabi -mcpu=e200z4 -ppc-asm-full-reg-names \
# RUN:   --show-encoding %s | FileCheck %s

# Register and immediate operands print as such (SPEPEM Table B-1):
# evaddiw rD,rB,UIMM, evsubifw rD,UIMM,rB and evsel rD,rA,rB,crS.

# CHECK: evaddiw r14, r22, 19               # encoding: [0x11,0xd3,0xb2,0x02]
         evaddiw %r14, %r22, 19
# CHECK: evsubifw r14, 19, r22              # encoding: [0x11,0xd3,0xb2,0x06]
         evsubifw %r14, 19, %r22
# CHECK: evsel r1, r2, r3, cr1              # encoding: [0x10,0x22,0x1a,0x79]
         evsel %r1, %r2, %r3, %cr1
