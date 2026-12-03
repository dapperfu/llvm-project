# The core MPU instructions of the MPC57xx e200z4 cores (MPC5744P RM, Rev. 6,
# 15.9.3 to 15.9.5): tlbre, tlbwe and tlbsync with bit 6 set and no operands.
# The e200z4251n3 is VLE only, and the three keep this encoding in VLE code.

# RUN: llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4251n3 -show-encoding \
# RUN:   %s | FileCheck %s
# RUN: llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+mpu \
# RUN:   -show-encoding %s | FileCheck %s
# RUN: not llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4 %s 2>&1 | \
# RUN:   FileCheck %s --check-prefix=NOMPU --implicit-check-not=error:
# RUN: llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4251n3 -filetype=obj \
# RUN:   %s | llvm-objdump -d --no-show-raw-insn --mcpu=e200z4251n3 - | \
# RUN:   FileCheck %s --check-prefix=DIS

# CHECK: mpure    # encoding: [0x7e,0x00,0x07,0x64]
# CHECK: mpuwe    # encoding: [0x7e,0x00,0x07,0xa4]
# CHECK: mpusync  # encoding: [0x7e,0x00,0x04,0x6c]
# NOMPU: error: instruction use requires an option to be enabled
# NOMPU: error: instruction use requires an option to be enabled
# NOMPU: error: instruction use requires an option to be enabled
# DIS: mpure
# DIS-NEXT: mpuwe
# DIS-NEXT: mpusync
mpure
mpuwe
mpusync
