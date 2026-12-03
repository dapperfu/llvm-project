#!/usr/bin/env python3
r"""Derive the SPE2 instruction encodings by probing the NXP GNU assembler.

Usage:
  python3 -I plans/tools/probe_spe2_encodings.py plans/spe2pim-index.tsv \
      S32DS/build_tools/powerpc-eabivle-4_9/bin > plans/spe2-encodings.tsv

No document in reference/ gives the SPE2 encodings: they are in Freescale's
internal "Hardware Specification SPE2 APU" (SPE2PIM Appendix A). The user
decided on 2026-12-03 to derive them as a black box from the NXP assembler
(`powerpc-eabivle-as -mspe2`, binutils 2.28 of S32DS for Power). This script
only assembles probe lines and reads the bytes back; it never looks at
binutils source or tables.

The mnemonics and the operand order come from SPE2PIM "Maps to" (the index
made by gen_spe2pim_index.py; operand kinds as in check_spe2pim_syntax.py),
plus seven SPE 2.1 mnemonics of the e200z760 RM ch. 6 (EXTRA below):
"r" a GPR, "c" a CR field, "i" a literal, and "m" a displacement(base)
operand, which is probed as an offset "o" and a base GPR "r".

For each mnemonic the script
  1. finds a baseline operand set that the assembler accepts (all zero where
     it can),
  2. changes one operand at a time by one value bit and records which
     instruction bit flips. That gives each operand's field, its bit order
     and, for an offset, its scale (the low value bits it refuses),
  3. records each operand's accepted range and whether 0 is refused,
  4. checks the layout by predicting the words for three more operand sets
     with every field nonzero and comparing them with the assembler's.

Output (TSV, one row per mnemonic): the mnemonic, the SPE2PIM intrinsic and
page, the operand kinds, the fixed bits (the word with every operand field
zero), their mask, each operand's field (instruction bits from the value's
MSB down, bit 0 being the word's MSB: "6-10", or "31,19-20" for a split
field; "<<3" marks a byte offset scaled by 8; "s" a signed literal), its
accepted range, a status and notes:
  ok         each value bit moves one instruction bit and the checks passed
  irregular  anything else (see notes)
  unknown    the assembler refuses the mnemonic with every baseline tried
"""
import itertools
import os
import re
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from check_spe2pim_syntax import pim_forms  # noqa: E402

AS_FLAGS = ['-mspe2']
SEP = 0xffffffff  # opcode 63 with every bit set: never an SPE word

# Baseline candidates per kind, tried in this order.
BASE = {'r': [0, 1, 2], 'c': [0, 1], 'i': [0, 1, 2], 'o': [0, 1, 2, 4, 8]}
# Value bits probed per kind.
BITS = {'r': 6, 'c': 4, 'i': 17, 'o': 12}
# Step 4 value patterns (low bits of each field; 0 becomes 1).
CHECKS = [0b10110101101, 0b01001010011, 0b11111111111]


# pim_forms names the prototype parameters a, b, c, d by position. SPE2PIM
# names those of __ev_insb (p. 3-403, "d = __ev_insb (a,b,c,s)") and
# __ev_insh (p. 3-404) a, b, c, s, so their "Maps to" operands d, b, s, c are
# a GPR, a GPR and two literals.
KIND_FIX = {'evinsb': 'rrii', 'evinsh': 'rrii'}

# SPE 2.1 mnemonics of the e200z760 RM (ch. 6) that SPE2PIM does not map to
# and the NXP assembler knows. The RM gives the operands in words: a CR field
# for the compares (Table 6-6, as evcmpeq), rD, rA and rB for the others
# (Tables 6-3 and 6-9). Its other extra names are typos for SPE2PIM ones
# (evrndndw[ss|us] for evrnddnw[ss|us], evunkpkhihui for evunpkhihui) or have
# no encoding of their own (evextzh, "use evclrh").
EXTRA = {
    'evcmpeqd': ('crr', '-', 'Z7RM T6-6'),
    'evcmpgtds': ('crr', '-', 'Z7RM T6-6'),
    'evcmpgtdu': ('crr', '-', 'Z7RM T6-6'),
    'evcmpltds': ('crr', '-', 'Z7RM T6-6'),
    'evcmpltdu': ('crr', '-', 'Z7RM T6-6'),
    'evsubfaddwxss': ('rrr', '-', 'Z7RM T6-3'),
    'evpkswgshefrs': ('rrr', '-', 'Z7RM T6-9'),
}


