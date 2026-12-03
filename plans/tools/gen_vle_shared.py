#!/usr/bin/env python3
r"""Generate the rows of PPCVLESharedInstrs.def from VLEPEM Table B-3.

Usage:
  pdftotext -layout reference/VLEPEM.pdf vlepem.txt
  # Table B-3 runs from "B.2 VLE Instruction Set Sorted by Opcode" to the end.
  sed -n '/^B.2  *VLE Instruction Set Sorted by Opcode/,$p' vlepem.txt |
    grep -E '^\s*[A-Z0-9]+\s+[0-9A-F-]{4,8}\s' | grep -vE '\b(e|se)_' |
    sed -E 's/\s+/ /g; s/^ //' > b3_shared.txt
  python3 gen_vle_shared.py b3_shared.txt

Each input row is "Form Opcode [Mode] [Priv] Cat Mnemonic Description".
"""
import sys

def bits(a, b):
    return sum(1 << (31 - i) for i in range(a, b + 1))

def mask(form, op, mnem):
    m = bits(0, 5)
    # Bit 31 is Rc where the mnemonic has "[.]"; otherwise it is fixed.
    rc = 0 if '[.]' in mnem else bits(31, 31)
    if op == 31:
        if form == 'A':
            return m | bits(26, 30) | rc
        if form == 'XO' or '[o]' in mnem:
            return m | bits(22, 30) | rc  # OE is bit 21
        return m | bits(21, 30) | rc      # X, XFX, EVX (and xor, listed as "D")
    assert op == 4, (form, op, mnem)
    if form == 'VA':
        return m | bits(26, 31)
    if form == 'EVSEL':
        return m | bits(21, 28)           # crfS is bits 29:31
    if form == 'X':
        return m | (bits(22, 30) if '[o]' in mnem else bits(21, 30)) | rc
    if form == 'VX' and '[.]' in mnem:
        return m | bits(22, 31)           # VC form: Rc is bit 21
    return m | bits(21, 31)               # VX, EVX

rows = []
for line in open(sys.argv[1]):
    f = line.split()
    form, opc = f[0], int(f[1], 16)
    # The mnemonic is the first field after the category, which is the last
    # short upper-case token before the description.
    i = 2
    while not (f[i][0].islower()):
        i += 1
    mnem = f[i]
    op = opc >> 26
    # Erratum: Table B-3 lists the efs* instructions with the opcodes of the
    # matching efd* ones. Use the opcodes of EREF and SPEPEM (32 lower), and
    # drop the efs* doubleword conversions, which EREF does not define.
    if mnem.startswith('efs') and 0x2E0 <= (opc & 0x7FF) <= 0x2FF:
        if mnem in ('efscfuid', 'efscfsid', 'efsctuidz', 'efsctsidz'):
            continue
        opc -= 0x20
    # Bits set in the opcode column are fixed opcode bits as well, such as bit
    # 11 of mfocrf and mtocrf.
    rows.append((form, opc, mask(form, op, mnem) | opc, mnem))

# Rows that VLEPEM Rev. 0 lacks: the byte and halfword reservations of the
# e200z4 and e200z7 (Z4RM 3.14, Z7RM 3.13). Power ISA 2.07B Book VLE, 6.1: "lbarx,
# lharx, lwarx, stbcx., sthcx., and stwcx., are available while executing in
# VLE mode"; its Appendix A gives the opcodes.
EXTRA = [('X', 0x7C000068, 'lbarx'), ('X', 0x7C0000E8, 'lharx'),
         ('X', 0x7C00056D, 'stbcx.'), ('X', 0x7C0005AD, 'sthcx.')]

def emit(rows):
    for form, opc, m, mnem in rows:
        assert opc & ~m == 0, (form, hex(opc), mnem)
        sys.stdout.write(
            f'PPC_VLE_SHARED({form}, 0x{opc:08X}, 0x{m:08X}, "{mnem}")\n')

emit(rows)
sys.stdout.write('\n// Power ISA 2.07B Book VLE additions (6.1, Appendix A).\n')
emit([(form, opc, mask(form, opc >> 26, mnem) | opc, mnem)
      for form, opc, mnem in EXTRA])
