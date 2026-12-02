## 32-bit VLE instructions in the D, D8, SCI8, M, X and XL forms. The expected
## encodings follow the VLE Programming Environments Manual (VLEPEM), Rev. 0,
## Appendix A and Table B-3. SCI8 values print as signed 32-bit numbers.

# RUN: llvm-mc -triple=powerpc -mattr=+vle -show-encoding %s | FileCheck %s
# RUN: llvm-mc -triple=powerpc -mattr=+vle -filetype=obj %s | \
# RUN:   llvm-objdump -d --mattr=+vle --no-show-raw-insn - | \
# RUN:   FileCheck %s --check-prefix=DIS

## D form: VLEPEM Table B-3 30000000-5C000000.
# CHECK: e_lbz 3, 0(4) # encoding: [0x30,0x64,0x00,0x00]
# DIS: e_lbz 3, 0(4)
e_lbz 3, 0(4)
# CHECK: e_lbz 31, -32768(1) # encoding: [0x33,0xe1,0x80,0x00]
# DIS: e_lbz 31, -32768(1)
e_lbz 31, -32768(1)
# CHECK: e_stb 0, 32767(31) # encoding: [0x34,0x1f,0x7f,0xff]
# DIS: e_stb 0, 32767(31)
e_stb 0, 32767(31)
# CHECK: e_lha 5, -2(6) # encoding: [0x38,0xa6,0xff,0xfe]
# DIS: e_lha 5, -2(6)
e_lha 5, -2(6)
# CHECK: e_lwz 7, 4(0) # encoding: [0x50,0xe0,0x00,0x04]
# DIS: e_lwz 7, 4(0)
e_lwz 7, 4(0)
# CHECK: e_stw 8, 8(9) # encoding: [0x55,0x09,0x00,0x08]
# DIS: e_stw 8, 8(9)
e_stw 8, 8(9)
# CHECK: e_lhz 10, 10(11) # encoding: [0x59,0x4b,0x00,0x0a]
# DIS: e_lhz 10, 10(11)
e_lhz 10, 10(11)
# CHECK: e_sth 12, -12(13) # encoding: [0x5d,0x8d,0xff,0xf4]
# DIS: e_sth 12, -12(13)
e_sth 12, -12(13)

## D8 form: VLEPEM A.12, Table B-3 18000000-18000900.
# CHECK: e_lbzu 3, -128(4) # encoding: [0x18,0x64,0x00,0x80]
# DIS: e_lbzu 3, -128(4)
e_lbzu 3, -128(4)
# CHECK: e_lhzu 5, 127(6) # encoding: [0x18,0xa6,0x01,0x7f]
# DIS: e_lhzu 5, 127(6)
e_lhzu 5, 127(6)
# CHECK: e_lwzu 7, 4(8) # encoding: [0x18,0xe8,0x02,0x04]
# DIS: e_lwzu 7, 4(8)
e_lwzu 7, 4(8)
# CHECK: e_lhau 9, -2(10) # encoding: [0x19,0x2a,0x03,0xfe]
# DIS: e_lhau 9, -2(10)
e_lhau 9, -2(10)
# CHECK: e_stbu 11, 1(12) # encoding: [0x19,0x6c,0x04,0x01]
# DIS: e_stbu 11, 1(12)
e_stbu 11, 1(12)
# CHECK: e_sthu 13, 2(14) # encoding: [0x19,0xae,0x05,0x02]
# DIS: e_sthu 13, 2(14)
e_sthu 13, 2(14)
# CHECK: e_stwu 1, -16(1) # encoding: [0x18,0x21,0x06,0xf0]
# DIS: e_stwu 1, -16(1)
e_stwu 1, -16(1)
# CHECK: e_lmw 29, -12(1) # encoding: [0x1b,0xa1,0x08,0xf4]
# DIS: e_lmw 29, -12(1)
e_lmw 29, -12(1)
# CHECK: e_stmw 14, 8(0) # encoding: [0x19,0xc0,0x09,0x08]
# DIS: e_stmw 14, 8(0)
e_stmw 14, 8(0)

## D form e_add16i: VLEPEM Table B-3 1C000000.
# CHECK: e_add16i 3, 0, -32768 # encoding: [0x1c,0x60,0x80,0x00]
# DIS: e_add16i 3, 0, -32768
e_add16i 3, 0, -32768
# CHECK: e_add16i 31, 1, 32767 # encoding: [0x1f,0xe1,0x7f,0xff]
# DIS: e_add16i 31, 1, 32767
e_add16i 31, 1, 32767

