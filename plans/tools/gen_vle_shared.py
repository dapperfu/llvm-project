#!/usr/bin/env python3
r"""Generate the rows of PPCVLESharedInstrs.def from VLEPEM Table B-3.

Usage:
  pdftotext -layout reference/VLEPEM.pdf vlepem.txt
  # Table B-3 runs from "B.2 VLE Instruction Set Sorted by Opcode" to the end.
  sed -n '/^B.2  *VLE Instruction Set Sorted by Opcode *$/,$p' vlepem.txt |
    grep -E '^\s*[A-Z0-9]+\s+[0-9A-F-]{4,8}\s' | grep -vE '\b(e|se)_' |
    sed -E 's/\s+/ /g; s/^ //' > b3_shared.txt
  python3 gen_vle_shared.py b3_shared.txt plans/spe2-encodings.tsv

Each input row is "Form Opcode [Mode] [Priv] Cat Mnemonic Description".
The optional second input is the SPE2 table of probe_spe2_encodings.py; its
mnemonics that no other row names are added at the end.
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

# Embedded floating-point instructions of the e200 cores that VLEPEM Rev. 0
# lacks: the multiply-add family (EB689, Rev. 0, Table 2) and the EFPU2
# additions (e200z4 RM Tables 6-16 and 6-17). They use primary opcode 4, and
# Power ISA 2.07B Book VLE ch. 7 makes the primary opcode 4 categories,
# including Embedded Floating Point (7.4), available in VLE. The
# half-precision conversions have 0b00100 in the rA field.
EFP_EXTRA = [(xo, mnem) for xo, mnem in [
    (0x282, 'evfsmadd'), (0x283, 'evfsmsub'), (0x287, 'evfssqrt'),
    (0x28A, 'evfsnmadd'), (0x28B, 'evfsnmsub'),
    (0x2A0, 'evfsmax'), (0x2A1, 'evfsmin'), (0x2A2, 'evfsaddsub'),
    (0x2A3, 'evfssubadd'), (0x2A4, 'evfssum'), (0x2A5, 'evfsdiff'),
    (0x2A6, 'evfssumdiff'), (0x2A7, 'evfsdiffsum'), (0x2A8, 'evfsaddx'),
    (0x2A9, 'evfssubx'), (0x2AA, 'evfsaddsubx'), (0x2AB, 'evfssubaddx'),
    (0x2AC, 'evfsmulx'), (0x2AE, 'evfsmule'), (0x2AF, 'evfsmulo'),
    (0x2B0, 'efsmax'), (0x2B1, 'efsmin'),
    (0x2C2, 'efsmadd'), (0x2C3, 'efsmsub'), (0x2C7, 'efssqrt'),
    (0x2CA, 'efsnmadd'), (0x2CB, 'efsnmsub')]]
EFP_HALF = [(0x291, 'evfscfh'), (0x295, 'evfscth'),
            (0x2D1, 'efscfh'), (0x2D5, 'efscth')]

emit(rows)
sys.stdout.write('\n// Power ISA 2.07B Book VLE additions (6.1, Appendix A).\n')
emit([(form, opc, mask(form, opc >> 26, mnem) | opc, mnem)
      for form, opc, mnem in EXTRA])
sys.stdout.write('\n// e200 embedded floating point: EB689 Table 2, e200z4 RM Tables 6-16 and\n'
                 '// 6-17 (Power ISA 2.07B Book VLE 7.4).\n')
emit([('EVX', 0x10000000 | xo, bits(0, 5) | bits(21, 31) | 0x10000000 | xo,
       mnem) for xo, mnem in EFP_EXTRA] +
     [('EVX', 0x10040000 | xo,
       bits(0, 5) | bits(11, 15) | bits(21, 31) | 0x10040000 | xo, mnem)
      for xo, mnem in EFP_HALF])

# Decorated storage: primary opcode 31 X-form words, so available in VLE
# (Power ISA 2.07B Book VLE ch. 7: categories whose instructions all use
# primary opcode 4 or 31). The extended opcodes of lbdx to stwdx and dsn are
# those of Power ISA 2.07B Book II ch. 8 (EREF 2.0 gives dsn as 473, an
# error); the cache-bypass forms are those of MPC5744P RM Table 34-1.
DS_EXTRA = [(515, 'lbdx'), (547, 'lhdx'), (579, 'lwdx'),
            (643, 'stbdx'), (675, 'sthdx'), (707, 'stwdx'), (483, 'dsn'),
            (514, 'lbdcbx'), (546, 'lhdcbx'), (578, 'lwdcbx'),
            (642, 'stbdcbx'), (674, 'sthdcbx'), (706, 'stwdcbx')]
sys.stdout.write('\n// Decorated storage: Power ISA 2.07B Book II ch. 8 and Book VLE ch. 7;\n'
                 '// the cache-bypass forms of MPC5744P RM Table 34-1.\n')
emit([('X', 0x7C000000 | xo << 1, mask('X', 31, mnem) | 0x7C000000 | xo << 1,
       mnem) for xo, mnem in DS_EXTRA])

# Thread management registers: mftmr and mttmr (Power ISA 2.07B Book III-E
# 3.7.2 and the primary opcode 31 map of Appendix D: extended opcodes 366 and
# 494). Primary opcode 31 XFX-form words; the VLE-only e200z4251n3 has TMCFG0,
# TMR 16 (MPC5744P RM Figure 15-2).
TM_EXTRA = [(366, 'mftmr'), (494, 'mttmr')]
sys.stdout.write('\n// Thread management registers: Power ISA 2.07B Book III-E 3.7.2;\n'
                 '// MPC5744P RM Figure 15-2.\n')
emit([('XFX', 0x7C000000 | xo << 1, 0xFC0007FF, mnem) for xo, mnem in TM_EXTRA])

# SPE2 (SPE 2.1, e200z7 RM ch. 6): the SPE2 instructions are primary opcode 4
# EVX words, available in VLE as the other primary opcode 4 categories are
# (Power ISA 2.07B Book VLE ch. 7). The encodings and fixed-bit masks are
# those of plans/spe2-encodings.tsv (black-box probe of the NXP assembler).
if len(sys.argv) > 2:
    import re
    named = set()
    for _, _, _, mnem in rows:
        named.add(re.sub(r'\[[^\]]*\]', '', mnem))
    named |= {m for _, _, m in EXTRA} | {m for _, m in EFP_EXTRA + EFP_HALF}
    spe2 = []
    for line in open(sys.argv[2]):
        f = line.rstrip('\n').split('\t')
        if line.startswith(('#', 'mnemonic\t')) or f[0] in named:
            continue
        assert f[8] == 'ok', f
        spe2.append(('EVX', int(f[4], 16), int(f[5], 16), f[0]))
    sys.stdout.write('\n// SPE2: e200z7 RM ch. 6, encodings from plans/spe2-encodings.tsv\n'
                     '// (Power ISA 2.07B Book VLE ch. 7).\n')
    emit(sorted(spe2, key=lambda r: (r[1], r[3])))