def sub_kinds(kinds):
    """Expand "m" into its offset and base sub-operands."""
    out = []
    for k in kinds:
        out.extend(['o', 'r'] if k == 'm' else [k])
    return out


def render(mnem, kinds, vals):
    """Assembler text for one probe line."""
    ops, i = [], 0
    for k in kinds:
        if k == 'm':
            ops.append('%d(%d)' % (vals[i], vals[i + 1]))
            i += 2
        else:
            ops.append('%d' % vals[i])
            i += 1
    return mnem + (' ' + ','.join(ops) if ops else '')


def assemble(bindir, lines):
    """Assemble lines; return (list of words or None per line, messages).

    Pass 1 finds the lines the assembler refuses; pass 2 assembles the rest,
    each followed by a separator word, and splits the .text bytes on it.
    """
    as_ = os.path.join(bindir, 'powerpc-eabivle-as')
    objcopy = os.path.join(bindir, 'powerpc-eabivle-objcopy')
    msgs = {}
    with tempfile.TemporaryDirectory() as tmp:
        src, obj, binf = (os.path.join(tmp, n) for n in ('p.s', 'p.o', 'p.bin'))
        with open(src, 'w') as f:
            f.write('\n'.join(lines) + '\n')
        r = subprocess.run([as_] + AS_FLAGS + ['-o', obj, src],
                           capture_output=True, text=True)
        for m in re.finditer(r'^.*?:(\d+): (Error|Warning): (.*)$', r.stderr,
                             re.M):
            msgs.setdefault(int(m.group(1)) - 1, []).append(
                m.group(2) + ': ' + m.group(3))
        bad = {n for n, e in msgs.items()
               if any(x.startswith('Error') for x in e)}
        good = [n for n in range(len(lines)) if n not in bad]
        with open(src, 'w') as f:
            for n in good:
                f.write('%s\n.long 0x%08x\n' % (lines[n], SEP))
        subprocess.run([as_] + AS_FLAGS + ['-o', obj, src], check=True,
                       capture_output=True)
        subprocess.run([objcopy, '-O', 'binary', '-j', '.text', obj, binf],
                       check=True)
        data = open(binf, 'rb').read()
    groups, cur = [], []
    for i in range(0, len(data), 4):
        w = int.from_bytes(data[i:i + 4], 'big')
        if w == SEP:
            groups.append(cur)
            cur = []
        else:
            cur.append(w)
    assert len(groups) == len(good), (len(groups), len(good))
    out = [None] * len(lines)
    for n, g in zip(good, groups):
        out[n] = g
    return out, msgs


def bitpos(diff):
    """IBM bit numbers (0 = MSB) set in a 32-bit diff, ascending."""
    return sorted(31 - b for b in range(32) if diff >> b & 1)


def probe_values(k, b):
    """(tag, value) probes for one operand with baseline value b."""
    out = []
    for bit in range(BITS[k]):
        out.append(('bit%d' % bit, b ^ (1 << bit)))
        if b >> bit & 1:
            # Reference pair that avoids b ^ 2^bit (0 may be refused).
            out.append(('alt%d' % bit, b ^ (1 << bit) ^ (1 << (bit + 1))))
    for e in range(1, BITS[k] + 1):
        out.append(('max%d' % e, (1 << e) - 1))
        out.append(('min%d' % e, -(1 << (e - 1))))
        if k == 'o':
            for s in range(1, 4):
                if e > s:
                    out.append(('max%d_%d' % (e, s), (1 << e) - (1 << s)))
    if b:
        out.append(('zero', 0))
    return out


