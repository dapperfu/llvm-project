## 16-bit VLE instructions in the C, R and RR forms. The expected encodings
## follow the VLE Programming Environments Manual (VLEPEM), Rev. 0, Appendix A
## and Table B-3.

# RUN: llvm-mc -triple=powerpc -mattr=+vle -show-encoding %s | FileCheck %s
# RUN: llvm-mc -triple=powerpc -mattr=+vle -filetype=obj %s | \
# RUN:   llvm-objdump -d --mattr=+vle --no-show-raw-insn - | \
# RUN:   FileCheck %s --check-prefix=DIS

## C form: VLEPEM A.3, Table B-3 0000-000B.
# CHECK: se_illegal # encoding: [0x00,0x00]
# DIS: se_illegal
se_illegal
# CHECK: se_isync # encoding: [0x00,0x01]
# DIS: se_isync
se_isync
# CHECK: se_sc # encoding: [0x00,0x02]
# DIS: se_sc
se_sc
# CHECK: se_blr # encoding: [0x00,0x04]
# DIS: se_blr
se_blr
# CHECK: se_blrl # encoding: [0x00,0x05]
# DIS: se_blrl
se_blrl
# CHECK: se_bctr # encoding: [0x00,0x06]
# DIS: se_bctr
se_bctr
# CHECK: se_bctrl # encoding: [0x00,0x07]
# DIS: se_bctrl
se_bctrl
# CHECK: se_rfi # encoding: [0x00,0x08]
# DIS: se_rfi
se_rfi
# CHECK: se_rfci # encoding: [0x00,0x09]
# DIS: se_rfci
se_rfci
# CHECK: se_rfdi # encoding: [0x00,0x0a]
# DIS: se_rfdi
se_rfdi
# CHECK: se_rfmci # encoding: [0x00,0x0b]
# DIS: se_rfmci
se_rfmci

## R form: VLEPEM A.7, Table B-3 0020-00F0.
# CHECK: se_not 3 # encoding: [0x00,0x23]
# DIS: se_not 3
se_not 3
# CHECK: se_neg 31 # encoding: [0x00,0x3f]
# DIS: se_neg 31
se_neg 31
# CHECK: se_mflr 0 # encoding: [0x00,0x80]
# DIS: se_mflr 0
se_mflr 0
# CHECK: se_mtlr 7 # encoding: [0x00,0x97]
# DIS: se_mtlr 7
se_mtlr 7
# CHECK: se_mfctr 24 # encoding: [0x00,0xa8]
# DIS: se_mfctr 24
se_mfctr 24
# CHECK: se_mtctr 25 # encoding: [0x00,0xb9]
# DIS: se_mtctr 25
se_mtctr 25
# CHECK: se_extzb 4 # encoding: [0x00,0xc4]
# DIS: se_extzb 4
se_extzb 4
# CHECK: se_extsb 5 # encoding: [0x00,0xd5]
# DIS: se_extsb 5
se_extsb 5
# CHECK: se_extzh 6 # encoding: [0x00,0xe6]
# DIS: se_extzh 6
se_extzh 6
# CHECK: se_extsh 30 # encoding: [0x00,0xfe]
# DIS: se_extsh 30
se_extsh 30

## RR form: VLEPEM A.8, Table B-3 0100-4600.
# CHECK: se_mr 3, 31 # encoding: [0x01,0xf3]
# DIS: se_mr 3, 31
se_mr 3, 31
# CHECK: se_mtar 8, 24 # encoding: [0x02,0x80]
# DIS: se_mtar 8, 24
se_mtar 8, 24
# CHECK: se_mtar 23, 7 # encoding: [0x02,0x7f]
# DIS: se_mtar 23, 7
se_mtar 23, 7
# CHECK: se_mfar 0, 8 # encoding: [0x03,0x00]
# DIS: se_mfar 0, 8
se_mfar 0, 8
# CHECK: se_mfar 31, 23 # encoding: [0x03,0xff]
# DIS: se_mfar 31, 23
se_mfar 31, 23
# CHECK: se_add 3, 4 # encoding: [0x04,0x43]
# DIS: se_add 3, 4
se_add 3, 4
# CHECK: se_mullw 5, 6 # encoding: [0x05,0x65]
# DIS: se_mullw 5, 6
se_mullw 5, 6
# CHECK: se_sub 7, 24 # encoding: [0x06,0x87]
# DIS: se_sub 7, 24
se_sub 7, 24
# CHECK: se_subf 25, 26 # encoding: [0x07,0xa9]
# DIS: se_subf 25, 26
se_subf 25, 26
# CHECK: se_cmp 27, 28 # encoding: [0x0c,0xcb]
# DIS: se_cmp 27, 28
se_cmp 27, 28
# CHECK: se_cmpl 29, 30 # encoding: [0x0d,0xed]
# DIS: se_cmpl 29, 30
se_cmpl 29, 30
# CHECK: se_cmph 1, 2 # encoding: [0x0e,0x21]
# DIS: se_cmph 1, 2
se_cmph 1, 2
# CHECK: se_cmphl 0, 31 # encoding: [0x0f,0xf0]
# DIS: se_cmphl 0, 31
se_cmphl 0, 31
# CHECK: se_srw 3, 4 # encoding: [0x40,0x43]
# DIS: se_srw 3, 4
se_srw 3, 4
# CHECK: se_sraw 3, 4 # encoding: [0x41,0x43]
# DIS: se_sraw 3, 4
se_sraw 3, 4
# CHECK: se_slw 3, 4 # encoding: [0x42,0x43]
# DIS: se_slw 3, 4
se_slw 3, 4
# CHECK: se_or 3, 4 # encoding: [0x44,0x43]
# DIS: se_or 3, 4
se_or 3, 4
# CHECK: se_andc 3, 4 # encoding: [0x45,0x43]
# DIS: se_andc 3, 4
se_andc 3, 4
# CHECK: se_and 3, 4 # encoding: [0x46,0x43]
# DIS: se_and 3, 4
se_and 3, 4
# CHECK: se_and. 3, 4 # encoding: [0x47,0x43]
# DIS: se_and. 3, 4
se_and. 3, 4
