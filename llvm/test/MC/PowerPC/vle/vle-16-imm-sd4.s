## 16-bit VLE instructions in the OIM5, IM5, IM7 and SD4 forms. The expected
## encodings follow the VLE Programming Environments Manual (VLEPEM), Rev. 0,
## Appendix A and Table B-3.

# RUN: llvm-mc -triple=powerpc -mattr=+vle -show-encoding %s | FileCheck %s
# RUN: llvm-mc -triple=powerpc -mattr=+vle -filetype=obj %s | \
# RUN:   llvm-objdump -d --mattr=+vle --no-show-raw-insn - | \
# RUN:   FileCheck %s --check-prefix=DIS

## OIM5 form: VLEPEM A.5, Table B-3 2000-2400; OIMM 1-32 is encoded as 0-31.
# CHECK: se_addi 3, 1 # encoding: [0x20,0x03]
# DIS: se_addi 3, 1
se_addi 3, 1
# CHECK: se_addi 31, 32 # encoding: [0x21,0xff]
# DIS: se_addi 31, 32
se_addi 31, 32
# CHECK: se_cmpli 0, 1 # encoding: [0x22,0x00]
# DIS: se_cmpli 0, 1
se_cmpli 0, 1
# CHECK: se_cmpli 24, 17 # encoding: [0x23,0x08]
# DIS: se_cmpli 24, 17
se_cmpli 24, 17
# CHECK: se_subi 7, 32 # encoding: [0x25,0xf7]
# DIS: se_subi 7, 32
se_subi 7, 32
# CHECK: se_subi. 25, 1 # encoding: [0x26,0x09]
# DIS: se_subi. 25, 1
se_subi. 25, 1

## IM5 form: VLEPEM A.4, Table B-3 2A00-6C00.
# CHECK: se_cmpi 3, 0 # encoding: [0x2a,0x03]
# DIS: se_cmpi 3, 0
se_cmpi 3, 0
# CHECK: se_cmpi 4, 31 # encoding: [0x2b,0xf4]
# DIS: se_cmpi 4, 31
se_cmpi 4, 31
# CHECK: se_bmaski 5, 0 # encoding: [0x2c,0x05]
# DIS: se_bmaski 5, 0
se_bmaski 5, 0
# CHECK: se_bmaski 6, 16 # encoding: [0x2d,0x06]
# DIS: se_bmaski 6, 16
se_bmaski 6, 16
# CHECK: se_andi 7, 31 # encoding: [0x2f,0xf7]
# DIS: se_andi 7, 31
se_andi 7, 31
# CHECK: se_bclri 24, 0 # encoding: [0x60,0x08]
# DIS: se_bclri 24, 0
se_bclri 24, 0
# CHECK: se_bgeni 25, 31 # encoding: [0x63,0xf9]
# DIS: se_bgeni 25, 31
se_bgeni 25, 31
# CHECK: se_bseti 26, 15 # encoding: [0x64,0xfa]
# DIS: se_bseti 26, 15
se_bseti 26, 15
# CHECK: se_btsti 27, 1 # encoding: [0x66,0x1b]
# DIS: se_btsti 27, 1
se_btsti 27, 1
# CHECK: se_srwi 28, 3 # encoding: [0x68,0x3c]
# DIS: se_srwi 28, 3
se_srwi 28, 3
# CHECK: se_srawi 29, 31 # encoding: [0x6b,0xfd]
# DIS: se_srawi 29, 31
se_srawi 29, 31
# CHECK: se_slwi 30, 1 # encoding: [0x6c,0x1e]
# DIS: se_slwi 30, 1
se_slwi 30, 1

## IM7 form: VLEPEM A.6, Table B-3 4800.
# CHECK: se_li 3, 0 # encoding: [0x48,0x03]
# DIS: se_li 3, 0
se_li 3, 0
# CHECK: se_li 31, 127 # encoding: [0x4f,0xff]
# DIS: se_li 31, 127
se_li 31, 127

## SD4 form: VLEPEM A.9, Table B-3 8000-D000; SD4 is scaled by the access size.
# CHECK: se_lbz 3, 0(4) # encoding: [0x80,0x34]
# DIS: se_lbz 3, 0(4)
se_lbz 3, 0(4)
# CHECK: se_lbz 31, 15(24) # encoding: [0x8f,0xf8]
# DIS: se_lbz 31, 15(24)
se_lbz 31, 15(24)
# CHECK: se_stb 0, 7(1) # encoding: [0x97,0x01]
# DIS: se_stb 0, 7(1)
se_stb 0, 7(1)
# CHECK: se_lhz 3, 30(4) # encoding: [0xaf,0x34]
# DIS: se_lhz 3, 30(4)
se_lhz 3, 30(4)
# CHECK: se_sth 5, 2(6) # encoding: [0xb1,0x56]
# DIS: se_sth 5, 2(6)
se_sth 5, 2(6)
# CHECK: se_lwz 7, 60(24) # encoding: [0xcf,0x78]
# DIS: se_lwz 7, 60(24)
se_lwz 7, 60(24)
# CHECK: se_stw 31, 4(0) # encoding: [0xd1,0xf0]
# DIS: se_stw 31, 4(0)
se_stw 31, 4(0)