def runs(pos):
    """'31,19-20' for instruction bits listed MSB-first by value bit."""
    out, i = [], 0
    while i < len(pos):
        j = i
        while j + 1 < len(pos) and pos[j + 1] == pos[j] + 1:
            j += 1
        out.append(str(pos[i]) if i == j else '%d-%d' % (pos[i], pos[j]))
        i = j + 1
    return ','.join(out)


def parse_field(f):
    """'6-10<<3', '11-15s' or '31,19-20' -> (bits MSB-first, shift, signed)."""
    m = re.match(r'^([\d,-]+)(s?)(?:<<(\d+))?$', f)
    pos = []
    for r in m.group(1).split(','):
        a, _, b = r.partition('-')
        pos.extend(range(int(a), int(b or a) + 1))
    return pos, int(m.group(3) or 0), bool(m.group(2))


def main():
    index, bindir = sys.argv[1], sys.argv[2]
    forms = pim_forms(index)
    for m, k in KIND_FIX.items():
        forms[m] = (k,) + forms[m][1:]
    forms.update(EXTRA)
    mnems = sorted(forms)

    # Pass A: baselines.
    lines, owner = [], []
    for m in mnems:
        sk = sub_kinds(forms[m][0])
        cands = sorted(itertools.product(*[range(len(BASE[k])) for k in sk]),
                       key=lambda t: (sum(t), t))[:64]
        for t in cands:
            vals = tuple(BASE[k][i] for k, i in zip(sk, t))
            lines.append(render(m, forms[m][0], vals))
            owner.append((m, vals))
    words, msgs = assemble(bindir, lines)
    base, refused = {}, {}
    for n, (m, vals) in enumerate(owner):
        if words[n] is not None:
            base.setdefault(m, (vals, words[n]))
        else:
            refused.setdefault(m, msgs.get(n, ['?'])[0])

    # Pass B: one operand at a time.
    lines, owner = [], []
    for m in base:
        sk = sub_kinds(forms[m][0])
        for j, k in enumerate(sk):
            for tag, v in probe_values(k, base[m][0][j]):
                vals = list(base[m][0])
                vals[j] = v
                lines.append(render(m, forms[m][0], vals))
                owner.append((m, j, tag, v))
    words, msgs = assemble(bindir, lines)
    probes = {}
    for n, (m, j, tag, v) in enumerate(owner):
        probes.setdefault((m, j), {})[tag] = (
            v, words[n][0] if words[n] and len(words[n]) == 1 else None,
            msgs.get(n, [''])[0])

    # Derive the layouts.
    rows, checks = [], []
    for m in mnems:
        kinds, intr, page = forms[m]
        if m not in base:
            rows.append([m, intr, page, kinds, '-', '-', '-', '-',
                         'unknown', refused.get(m, '')])
            continue
        bvals, bwords = base[m]
        if len(bwords) != 1:
            rows.append([m, intr, page, kinds, '-', '-', '-', '-',
                         'irregular', 'expands to %d words' % len(bwords)])
            continue
        bw = bwords[0]
        sk = sub_kinds(kinds)
        fields, ranges, notes, fieldmask, ok = [], [], [], 0, True
        for j, k in enumerate(sk):
            pr = probes[(m, j)]
            vbits = {}
            for bit in range(BITS[k]):
                _, w, _ = pr['bit%d' % bit]
                d = None
                if w is not None:
                    d = w ^ bw
                elif 'alt%d' % bit in pr:
                    _, wa, _ = pr['alt%d' % bit]
                    _, wb, _ = pr.get('bit%d' % (bit + 1), (0, None, ''))
                    if wa is not None and wb is not None:
                        d = wa ^ wb
                if d is None:
                    continue
                if len(bitpos(d)) != 1:
                    ok = False
                    notes.append('op%d bit%d flips %s' % (j, bit, bitpos(d)))
                    continue
                vbits[bit] = bitpos(d)[0]
            acc = sorted(v for v, w, _ in pr.values() if w is not None)
            acc.append(bvals[j])
            lo, hi = min(acc), max(acc)
            signed = lo < 0
            if signed:
                # The sign bit: the most negative accepted value from 0.
                _, w, _ = pr['min%d' % (hi.bit_length() + 1)]
                if w is not None and bvals[j] == 0 and len(bitpos(w ^ bw)) == 1:
                    vbits[hi.bit_length()] = bitpos(w ^ bw)[0]
                else:
                    ok = False
                    notes.append('op%d sign bit not found' % j)
            rng = '%d..%d' % (lo, hi)
            if 'zero' in pr and pr['zero'][1] is None:
                rng += ' !0'
                notes.append('op%d=0: %s' % (j, pr['zero'][2]))
            ranges.append(rng)
            if not vbits:
                fields.append('none')
                notes.append('op%d not encoded' % j)
                ok = False
                continue
            low = min(vbits)
            pos = [vbits[b] for b in sorted(vbits, reverse=True)]
            if sorted(vbits) != list(range(low, low + len(vbits))):
                ok = False
                notes.append('op%d value bits %s' % (j, sorted(vbits)))
            if pos != list(range(pos[0], pos[0] + len(pos))):
                notes.append('op%d split field' % j)
            f = runs(pos)
            f += 's' if signed else ''
            f += ('<<%d' % low) if low else ''
            fields.append(f)
            for p in pos:
                fieldmask |= 1 << (31 - p)
            if hi != ((1 << (len(pos) - signed)) - 1) << low:
                notes.append('op%d range %s' % (j, rng))
        fixed = bw & ~fieldmask & 0xffffffff
        rows.append([m, intr, page, kinds, '0x%08X' % fixed,
                     '0x%08X' % (~fieldmask & 0xffffffff), ';'.join(fields),
                     ';'.join(ranges), 'ok' if ok else 'irregular',
                     '; '.join(notes)])
        if ok:
            for pat in CHECKS:
                vals = []
                for f in fields:
                    pos, sh, sg = parse_field(f)
                    width = len(pos)
                    v = pat & ((1 << width) - 1) or 1
                    if sg and v >> (width - 1):
                        v -= 1 << width
                    vals.append(v << sh)
                checks.append((len(rows) - 1, vals))

    # Step 4: predict a word with every field nonzero.
    lines = [render(rows[ri][0], rows[ri][3], vals) for ri, vals in checks]
    words, msgs = assemble(bindir, lines)
    for n, (ri, vals) in enumerate(checks):
        row = rows[ri]
        pred = int(row[4], 16)
        for f, v in zip(row[6].split(';'), vals):
            pos, sh, _ = parse_field(f)
            v >>= sh
            for i, p in enumerate(reversed(pos)):
                pred |= (v >> i & 1) << (31 - p)
        if words[n] is None:
            got = 'refused: ' + msgs.get(n, ['?'])[0]
        elif words[n] != [pred]:
            got = 'got %s, predicted 0x%08X' % (
                ' '.join('0x%08X' % w for w in words[n]), pred)
        else:
            continue
        row[8] = 'irregular'
        row[9] = '; '.join(x for x in (row[9], 'check %s: %s' % (lines[n], got))
                           if x)

    print('# Generated by plans/tools/probe_spe2_encodings.py from '
          'plans/spe2pim-index.tsv and NXP powerpc-eabivle-as %s.'
          % ' '.join(AS_FLAGS))
    print('# Black-box probe of the assembler (user decision 2026-12-03); '
          'see the script docstring.')
    print('mnemonic\tintrinsic\tpage\tkinds\tfixed\tmask\tfields\tranges\t'
          'status\tnotes')
    for r in rows:
        print('\t'.join(r))


if __name__ == '__main__':
    main()
