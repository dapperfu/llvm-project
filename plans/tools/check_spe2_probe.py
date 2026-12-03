#!/usr/bin/env python3
r"""Check the probed SPE2 encodings against the ones LLVM already has.

Usage:
  python3 -I plans/tools/check_spe2_probe.py plans/spe2-encodings.tsv \
      build/bin/llvm-mc

plans/spe2-encodings.tsv comes from probe_spe2_encodings.py, which derives
encodings from the NXP assembler as a black box. LLVM's SPE 1.1 and EFPU2
encodings cite SPEPEM and the e200 core RMs. For every mnemonic both have,
this assembles the same operand sets with llvm-mc and compares the words
with the ones the probe's layout predicts, so the probe is trusted for the
SPE2-only mnemonics only if it reproduces the manuals everywhere they
overlap.
"""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from probe_spe2_encodings import CHECKS, parse_field, render  # noqa: E402

ATTRS = ['+spe', '+spe,+efpu2', '+spe2', '+spe2,+efpu2']


def rows(path):
    for line in open(path):
        if line.startswith('#') or line.startswith('mnemonic\t'):
            continue
        f = line.rstrip('\n').split('\t')
        if f[8] != 'unknown':
            yield f


def rotate(pat, n):
    """pat rotated right by n within 11 bits."""
    n %= 11
    return (pat >> n | pat << (11 - n)) & 0x7FF


def samples(row):
    """(asm line, predicted word) for all-zero and each CHECKS pattern.

    Each field takes the pattern rotated by a different amount, so that
    operands swapped between the probe's order and LLVM's do not encode
    alike.
    """
    fields = row[6].split(';')
    out = []
    for pat in [0] + CHECKS:
        vals, word = [], int(row[4], 16)
        for j, (f, rng) in enumerate(zip(fields, row[7].split(';'))):
            pos, sh, sg = parse_field(f)
            v = rotate(pat, 3 * j) & ((1 << len(pos)) - 1)
            # rA = 0 is illegal in the modify forms (SPE2PIM 3.2.3); the NXP
            # assembler takes it, LLVM refuses it.
            modify_ra = f == '11-15' and re.match(r'^ev(l|st).*mx$', row[0])
            if v == 0 and ('!0' in rng or modify_ra):
                v = 1
            for i, p in enumerate(reversed(pos)):
                word |= (v >> i & 1) << (31 - p)
            if sg and v >> (len(pos) - 1):
                v -= 1 << len(pos)
            vals.append(v << sh)
        out.append((render(row[0], row[3], vals), word))
    return out


def llvm_encode(mc, attrs, lines):
    """Words per line from llvm-mc, None where it refuses the line."""
    r = subprocess.run([mc, '-triple=powerpc-unknown-eabi', '-mattr=' + attrs,
                        '-show-encoding'], input='\n'.join(lines) + '\n',
                       capture_output=True, text=True)
    bad = {int(m.group(1)) - 1
           for m in re.finditer(r'^<stdin>:(\d+):\d+: error', r.stderr, re.M)}
    encs = re.findall(r'# encoding: \[([^\]]*)\]', r.stdout)
    out, it = [], iter(encs)
    for n in range(len(lines)):
        if n in bad:
            out.append(None)
        else:
            b = [int(x, 16) for x in next(it).split(',')]
            out.append(int.from_bytes(bytes(b), 'big'))
    assert next(it, None) is None
    return out


def main():
    tsv, mc = sys.argv[1], sys.argv[2]
    lines, owner = [], []
    for row in rows(tsv):
        for line, word in samples(row):
            lines.append(line)
            owner.append((row[0], word))
    got = [None] * len(lines)
    for attrs in ATTRS:
        for n, w in enumerate(llvm_encode(mc, attrs, lines)):
            if got[n] is None:
                got[n] = w
    both, only, bad = set(), set(), []
    for (m, want), line, w in zip(owner, lines, got):
        if w is None:
            only.add(m)
        elif w != want:
            bad.append('%s: probe 0x%08X, llvm-mc 0x%08X' % (line, want, w))
        else:
            both.add(m)
    part = only & (both | {b.split(' ')[0] for b in bad})
    print('mnemonics in both: %d (%d operand sets)' %
          (len(both | {b.split(' ')[0] for b in bad}),
           sum(1 for (m, _), w in zip(owner, got) if w is not None)))
    print('mnemonics only in the probe: %d' % len(only - part))
    for m in sorted(part):
        print('  llvm-mc refuses some operand sets of', m)
    print('mismatches: %d' % len(bad))
    for b in bad:
        print('  ' + b)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
