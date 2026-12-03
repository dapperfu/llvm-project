# RUN: llvm-mc -triple powerpc-unknown-eabi -mcpu=e200z4 --show-encoding %s \
# RUN:   | FileCheck %s
# RUN: llvm-mc -triple powerpc-unknown-eabi -mcpu=e200z7 --show-encoding %s \
# RUN:   | FileCheck %s
# RUN: llvm-mc -triple powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle \
# RUN:   --show-encoding %s | FileCheck %s

# The embedded floating-point multiply-add instructions (EB689 Table 2) and the
# other EFPU2 instructions of the e200z4 and e200z7 (e200z4 RM Tables 6-16 and
# 6-17). They keep their encoding in VLE code (Power ISA 2.07B Book VLE 7.4).

# CHECK: efscfh       3, 5  # encoding: [0x10,0x64,0x2a,0xd1]
            efscfh %r3, %r5
# CHECK: efscth       3, 5  # encoding: [0x10,0x64,0x2a,0xd5]
            efscth %r3, %r5
# CHECK: efsmadd      3, 4, 5  # encoding: [0x10,0x64,0x2a,0xc2]
            efsmadd %r3, %r4, %r5
# CHECK: efsmax       3, 4, 5  # encoding: [0x10,0x64,0x2a,0xb0]
            efsmax %r3, %r4, %r5
# CHECK: efsmin       3, 4, 5  # encoding: [0x10,0x64,0x2a,0xb1]
            efsmin %r3, %r4, %r5
# CHECK: efsmsub      3, 4, 5  # encoding: [0x10,0x64,0x2a,0xc3]
            efsmsub %r3, %r4, %r5
# CHECK: efsnmadd     3, 4, 5  # encoding: [0x10,0x64,0x2a,0xca]
            efsnmadd %r3, %r4, %r5
# CHECK: efsnmsub     3, 4, 5  # encoding: [0x10,0x64,0x2a,0xcb]
            efsnmsub %r3, %r4, %r5
# CHECK: efssqrt      3, 4  # encoding: [0x10,0x64,0x02,0xc7]
            efssqrt %r3, %r4
# CHECK: evfsaddsub   3, 4, 5  # encoding: [0x10,0x64,0x2a,0xa2]
            evfsaddsub %r3, %r4, %r5
# CHECK: evfsaddsubx  3, 4, 5  # encoding: [0x10,0x64,0x2a,0xaa]
            evfsaddsubx %r3, %r4, %r5
# CHECK: evfsaddx     3, 4, 5  # encoding: [0x10,0x64,0x2a,0xa8]
            evfsaddx %r3, %r4, %r5
# CHECK: evfscfh      3, 5  # encoding: [0x10,0x64,0x2a,0x91]
            evfscfh %r3, %r5
# CHECK: evfscth      3, 5  # encoding: [0x10,0x64,0x2a,0x95]
            evfscth %r3, %r5
# CHECK: evfsdiff     3, 4, 5  # encoding: [0x10,0x64,0x2a,0xa5]
            evfsdiff %r3, %r4, %r5
# CHECK: evfsdiffsum  3, 4, 5  # encoding: [0x10,0x64,0x2a,0xa7]
            evfsdiffsum %r3, %r4, %r5
# CHECK: evfsmadd     3, 4, 5  # encoding: [0x10,0x64,0x2a,0x82]
            evfsmadd %r3, %r4, %r5
# CHECK: evfsmax      3, 4, 5  # encoding: [0x10,0x64,0x2a,0xa0]
            evfsmax %r3, %r4, %r5
# CHECK: evfsmin      3, 4, 5  # encoding: [0x10,0x64,0x2a,0xa1]
            evfsmin %r3, %r4, %r5
# CHECK: evfsmsub     3, 4, 5  # encoding: [0x10,0x64,0x2a,0x83]
            evfsmsub %r3, %r4, %r5
# CHECK: evfsmule     3, 4, 5  # encoding: [0x10,0x64,0x2a,0xae]
            evfsmule %r3, %r4, %r5
# CHECK: evfsmulo     3, 4, 5  # encoding: [0x10,0x64,0x2a,0xaf]
            evfsmulo %r3, %r4, %r5
# CHECK: evfsmulx     3, 4, 5  # encoding: [0x10,0x64,0x2a,0xac]
            evfsmulx %r3, %r4, %r5
# CHECK: evfsnmadd    3, 4, 5  # encoding: [0x10,0x64,0x2a,0x8a]
            evfsnmadd %r3, %r4, %r5
# CHECK: evfsnmsub    3, 4, 5  # encoding: [0x10,0x64,0x2a,0x8b]
            evfsnmsub %r3, %r4, %r5
# CHECK: evfssqrt     3, 4  # encoding: [0x10,0x64,0x02,0x87]
            evfssqrt %r3, %r4
# CHECK: evfssubadd   3, 4, 5  # encoding: [0x10,0x64,0x2a,0xa3]
            evfssubadd %r3, %r4, %r5
# CHECK: evfssubaddx  3, 4, 5  # encoding: [0x10,0x64,0x2a,0xab]
            evfssubaddx %r3, %r4, %r5
# CHECK: evfssubx     3, 4, 5  # encoding: [0x10,0x64,0x2a,0xa9]
            evfssubx %r3, %r4, %r5
# CHECK: evfssum      3, 4, 5  # encoding: [0x10,0x64,0x2a,0xa4]
            evfssum %r3, %r4, %r5
# CHECK: evfssumdiff  3, 4, 5  # encoding: [0x10,0x64,0x2a,0xa6]
            evfssumdiff %r3, %r4, %r5
