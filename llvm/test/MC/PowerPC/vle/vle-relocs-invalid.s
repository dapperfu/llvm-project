## Relocations that have no VLE relocation type (VLE Programming Interface
## Manual, Rev. 1, Table 2-4).

# RUN: not llvm-mc -triple=powerpc -mattr=+vle -filetype=obj %s -o /dev/null \
# RUN:   2>&1 | FileCheck %s --implicit-check-not=error:

## A split field needs @l, @h, @ha or an @sdarel form.
# CHECK: [[#@LINE+1]]:10: error: unsupported relocation type
e_lis 3, y
# CHECK: [[#@LINE+1]]:13: error: unsupported relocation type
e_add2i. 3, y@sda21

## Loads and stores take R_PPC_EMB_SDA21 (VLEPIM Rev. 1, note after
## Table 2-5), which has no @sda21@l form.
# CHECK: [[#@LINE+1]]:10: error: unsupported relocation type
e_lwz 3, y@sda21@l(0)