## SCI8 form: VLEPEM A.16, Table 3-2, Table B-3 18008000-1800E000.
# CHECK: e_addi 3, 4, 0 # encoding: [0x18,0x64,0x80,0x00]
# DIS: e_addi 3, 4, 0
e_addi 3, 4, 0
# CHECK: e_addi 3, 4, -1 # encoding: [0x18,0x64,0x84,0xff]
# DIS: e_addi 3, 4, -1
e_addi 3, 4, -1
# CHECK: e_addi. 3, 4, 256 # encoding: [0x18,0x64,0x89,0x01]
# DIS: e_addi. 3, 4, 256
e_addi. 3, 4, 256
# CHECK: e_addic 5, 6, -65281 # encoding: [0x18,0xa6,0x95,0x00]
# DIS: e_addic 5, 6, -65281
e_addic 5, 6, -65281
# CHECK: e_addic. 5, 6, 16711680 # encoding: [0x18,0xa6,0x9a,0xff]
# DIS: e_addic. 5, 6, 16711680
e_addic. 5, 6, 16711680
# CHECK: e_mulli 7, 8, 3 # encoding: [0x18,0xe8,0xa0,0x03]
# DIS: e_mulli 7, 8, 3
e_mulli 7, 8, 3
# CHECK: e_subfic 9, 10, -16777216 # encoding: [0x19,0x2a,0xb3,0xff]
# DIS: e_subfic 9, 10, -16777216
e_subfic 9, 10, -16777216
# CHECK: e_subfic. 9, 10, 255 # encoding: [0x19,0x2a,0xb8,0xff]
# DIS: e_subfic. 9, 10, 255
e_subfic. 9, 10, 255
# CHECK: e_andi 3, 4, 255 # encoding: [0x18,0x83,0xc0,0xff]
# DIS: e_andi 3, 4, 255
e_andi 3, 4, 255
# CHECK: e_andi. 3, 4, -256 # encoding: [0x18,0x83,0xcc,0x00]
# DIS: e_andi. 3, 4, -256
e_andi. 3, 4, -256
# CHECK: e_ori 3, 4, 0 # encoding: [0x18,0x83,0xd0,0x00]
# DIS: e_ori 3, 4, 0
e_ori 3, 4, 0
# CHECK: e_ori. 3, 4, 65280 # encoding: [0x18,0x83,0xd9,0xff]
# DIS: e_ori. 3, 4, 65280
e_ori. 3, 4, 65280
# CHECK: e_xori 3, 4, -65281 # encoding: [0x18,0x83,0xe5,0x00]
# DIS: e_xori 3, 4, -65281
e_xori 3, 4, -65281
# CHECK: e_xori. 3, 4, 1 # encoding: [0x18,0x83,0xe8,0x01]
# DIS: e_xori. 3, 4, 1
e_xori. 3, 4, 1

## SCI8 compares (BF32 names CR0-CR3) and X-form halfword compares: VLEPEM Table B-3 1800A800, 1880A800, 7C00001C, 7C00005C.
# CHECK: e_cmpi 0, 4, 0 # encoding: [0x18,0x04,0xa8,0x00]
# DIS: e_cmpi 0, 4, 0
e_cmpi 0, 4, 0
# CHECK: e_cmpi 3, 4, -2 # encoding: [0x18,0x64,0xac,0xfe]
# DIS: e_cmpi 3, 4, -2
e_cmpi 3, 4, -2
# CHECK: e_cmpli 1, 4, 255 # encoding: [0x18,0xa4,0xa8,0xff]
# DIS: e_cmpli 1, 4, 255
e_cmpli 1, 4, 255
# CHECK: e_cmpli 2, 31, -1 # encoding: [0x18,0xdf,0xac,0xff]
# DIS: e_cmpli 2, 31, -1
e_cmpli 2, 31, -1
# CHECK: e_cmph 0, 3, 4 # encoding: [0x7c,0x03,0x20,0x1c]
# DIS: e_cmph 0, 3, 4
e_cmph 0, 3, 4
# CHECK: e_cmph 7, 5, 6 # encoding: [0x7f,0x85,0x30,0x1c]
# DIS: e_cmph 7, 5, 6
e_cmph 7, 5, 6
# CHECK: e_cmphl 5, 7, 8 # encoding: [0x7e,0x87,0x40,0x5c]
# DIS: e_cmphl 5, 7, 8
e_cmphl 5, 7, 8

