## The byte and halfword reservations of the e200z4 and e200z7 (e200z4 RM
## 3.14, e200z7 RM 3.13) keep their encoding in VLE code: "lbarx, lharx,
## lwarx, stbcx., sthcx., and stwcx., are available while executing in VLE
## mode" (Power ISA 2.07B, Book VLE 6.1). VLEPEM Rev. 0 predates them.

# RUN: llvm-mc -triple=powerpc -mcpu=e200z4 -mattr=+vle -show-encoding %s | \
# RUN:   FileCheck %s
# RUN: llvm-mc -triple=powerpc -mcpu=e200z4 -mattr=+vle -filetype=obj %s | \
# RUN:   llvm-objdump -d --mcpu=e200z4 --mattr=+vle --no-show-raw-insn - | \
# RUN:   FileCheck %s --check-prefix=DIS

# CHECK: lbarx 3, 4, 5 # encoding: [0x7c,0x64,0x28,0x68]
# DIS: lbarx 3, 4, 5
lbarx 3, 4, 5
# CHECK: lharx 3, 4, 5 # encoding: [0x7c,0x64,0x28,0xe8]
# DIS: lharx 3, 4, 5
lharx 3, 4, 5
# CHECK: stbcx. 3, 4, 5 # encoding: [0x7c,0x64,0x2d,0x6d]
# DIS: stbcx. 3, 4, 5
stbcx. 3, 4, 5
# CHECK: sthcx. 3, 4, 5 # encoding: [0x7c,0x64,0x2d,0xad]
# DIS: sthcx. 3, 4, 5
sthcx. 3, 4, 5
