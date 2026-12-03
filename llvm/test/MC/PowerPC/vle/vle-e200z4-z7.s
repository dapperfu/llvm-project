## Instructions that the e200z4 and e200z7 add to VLE: Volatile Context
## Save/Restore (e200z4 RM 3.15, Table 3-4; e200z7 RM 3.14) and Debug Notify
## Halt (e200z4 RM 3.11.1; e200z7 RM 3.10.1; Power ISA 2.07B, dnh).

# RUN: llvm-mc -triple=powerpc -mcpu=e200z4 -mattr=+vle -show-encoding %s | \
# RUN:   FileCheck %s
# RUN: llvm-mc -triple=powerpc -mcpu=e200z7 -mattr=+vle -show-encoding %s | \
# RUN:   FileCheck %s
# RUN: llvm-mc -triple=powerpc -mcpu=e200z4 -mattr=+vle -filetype=obj %s | \
# RUN:   llvm-objdump -d --mcpu=e200z4 --mattr=+vle --no-show-raw-insn - | \
# RUN:   FileCheck %s --check-prefix=DIS
## The other cores do not have them.
# RUN: not llvm-mc -triple=powerpc -mcpu=e200z3 -mattr=+vle %s 2>&1 | \
# RUN:   FileCheck %s --check-prefix=NOEXT

# NOEXT: error: instruction use requires an option to be enabled

## D8 form with bits 6:10 selecting the register set and XO 0x10 or 0x11.
# CHECK: e_lmvgprw 8(1) # encoding: [0x18,0x01,0x10,0x08]
# DIS: e_lmvgprw 8(1)
e_lmvgprw 8(1)
# CHECK: e_stmvgprw -8(1) # encoding: [0x18,0x01,0x11,0xf8]
# DIS: e_stmvgprw -8(1)
e_stmvgprw -8(1)
# CHECK: e_lmvsprw 0(1) # encoding: [0x18,0x21,0x10,0x00]
# DIS: e_lmvsprw 0(1)
e_lmvsprw 0(1)
# CHECK: e_stmvsprw 4(1) # encoding: [0x18,0x21,0x11,0x04]
# DIS: e_stmvsprw 4(1)
e_stmvsprw 4(1)
# CHECK: e_lmvsrrw 12(31) # encoding: [0x18,0x9f,0x10,0x0c]
# DIS: e_lmvsrrw 12(31)
e_lmvsrrw 12(31)
# CHECK: e_stmvsrrw 0(1) # encoding: [0x18,0x81,0x11,0x00]
# DIS: e_stmvsrrw 0(1)
e_stmvsrrw 0(1)
# CHECK: e_lmvcsrrw 0(1) # encoding: [0x18,0xa1,0x10,0x00]
# DIS: e_lmvcsrrw 0(1)
e_lmvcsrrw 0(1)
# CHECK: e_stmvcsrrw 0(1) # encoding: [0x18,0xa1,0x11,0x00]
# DIS: e_stmvcsrrw 0(1)
e_stmvcsrrw 0(1)
# CHECK: e_lmvdsrrw 0(1) # encoding: [0x18,0xc1,0x10,0x00]
# DIS: e_lmvdsrrw 0(1)
e_lmvdsrrw 0(1)
# CHECK: e_stmvdsrrw 0(1) # encoding: [0x18,0xc1,0x11,0x00]
# DIS: e_stmvdsrrw 0(1)
e_stmvdsrrw 0(1)
# CHECK: e_lmvmcsrrw -128(1) # encoding: [0x18,0xe1,0x10,0x80]
# DIS: e_lmvmcsrrw -128(1)
e_lmvmcsrrw -128(1)
# CHECK: e_stmvmcsrrw 127(1) # encoding: [0x18,0xe1,0x11,0x7f]
# DIS: e_stmvmcsrrw 127(1)
e_stmvmcsrrw 127(1)

## e_dnh: DUI in bits 6:10, the 10-bit DUIS in bits 11:20 and XO 97.
# CHECK: e_dnh 1, 2 # encoding: [0x7c,0x20,0x10,0xc2]
# DIS: e_dnh 1, 2
e_dnh 1, 2
# CHECK: e_dnh 31, 1023 # encoding: [0x7f,0xff,0xf8,0xc2]
# DIS: e_dnh 31, 1023
e_dnh 31, 1023
# CHECK: se_dnh # encoding: [0x00,0x0f]
# DIS: se_dnh
se_dnh