## M form: VLEPEM A.15, Table B-3 74000000, 74000001.
# CHECK: e_rlwimi 3, 4, 0, 1, 2 # encoding: [0x74,0x83,0x00,0x44]
# DIS: e_rlwimi 3, 4, 0, 1, 2
e_rlwimi 3, 4, 0, 1, 2
# CHECK: e_rlwinm 5, 6, 31, 0, 31 # encoding: [0x74,0xc5,0xf8,0x3f]
# DIS: e_rlwinm 5, 6, 31, 0, 31
e_rlwinm 5, 6, 31, 0, 31

## X form shifts and rotates: VLEPEM Table B-3 7C000070-7C000470.
# CHECK: e_slwi 3, 4, 5 # encoding: [0x7c,0x83,0x28,0x70]
# DIS: e_slwi 3, 4, 5
e_slwi 3, 4, 5
# CHECK: e_slwi. 3, 4, 31 # encoding: [0x7c,0x83,0xf8,0x71]
# DIS: e_slwi. 3, 4, 31
e_slwi. 3, 4, 31
# CHECK: e_rlw 3, 4, 5 # encoding: [0x7c,0x83,0x2a,0x30]
# DIS: e_rlw 3, 4, 5
e_rlw 3, 4, 5
# CHECK: e_rlw. 6, 7, 8 # encoding: [0x7c,0xe6,0x42,0x31]
# DIS: e_rlw. 6, 7, 8
e_rlw. 6, 7, 8
# CHECK: e_rlwi 3, 4, 5 # encoding: [0x7c,0x83,0x2a,0x70]
# DIS: e_rlwi 3, 4, 5
e_rlwi 3, 4, 5
# CHECK: e_rlwi. 3, 4, 0 # encoding: [0x7c,0x83,0x02,0x71]
# DIS: e_rlwi. 3, 4, 0
e_rlwi. 3, 4, 0
# CHECK: e_srwi 3, 4, 5 # encoding: [0x7c,0x83,0x2c,0x70]
# DIS: e_srwi 3, 4, 5
e_srwi 3, 4, 5
# CHECK: e_srwi. 3, 4, 1 # encoding: [0x7c,0x83,0x0c,0x71]
# DIS: e_srwi. 3, 4, 1
e_srwi. 3, 4, 1

## XL form: VLEPEM Table B-3 7C000020-7C000382.
# CHECK: e_mcrf 0, 7 # encoding: [0x7c,0x1c,0x00,0x20]
# DIS: e_mcrf 0, 7
e_mcrf 0, 7
# CHECK: e_mcrf 4, 3 # encoding: [0x7e,0x0c,0x00,0x20]
# DIS: e_mcrf 4, 3
e_mcrf 4, 3
# CHECK: e_crnor 0, 1, 2 # encoding: [0x7c,0x01,0x10,0x42]
# DIS: e_crnor 0, 1, 2
e_crnor 0, 1, 2
# CHECK: e_crandc 3, 4, 5 # encoding: [0x7c,0x64,0x29,0x02]
# DIS: e_crandc 3, 4, 5
e_crandc 3, 4, 5
# CHECK: e_crxor 6, 6, 6 # encoding: [0x7c,0xc6,0x31,0x82]
# DIS: e_crxor 6, 6, 6
e_crxor 6, 6, 6
# CHECK: e_crnand 31, 30, 29 # encoding: [0x7f,0xfe,0xe9,0xc2]
# DIS: e_crnand 31, 30, 29
e_crnand 31, 30, 29
# CHECK: e_crand 8, 9, 10 # encoding: [0x7d,0x09,0x52,0x02]
# DIS: e_crand 8, 9, 10
e_crand 8, 9, 10
# CHECK: e_creqv 11, 12, 13 # encoding: [0x7d,0x6c,0x6a,0x42]
# DIS: e_creqv 11, 12, 13
e_creqv 11, 12, 13
# CHECK: e_crorc 14, 15, 16 # encoding: [0x7d,0xcf,0x83,0x42]
# DIS: e_crorc 14, 15, 16
e_crorc 14, 15, 16
# CHECK: e_cror 17, 18, 19 # encoding: [0x7e,0x32,0x9b,0x82]
# DIS: e_cror 17, 18, 19
e_cror 17, 18, 19
