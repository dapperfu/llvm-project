# Decorated storage (Power ISA 2.07B Book II ch. 8; EREF 2.0 4.6.1.2.9) and
# the cache-bypass forms of the MPC57xx e200z4 cores (MPC5744P RM, Rev. 6,
# Table 34-1). The decoration is rA and the address rB. The words are X-form
# primary opcode 31 and keep their encoding in VLE code (Power ISA 2.07B Book
# VLE ch. 7); the e200z4251n3 is VLE only. dsn is extended opcode 483 as in
# Power ISA 2.07B (EREF 2.0 gives 473).

# RUN: llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4251n3 -show-encoding \
# RUN:   %s | FileCheck %s
# RUN: llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4 \
# RUN:   -mattr=+decorated-cache-bypass -show-encoding %s | FileCheck %s
# RUN: not llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4 \
# RUN:   -mattr=+vle,+decorated-storage %s -o /dev/null 2>&1 | \
# RUN:   FileCheck %s --check-prefix=NOCB --implicit-check-not=error:
# RUN: not llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4 %s -o /dev/null \
# RUN:   2>&1 | FileCheck %s --check-prefix=NODS
# RUN: llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4251n3 -filetype=obj \
# RUN:   %s | llvm-objdump -d --no-show-raw-insn --mcpu=e200z4251n3 - | \
# RUN:   FileCheck %s --check-prefix=DIS

# CHECK: lbdx 5, 3, 4     # encoding: [0x7c,0xa3,0x24,0x06]
# CHECK: lhdx 5, 3, 4     # encoding: [0x7c,0xa3,0x24,0x46]
# CHECK: lwdx 5, 3, 4     # encoding: [0x7c,0xa3,0x24,0x86]
# CHECK: stbdx 5, 3, 4    # encoding: [0x7c,0xa3,0x25,0x06]
# CHECK: sthdx 5, 3, 4    # encoding: [0x7c,0xa3,0x25,0x46]
# CHECK: stwdx 5, 3, 4    # encoding: [0x7c,0xa3,0x25,0x86]
# CHECK: dsn 3, 4         # encoding: [0x7c,0x03,0x23,0xc6]
# CHECK: lbdcbx 5, 3, 4   # encoding: [0x7c,0xa3,0x24,0x04]
# CHECK: lhdcbx 5, 3, 4   # encoding: [0x7c,0xa3,0x24,0x44]
# CHECK: lwdcbx 5, 3, 4   # encoding: [0x7c,0xa3,0x24,0x84]
# CHECK: stbdcbx 5, 3, 4  # encoding: [0x7c,0xa3,0x25,0x04]
# CHECK: sthdcbx 5, 3, 4  # encoding: [0x7c,0xa3,0x25,0x44]
# CHECK: stwdcbx 5, 3, 4  # encoding: [0x7c,0xa3,0x25,0x84]

# Without decorated-cache-bypass only the cache-bypass forms are rejected.
# NOCB:      error: instruction use requires an option to be enabled
# NOCB-NEXT: lbdcbx 5, 3, 4
# NOCB:      error: instruction use requires an option to be enabled
# NOCB-NEXT: lhdcbx 5, 3, 4
# NOCB:      error: instruction use requires an option to be enabled
# NOCB-NEXT: lwdcbx 5, 3, 4
# NOCB:      error: instruction use requires an option to be enabled
# NOCB-NEXT: stbdcbx 5, 3, 4
# NOCB:      error: instruction use requires an option to be enabled
# NOCB-NEXT: sthdcbx 5, 3, 4
# NOCB:      error: instruction use requires an option to be enabled
# NOCB-NEXT: stwdcbx 5, 3, 4

# NODS-COUNT-13: error: instruction use requires an option to be enabled

# DIS:      lbdx 5, 3, 4
# DIS-NEXT: lhdx 5, 3, 4
# DIS-NEXT: lwdx 5, 3, 4
# DIS-NEXT: stbdx 5, 3, 4
# DIS-NEXT: sthdx 5, 3, 4
# DIS-NEXT: stwdx 5, 3, 4
# DIS-NEXT: dsn 3, 4
# DIS-NEXT: lbdcbx 5, 3, 4
# DIS-NEXT: lhdcbx 5, 3, 4
# DIS-NEXT: lwdcbx 5, 3, 4
# DIS-NEXT: stbdcbx 5, 3, 4
# DIS-NEXT: sthdcbx 5, 3, 4
# DIS-NEXT: stwdcbx 5, 3, 4

lbdx 5, 3, 4
lhdx 5, 3, 4
lwdx 5, 3, 4
stbdx 5, 3, 4
sthdx 5, 3, 4
stwdx 5, 3, 4
dsn 3, 4
lbdcbx 5, 3, 4
lhdcbx 5, 3, 4
lwdcbx 5, 3, 4
stbdcbx 5, 3, 4
sthdcbx 5, 3, 4
stwdcbx 5, 3, 4
