# The e200z4251n3 has 32-bit GPRs and the scalar part of EFPU2 only: no SPE
# APU, no vector floating point and no efd* (AN4802, Rev. 0, Table 3; MPC5744P
# RM, Rev. 6, 14.3 and Table 15-6). The same instructions are accepted for the
# e200z4 (e200z446n3), which has SPE 1.1 and the vector EFPU2 instructions.

# RUN: not llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4251n3 %s \
# RUN:   2>&1 >/dev/null | FileCheck %s --check-prefix=ERR \
# RUN:     --implicit-check-not=error:
# RUN: not llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4251n3 %s \
# RUN:   2>/dev/null | FileCheck %s --check-prefix=OK
# RUN: not llvm-mc -triple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle %s \
# RUN:   2>&1 >/dev/null | FileCheck %s --check-prefix=Z4ERR \
# RUN:     --implicit-check-not=error:

# The scalar instructions of Table 15-6, EFPU2 additions and multiply-add
# included.
# OK: efsadd 3, 4, 5
efsadd %r3, %r4, %r5
# OK: efsmadd 3, 4, 5
efsmadd %r3, %r4, %r5
# OK: efsmax 3, 4, 5
efsmax %r3, %r4, %r5
# OK: efssqrt 3, 4
efssqrt %r3, %r4
# OK: efscfh 3, 5
efscfh %r3, %r5
# OK: efststlt 1, 4, 5
efststlt %cr1, %r4, %r5

# ERR: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
brinc %r3, %r4, %r5
# ERR: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
evaddw %r3, %r4, %r5
# ERR: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
evldd %r3, 8(%r4)
# ERR: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
evmra %r3, %r4
# ERR: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
evfsadd %r3, %r4, %r5
# ERR: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
evfsmadd %r3, %r4, %r5
# ERR: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
evfsmax %r3, %r4, %r5
# ERR: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
evfscfh %r3, %r5
# ERR: :[[@LINE+2]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
# Z4ERR: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
efdadd %r3, %r4, %r5
