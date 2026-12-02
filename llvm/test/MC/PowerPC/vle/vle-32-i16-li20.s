## 32-bit VLE instructions in the I16A, I16L and LI20 forms, whose immediates
## are split across the instruction. The expected encodings follow the VLE
## Programming Environments Manual (VLEPEM), Rev. 0, Appendix A and Table B-3.

# RUN: llvm-mc -triple=powerpc -mattr=+vle -show-encoding %s | FileCheck %s
# RUN: llvm-mc -triple=powerpc -mattr=+vle -filetype=obj %s | \
# RUN:   llvm-objdump -d --mattr=+vle --no-show-raw-insn - | \
# RUN:   FileCheck %s --check-prefix=DIS

## I16A form: VLEPEM A.13, Table B-3 70008800-7000B800; SI/UI bits 0:4 are in bits 6:10.
# CHECK: e_add2i. 3, -32768 # encoding: [0x72,0x03,0x88,0x00]
# DIS: e_add2i. 3, -32768
e_add2i. 3, -32768
# CHECK: e_add2i. 31, 32767 # encoding: [0x71,0xff,0x8f,0xff]
# DIS: e_add2i. 31, 32767
e_add2i. 31, 32767
# CHECK: e_add2is 4, 1 # encoding: [0x70,0x04,0x90,0x01]
# DIS: e_add2is 4, 1
e_add2is 4, 1
# CHECK: e_cmp16i 5, -1 # encoding: [0x73,0xe5,0x9f,0xff]
# DIS: e_cmp16i 5, -1
e_cmp16i 5, -1
# CHECK: e_mull2i 6, 1000 # encoding: [0x70,0x06,0xa3,0xe8]
# DIS: e_mull2i 6, 1000
e_mull2i 6, 1000
# CHECK: e_cmpl16i 7, 65535 # encoding: [0x73,0xe7,0xaf,0xff]
# DIS: e_cmpl16i 7, 65535
e_cmpl16i 7, 65535
# CHECK: e_cmph16i 8, -2 # encoding: [0x73,0xe8,0xb7,0xfe]
# DIS: e_cmph16i 8, -2
e_cmph16i 8, -2
# CHECK: e_cmphl16i 9, 32768 # encoding: [0x72,0x09,0xb8,0x00]
# DIS: e_cmphl16i 9, 32768
e_cmphl16i 9, 32768

## I16L form: VLEPEM A.14, Table B-3 7000C000-7000E800; UI bits 0:4 are in bits 11:15.
# CHECK: e_or2i 10, 43981 # encoding: [0x71,0x55,0xc3,0xcd]
# DIS: e_or2i 10, 43981
e_or2i 10, 43981
# CHECK: e_and2i. 11, 2047 # encoding: [0x71,0x60,0xcf,0xff]
# DIS: e_and2i. 11, 2047
e_and2i. 11, 2047
# CHECK: e_or2is 12, 63488 # encoding: [0x71,0x9f,0xd0,0x00]
# DIS: e_or2is 12, 63488
e_or2is 12, 63488
# CHECK: e_lis 13, 4660 # encoding: [0x71,0xa2,0xe2,0x34]
# DIS: e_lis 13, 4660
e_lis 13, 4660
# CHECK: e_lis 0, 65535 # encoding: [0x70,0x1f,0xe7,0xff]
# DIS: e_lis 0, 65535
e_lis 0, 65535
# CHECK: e_and2is. 14, 1 # encoding: [0x71,0xc0,0xe8,0x01]
# DIS: e_and2is. 14, 1
e_and2is. 14, 1

## LI20 form: VLEPEM A.17, Table B-3 70000000.
# CHECK: e_li 3, 0 # encoding: [0x70,0x60,0x00,0x00]
# DIS: e_li 3, 0
e_li 3, 0
# CHECK: e_li 3, -1 # encoding: [0x70,0x7f,0x7f,0xff]
# DIS: e_li 3, -1
e_li 3, -1
# CHECK: e_li 31, 524287 # encoding: [0x73,0xff,0x3f,0xff]
# DIS: e_li 31, 524287
e_li 31, 524287
# CHECK: e_li 4, -524288 # encoding: [0x70,0x80,0x40,0x00]
# DIS: e_li 4, -524288
e_li 4, -524288
# CHECK: e_li 5, 46605 # encoding: [0x70,0xb6,0x06,0x0d]
# DIS: e_li 5, 46605
e_li 5, 46605

## e_add16i with the operand that also takes @sda21.
# CHECK: e_add16i 3, 0, 1 # encoding: [0x1c,0x60,0x00,0x01]
# DIS: e_add16i 3, 0, 1
e_add16i 3, 0, 1
