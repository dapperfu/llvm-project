## In VLE code the assembler accepts the VLE instructions and the Book E
## instructions whose encoding VLE keeps: the non-VLE rows of Table B-3 of the
## VLE Programming Environments Manual (VLEPEM), Rev. 0 (see also VLEPEM
## 2.2.1 and 2.6). As with GNU as -mvle, the others are rejected.

# RUN: llvm-mc -triple=powerpc -mattr=+vle,+spe -show-encoding %s | \
# RUN:   FileCheck %s
# RUN: not llvm-mc -triple=powerpc -mattr=+vle,+spe --defsym=ERR=1 %s 2>&1 | \
# RUN:   FileCheck %s --check-prefix=ERR --implicit-check-not=error:
## Without VLE the same Book E source assembles.
# RUN: llvm-mc -triple=powerpc -mattr=+spe --defsym=ERR=1 %s -o /dev/null

.ifndef ERR
## Shared integer, storage and system instructions (opcode 31).
# CHECK: add 3, 3, 4 # encoding: [0x7c,0x63,0x22,0x14]
add 3, 3, 4
# CHECK: sub. 3, 5, 4 # encoding: [0x7c,0x64,0x28,0x51]
subf. 3, 4, 5
# CHECK: mr 3, 31 # encoding: [0x7f,0xe3,0xfb,0x78]
mr 3, 31
# CHECK: lwzx 3, 4, 5 # encoding: [0x7c,0x64,0x28,0x2e]
lwzx 3, 4, 5
# CHECK: stwcx. 3, 4, 5 # encoding: [0x7c,0x64,0x29,0x2d]
stwcx. 3, 4, 5
# CHECK: isel 3, 4, 5, 6 # encoding: [0x7c,0x64,0x29,0x9e]
isel 3, 4, 5, 6
# CHECK: mflr 0 # encoding: [0x7c,0x08,0x02,0xa6]
mflr 0
# CHECK: mtcr 3 # encoding: [0x7c,0x6f,0xf1,0x20]
mtcrf 255, 3
# CHECK: sync # encoding: [0x7c,0x00,0x04,0xac]
msync
# CHECK: mbar # encoding: [0x7c,0x00,0x06,0xac]
mbar
## Shared SPE and embedded floating-point instructions (opcode 4).
# CHECK: evaddw 3, 4, 5 # encoding: [0x10,0x64,0x2a,0x00]
evaddw 3, 4, 5
# CHECK: efsadd 3, 4, 5 # encoding: [0x10,0x64,0x2a,0xc0]
efsadd 3, 4, 5

## nop is se_nop (se_or 0, 0), and e_nop is e_ori 0, 0, 0 (VLE Programming
## Interface Manual, Rev. 1, Table A-23).
# CHECK: se_nop # encoding: [0x44,0x00]
nop
# CHECK: se_nop # encoding: [0x44,0x00]
se_nop
# CHECK: e_nop # encoding: [0x18,0x00,0xd0,0x00]
e_nop

## The time base is read with mfspr.
# CHECK: mfspr 3, 268 # encoding: [0x7c,0x6c,0x42,0xa6]
mftb 3
# CHECK: mfspr 4, 269 # encoding: [0x7c,0x8d,0x42,0xa6]
mftbu 4
.else
## Book E instructions that VLE re-encodes or drops.
# ERR: [[#@LINE+1]]:1: error: instruction is not available in VLE code
addi 3, 3, 1
# ERR: [[#@LINE+1]]:1: error: instruction is not available in VLE code
li 3, 1
# ERR: [[#@LINE+1]]:1: error: instruction is not available in VLE code
lwz 3, 0(4)
# ERR: [[#@LINE+1]]:1: error: instruction is not available in VLE code
rlwinm 3, 4, 1, 0, 30
# ERR: [[#@LINE+1]]:1: error: instruction is not available in VLE code
blr
# ERR: [[#@LINE+1]]:1: error: instruction is not available in VLE code
b .+8
# ERR: [[#@LINE+1]]:1: error: instruction is not available in VLE code
sc
# ERR: [[#@LINE+1]]:1: error: instruction is not available in VLE code
rfi
## Opcode 31 instructions that Table B-3 does not list: VLE has no access to
## the FPRs (VLEPEM 2.2.1), and Book E has no tlbie.
# ERR: [[#@LINE+1]]:1: error: instruction is not available in VLE code
lfsx 1, 3, 4
# ERR: [[#@LINE+1]]:1: error: instruction is not available in VLE code
tlbie 4
## Extended mnemonics that expand to a Book E-only instruction.
# ERR: [[#@LINE+1]]:1: error: instruction is not available in VLE code
extlwi 3, 4, 8, 0
.endif
