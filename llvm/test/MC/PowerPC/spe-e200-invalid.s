# RUN: not llvm-mc -triple powerpc-unknown-eabi -mcpu=e200z3 %s 2>&1 \
# RUN:   | FileCheck %s --implicit-check-not=error: \
# RUN:       --check-prefixes=NOEFPU2,NOEFD
# RUN: not llvm-mc -triple powerpc-unknown-eabi -mcpu=e200z6 %s 2>&1 \
# RUN:   | FileCheck %s --implicit-check-not=error: \
# RUN:       --check-prefixes=NOMADD,NOEFPU2,NOEFD
# RUN: not llvm-mc -triple powerpc-unknown-eabi -mcpu=e200z4 %s 2>&1 \
# RUN:   | FileCheck %s --implicit-check-not=error: \
# RUN:       --check-prefixes=NOEFD
# RUN: not llvm-mc -triple powerpc-unknown-eabi -mcpu=e500 %s 2>&1 \
# RUN:   | FileCheck %s --implicit-check-not=error: \
# RUN:       --check-prefixes=NOMADD,NOEFPU2

# The e200z3 has the multiply-add instructions but not EFPU2 (e200z3 RM
# Table 3, 5.10.4), the e200z6 has neither (e200z6 RM Table 3-6; EB689 Table
# 1), and no e200 core has the double-precision efd* instructions.

# NOMADD: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
efsmadd %r3, %r4, %r5
# NOMADD: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
evfsnmsub %r3, %r4, %r5
# NOEFPU2: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
efsmax %r3, %r4, %r5
# NOEFPU2: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
evfscfh %r3, %r5
# NOEFD: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
efdadd %r3, %r4, %r5
# NOEFD: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
efdcfs %r3, %r5
# efscfd converts from double precision: "optional, not implemented" in the
# e200z4 RM (Table 6-17) and absent from the e200z3 and e200z6 tables.
# NOEFD: :[[@LINE+1]]:{{[0-9]+}}: error: instruction use requires an option to be enabled
efscfd %r3, %r5

# The single-precision instructions are on every core with SPE.
efsadd %r3, %r4, %r5
evfscfui %r3, %r5
