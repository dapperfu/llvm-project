## Book E defines wait with extended opcode 62 and WC (bits 9:10) and WH
## (bit 11) (EREF, wait; e200z4 RM 3.13; VLEPEM Table B-3 lists it for VLE).
## Power ISA 3.0 defines wait with extended opcode 30 and L.

# RUN: llvm-mc -triple=powerpc -mattr=+booke -show-encoding %s | \
# RUN:   FileCheck %s --check-prefix=BOOKE
# RUN: llvm-mc -triple=powerpc -mcpu=e200z4 -show-encoding %s | \
# RUN:   FileCheck %s --check-prefix=BOOKE
# RUN: llvm-mc -triple=powerpc -mattr=+vle -show-encoding %s | \
# RUN:   FileCheck %s --check-prefix=BOOKE
# RUN: llvm-mc -triple=powerpc -show-encoding --defsym=ISA30=1 %s | \
# RUN:   FileCheck %s --check-prefix=ISA30
# RUN: llvm-mc -triple=powerpc -mcpu=e200z4 -filetype=obj %s | \
# RUN:   llvm-objdump -d --mcpu=e200z4 --no-show-raw-insn - | \
# RUN:   FileCheck %s --check-prefix=DIS

# BOOKE: wait # encoding: [0x7c,0x00,0x00,0x7c]
# DIS: wait
wait
.ifndef ISA30
# BOOKE: wait 1, 1 # encoding: [0x7c,0x30,0x00,0x7c]
# DIS: wait 1, 1
wait 1, 1
.endif

# ISA30: wait # encoding: [0x7c,0x00,0x00,0x3c]
