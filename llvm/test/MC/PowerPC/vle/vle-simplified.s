## VLE simplified mnemonics (VLE Programming Interface Manual (VLEPIM), Rev. 1,
## Appendix A and Table A-23). They print as the instructions they stand for.

# RUN: llvm-mc -triple=powerpc -mattr=+vle -show-encoding %s | FileCheck %s
# RUN: not llvm-mc -triple=powerpc -mattr=+vle --defsym=ERR=1 %s 2>&1 | \
# RUN:   FileCheck %s --check-prefix=ERR --implicit-check-not=error:

.ifndef ERR

## Rotate, shift, insert and extract (VLEPIM Table A-23): e_rlwinm and e_rlwimi forms.
# CHECK: e_rlwinm 3, 4, 5, 0, 31 # encoding: [0x74,0x83,0x28,0x3f]
e_rotlwi 3, 4, 5
# CHECK: e_rlwinm 3, 4, 27, 0, 31 # encoding: [0x74,0x83,0xd8,0x3f]
e_rotrwi 3, 4, 5
# CHECK: e_rlwinm 3, 4, 0, 0, 31 # encoding: [0x74,0x83,0x00,0x3f]
e_rotrwi 3, 4, 0
# CHECK: e_rlwinm 3, 4, 0, 8, 31 # encoding: [0x74,0x83,0x02,0x3f]
e_clrlwi 3, 4, 8
# CHECK: e_rlwinm 3, 4, 0, 0, 23 # encoding: [0x74,0x83,0x00,0x2f]
e_clrrwi 3, 4, 8
# CHECK: e_rlwinm 3, 4, 4, 0, 7 # encoding: [0x74,0x83,0x20,0x0f]
e_extlwi 3, 4, 8, 4
# CHECK: e_rlwinm 3, 4, 12, 24, 31 # encoding: [0x74,0x83,0x66,0x3f]
e_extrwi 3, 4, 8, 4
# CHECK: e_rlwimi 3, 4, 28, 4, 11 # encoding: [0x74,0x83,0xe1,0x16]
e_inslwi 3, 4, 8, 4
# CHECK: e_rlwimi 3, 4, 20, 4, 11 # encoding: [0x74,0x83,0xa1,0x16]
e_insrwi 3, 4, 8, 4
# CHECK: e_rlwinm 3, 4, 4, 4, 27 # encoding: [0x74,0x83,0x21,0x37]
e_clrlslwi 3, 4, 8, 4

## Subtract immediate (VLEPIM A.2.1, Table A-1): the add immediate forms with the value negated.
# CHECK: e_add16i 3, 4, -100 # encoding: [0x1c,0x64,0xff,0x9c]
e_sub16i 3, 4, 100
# CHECK: e_add16i 3, 4, 32767 # encoding: [0x1c,0x64,0x7f,0xff]
e_sub16i 3, 4, -32767
# CHECK: e_add2i. 5, -1 # encoding: [0x73,0xe5,0x8f,0xff]
e_sub2i. 5, 1
# CHECK: e_add2is 5, -1 # encoding: [0x73,0xe5,0x97,0xff]
e_sub2is 5, 1
# CHECK: e_addi 3, 4, -1 # encoding: [0x18,0x64,0x84,0xff]
e_subi 3, 4, 1
# CHECK: e_addi 3, 4, 255 # encoding: [0x18,0x64,0x80,0xff]
e_subi 3, 4, -255
# CHECK: e_addic 3, 4, -256 # encoding: [0x18,0x64,0x94,0x00]
e_subic 3, 4, 256
# CHECK: e_addic. 3, 4, -1 # encoding: [0x18,0x64,0x9c,0xff]
e_subic. 3, 4, 1

## Compare word (VLEPIM A.6, Table A-18): without a field or with cr0 the 16-bit
## immediate forms, otherwise the SCI8 forms. GNU as instead always uses
## e_cmpi/e_cmpli and rejects the forms without a field.
# CHECK: e_cmp16i 3, 100 # encoding: [0x70,0x03,0x98,0x64]
e_cmpwi 3, 100
# CHECK: e_cmp16i 3, 1000 # encoding: [0x70,0x03,0x9b,0xe8]
e_cmpwi 0, 3, 1000
# CHECK: e_cmpi 3, 3, 100 # encoding: [0x18,0x63,0xa8,0x64]
e_cmpwi 3, 3, 100
# CHECK: e_cmpl16i 3, 65535 # encoding: [0x73,0xe3,0xaf,0xff]
e_cmplwi 3, 65535
# CHECK: e_cmpli 2, 3, 255 # encoding: [0x18,0xc3,0xa8,0xff]
e_cmplwi 2, 3, 255

## Load address (VLEPIM A.9.2): e_add16i.
# CHECK: e_add16i 3, 4, 8 # encoding: [0x1c,0x64,0x00,0x08]
e_la 3, 8(4)
# CHECK: e_add16i 3, 0, -4 # encoding: [0x1c,0x60,0xff,0xfc]
e_la 3, -4(0)
.else
## Operand constraints of Table A-23: n > 0 and the field within the word.
# ERR: [[#@LINE+1]]:1: error: invalid operand for instruction
e_extlwi 3, 4, 0, 4
# ERR: [[#@LINE+1]]:1: error: invalid operand for instruction
e_extrwi 3, 4, 8, 30
# ERR: [[#@LINE+1]]:1: error: invalid operand for instruction
e_inslwi 3, 4, 8, 25
# ERR: [[#@LINE+1]]:1: error: invalid operand for instruction
e_clrlslwi 3, 4, 4, 8
## The negated value must fit the add immediate form.
# ERR: [[#@LINE+1]]:1: error: invalid operand for instruction
e_subi 3, 4, 0x1234
# ERR: [[#@LINE+1]]:1: error: invalid operand for instruction
e_sub16i 3, 4, -32768
# ERR: [[#@LINE+1]]:1: error: invalid operand for instruction
e_subi 3, 4, x
## cr1-cr3 need an SCI8 value; cr0 a 16-bit one.
# ERR: [[#@LINE+1]]:15: error: invalid operand for instruction
e_cmpwi 1, 3, 1000
# ERR: [[#@LINE+1]]:15: error: invalid operand for instruction
e_cmpwi 0, 3, 40000
# ERR: [[#@LINE+1]]:13: error: invalid operand for instruction
e_cmplwi 3, -1
.endif
