## Book E instructions in the e200 instruction indexes that had no definition:
## mcrxr (Book E 1.0; Power ISA 2.07B Book I 3.3.17.1, BF in bits 6:8,
## extended opcode 512) and the data cache locking instructions dcbtls,
## dcbtstls and dcblc (Power ISA 2.07B Book III-E 6.11.2.3, EREF 2.0; CT in
## bits 7:10, extended opcodes 166, 134 and 390). All of them keep their
## encoding in VLE code (VLEPEM Table B-3). Also the overflow forms of the
## sub and subc simplified mnemonics (VLEPIM Table A-2).

# RUN: llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4 -show-encoding %s | \
# RUN:   FileCheck %s
# RUN: llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z7 -mattr=+vle \
# RUN:   -show-encoding %s | FileCheck %s
# RUN: llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z6 -filetype=obj %s | \
# RUN:   llvm-objdump -d --no-show-raw-insn - | FileCheck %s --check-prefix=DIS

# CHECK: mcrxr 2 # encoding: [0x7d,0x00,0x04,0x00]
# CHECK: mcrxr 7 # encoding: [0x7f,0x80,0x04,0x00]
# DIS: mcrxr 2
# DIS-NEXT: mcrxr 7
mcrxr 2
mcrxr 7

# CHECK: dcbtls 0, 4, 5 # encoding: [0x7c,0x04,0x29,0x4c]
# CHECK: dcbtls 2, 0, 31 # encoding: [0x7c,0x40,0xf9,0x4c]
# CHECK: dcbtstls 0, 4, 5 # encoding: [0x7c,0x04,0x29,0x0c]
# CHECK: dcbtstls 2, 0, 31 # encoding: [0x7c,0x40,0xf9,0x0c]
# CHECK: dcblc 0, 4, 5 # encoding: [0x7c,0x04,0x2b,0x0c]
# CHECK: dcblc 2, 0, 31 # encoding: [0x7c,0x40,0xfb,0x0c]
# DIS-NEXT: dcbtls 0, 4, 5
# DIS-NEXT: dcbtls 2, 0, 31
# DIS-NEXT: dcbtstls 0, 4, 5
# DIS-NEXT: dcbtstls 2, 0, 31
# DIS-NEXT: dcblc 0, 4, 5
# DIS-NEXT: dcblc 2, 0, 31
dcbtls 0, 4, 5
dcbtls 2, 0, 31
dcbtstls 0, 4, 5
dcbtstls 2, 0, 31
dcblc 0, 4, 5
dcblc 2, 0, 31

## sub[o][.] rD,rA,rB = subf[o][.] rD,rB,rA; subc[o][.] likewise with subfc.
# CHECK: subfo 3, 5, 4 # encoding: [0x7c,0x65,0x24,0x50]
# CHECK: subfo. 3, 5, 4 # encoding: [0x7c,0x65,0x24,0x51]
# CHECK: subfco 3, 5, 4 # encoding: [0x7c,0x65,0x24,0x10]
# CHECK: subfco. 3, 5, 4 # encoding: [0x7c,0x65,0x24,0x11]
# DIS-NEXT: subfo 3, 5, 4
# DIS-NEXT: subfo. 3, 5, 4
# DIS-NEXT: subfco 3, 5, 4
# DIS-NEXT: subfco. 3, 5, 4
subo 3, 4, 5
subo. 3, 4, 5
subco 3, 4, 5
subco. 3, 4, 5
