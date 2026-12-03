## dnh of the Enhanced Debug category (Power ISA 2.07B, dnh; e200z4 RM
## 3.11.1): primary opcode 19, DUI in bits 6:10, DUIS in bits 11:20, extended
## opcode 198. VLE pages have e_dnh and se_dnh instead.

# RUN: llvm-mc -triple=powerpc -mcpu=e200z4 -show-encoding %s | FileCheck %s
# RUN: not llvm-mc -triple=powerpc %s 2>&1 | FileCheck %s --check-prefix=NODNH
# RUN: not llvm-mc -triple=powerpc -mcpu=e200z4 -mattr=+vle %s 2>&1 | \
# RUN:   FileCheck %s --check-prefix=VLE

# CHECK: dnh 1, 2 # encoding: [0x4c,0x20,0x11,0x8c]
# NODNH: error: instruction use requires an option to be enabled
# VLE: error: instruction is not available in VLE code
dnh 1, 2
