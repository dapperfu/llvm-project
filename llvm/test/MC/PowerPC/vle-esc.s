# e_sc ELEV (Power ISA 2.07B Book VLE 4.3, ESC form: primary opcode 31, ELEV in
# bits 16:20, extended opcode 36), listed for the e200z4251n3 in MPC5744P RM,
# Rev. 6, Table 15-5. VLEPEM Rev. 0 and the e200z1-z7 RMs do not have it.

# RUN: llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4251n3 -show-encoding \
# RUN:   %s | FileCheck %s
# RUN: llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4251n3 -filetype=obj \
# RUN:   %s | llvm-objdump -d --no-show-raw-insn --mcpu=e200z4251n3 - | \
# RUN:   FileCheck %s --check-prefix=DIS
# RUN: not llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle %s \
# RUN:   2>&1 | FileCheck %s --check-prefix=NOESC --implicit-check-not=error:

# The form with no operand is e_sc 0 (Programming Note).
# CHECK: e_sc    # encoding: [0x7c,0x00,0x00,0x48]
# CHECK: e_sc    # encoding: [0x7c,0x00,0x00,0x48]
# CHECK: e_sc 1  # encoding: [0x7c,0x00,0x08,0x48]
# DIS: e_sc
# DIS-NEXT: e_sc
# DIS-NEXT: e_sc 1
# NOESC: error: instruction use requires an option to be enabled
# NOESC: error: instruction use requires an option to be enabled
# NOESC: error: instruction use requires an option to be enabled
e_sc
e_sc 0
e_sc 1
