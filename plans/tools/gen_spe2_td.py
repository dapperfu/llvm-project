#!/usr/bin/env python3
r"""Generate PPCInstrSPE2.td, the SPE2 instructions, from the probe table.

Usage:
  pdftotext -layout reference/228988733-*.pdf spe2pim.txt
  python3 -I plans/tools/gen_spe2_td.py plans/spe2-encodings.tsv \
      plans/spe2pim-index.tsv spe2pim.txt \
      llvm/lib/Target/PowerPC/PPCInstrSPE.td \
      > llvm/lib/Target/PowerPC/PPCInstrSPE2.td

Inputs:
  plans/spe2-encodings.tsv  encodings and operand fields, from
                            probe_spe2_encodings.py (a black-box probe of the
                            NXP assembler; user decision 2026-12-03)
  plans/spe2pim-index.tsv   "Maps to" of each intrinsic; "d=a" marks an
                            instruction that also reads its first operand
  spe2pim.txt               SPE2PIM text, for the accumulator: an intrinsic
                            page writes ACC if "Other registers altered" names
                            it or an RTL statement assigns it ("if A=1": only
                            the variant with the bracketed suffix), and reads
                            it if ACC is on the right of an RTL arrow
  PPCInstrSPE.td            the SPE 1.1 and embedded floating-point
                            instructions LLVM already has; they are skipped

Every instruction LLVM does not have yet becomes one def. Operand order and
syntax follow SPE2PIM "Maps to" (the probe's kinds column); register classes
are sperc for vector operands, crrc for CR fields and GPRs for addresses.
Loads and stores take the forms LLVM uses for SPE 1.1: D-form
"rD, d(rA)" with the displacement scaled by the access size (update forms,
"u", refuse 0, SPE2PIM 3.2.2), X-form "rD, rA, rB" (memrr), and the modify
forms "rD, rA, rB" of SPE2PIM 3.2.3, which write rA back. In the modify
forms rA is a 64-bit register other than r0 (mode, offset and length in
a0:31, index in a32:63) and rB a 32-bit GPR.
"""
import collections
import re
import sys

ARROWS = ('←', '¨')   # pdftotext renders the RTL arrow as either
HEADER = re.compile(r'^\s*(_+[A-Za-z0-9_\[\]]+)\s+(_+[A-Za-z0-9_\[\]]+)\s*$')

# Field position -> TableGen field name.
NAMES = {'6-10': 'RT', '11-15': 'RA', '16-20': 'RB', '6-8': 'crD'}


def read_tsv(path):
    rows = []
    for line in open(path):
        if line.startswith('#') or line.startswith('mnemonic\t'):
            continue
        f = line.rstrip('\n').split('\t')
        rows.append(dict(zip(['mnem', 'intr', 'page', 'kinds', 'fixed', 'mask',
                              'fields', 'ranges', 'status', 'notes'], f)))
    return rows


def llvm_mnemonics(path):
    return set(re.findall(r'"([a-z][a-z0-9.]*)[ "]', open(path).read()))


def read_index(path):
    """intrinsic -> "Maps to" text."""
    out = {}
    for line in open(path):
        if line.startswith('__'):
            f = line.rstrip('\n').split('\t')
            out[f[0]] = f[3]
    return out


def acc_usage(pim_path, maps):
    """mnemonic -> (uses ACC, defs ACC), from the SPE2PIM intrinsic pages."""
    lines = open(pim_path, encoding='utf-8').read().split('\n')
    blocks, cur = [], None
    in_defs = False
    for line in lines:
        if re.match(r'^3\.7\.1\s+SPE2 Intrinsic Definitions\s*$', line):
            in_defs = True
        elif re.match(r'^3\.8\s+Basic Instruction Mapping\s*$', line):
            in_defs = False
        if not in_defs:
            continue
        m = HEADER.match(line)
        if m and m.group(1).lstrip('_') == m.group(2).lstrip('_'):
            if cur is None or cur[0] != m.group(1):
                cur = (m.group(1), [])
                blocks.append(cur)
            continue
        if cur:
            cur[1].append(line)
    # intrinsic -> mnemonic (first instruction of its "Maps to").
    by_intr = {i: t.replace('d=a ', '').split(' ')[0]
                for i, t in maps.items() if t != '-' and ';' not in t}
    out = {}
    for header, body in blocks:
        # "Other registers altered" may run onto the next lines.
        altered = ''
        for i, l in enumerate(body):
            if 'Other registers altered' in l:
                altered = l.split('altered', 1)[1]
                for nxt in body[i + 1:i + 3]:
                    if not nxt.strip() or not re.match(r'^\s{20,}\S', nxt):
                        break
                    altered += ' ' + nxt.strip()
        writes = 'ACC' in altered
        cond = bool(re.search(r'\(\s*[Ii]f\s+A\s*=\s*1\s*\)', altered))
        # RTL statements; the layout can put two columns on one line.
        reads = False
        for l in body:
            for seg in re.split(r'\s{3,}', l):
                for a in ARROWS:
                    if a not in seg:
                        continue
                    lhs, rhs = seg.split(a, 1)
                    if 'ACC' in lhs:
                        writes = True
                        cond = cond or bool(re.search(r'\bif\s+A\s*=\s*1',
                                                      lhs))
                    if 'ACC' in rhs:
                        reads = True
        names = {re.sub(r'\[([a-z0-9]+)\]', '', header):
                 False, re.sub(r'\[([a-z0-9]+)\]', r'\1', header): True}
        for intr, bracketed in names.items():
            mnem = by_intr.get(intr)
            if mnem is None:
                continue
            w = writes and (bracketed or not cond)
            u, d = out.get(mnem, (False, False))
            out[mnem] = (u or reads, d or w)
    return out


def parse_field(f):
    m = re.match(r'^([\d,-]+)(s?)(?:<<(\d+))?$', f)
    pos = []
    for r in m.group(1).split(','):
        a, _, b = r.partition('-')
        pos.extend(range(int(a), int(b or a) + 1))
    return pos, int(m.group(3) or 0), bool(m.group(2))


def field_name(f):
    span = f.split('<<')[0].rstrip('s')
    return NAMES.get(span, 'I' + re.sub(r'[,-]', '_', span))


def imm_operand(pos, signed, rng):
    w = len(pos)
    if signed:
        assert w == 5, rng
        return 's5imm'
    if '!0' in rng:
        return 'u%dimm_nz' % w
    return 'u%dimm' % w


def classify(r):
    m = r['mnem']
    if m.startswith('evl') and m not in ('evlvsl', 'evlvsr'):
        kind = 'load'
    elif m.startswith('evst'):
        kind = 'store'
    else:
        return None
    if 'm' in r['kinds']:
        return kind, 'upd' if '!0' in r['ranges'] else 'd'
    if m.endswith('mx'):
        return kind, 'mx'
    assert m.endswith('x'), m
    return kind, 'x'


def tdname(m):
    return m.upper().replace('.', '_rec')


def main():
    tsv, index, pim, spe_td = sys.argv[1:5]
    rows = read_tsv(tsv)
    have = llvm_mnemonics(spe_td)
    maps = read_index(index)
    acc = acc_usage(pim, maps)
    tied = {t.split(' ')[1] for t in maps.values() if t.startswith('d=a ')}
    bad = [r['mnem'] for r in rows if r['status'] != 'ok']
    assert not bad, bad

    # evrndwh has evrndw's encoding (SPE2PIM p. 3-743: one instruction).
    alias = {'evrndwh': 'evrndw'}
    new = [r for r in rows if r['mnem'] not in have and r['mnem'] not in alias]

    classes = collections.OrderedDict()
    defs = []
    for r in new:
        m, kinds = r['mnem'], r['kinds']
        fields = r['fields'].split(';')
        ranges = r['ranges'].split(';')
        ls = classify(r)
        layout = []      # (name, positions)
        ins, outs, asm = [], [], []
        constraint = None
        j = 0
        for k in kinds:
            if k == 'm':
                fo, fb = fields[j], fields[j + 1]
                pos, sh, _ = parse_field(fo)
                nz = 'nz' if '!0' in ranges[j] else ''
                op = 'spe%ddis%s' % (1 << sh, nz)
                layout += [('D', pos), ('RA', parse_field(fb)[0])]
                ins.append('(%s $D, $RA):$dst' % op)
                asm.append('$dst')
                j += 2
                continue
            f = fields[j]
            pos, sh, signed = parse_field(f)
            name = field_name(f)
            layout.append((name, pos))
            if k == 'c':
                ty = 'crrc'
            elif k == 'i':
                ty = imm_operand(pos, signed, ranges[j])
            elif ls and name in ('RA', 'RB'):
                ty = 'gprc'
            else:
                ty = 'sperc'
            first = j == 0 and (not ls or ls[0] == 'load') and k != 'i'
            if first:
                outs.append('%s:$%s' % (ty, name))
            else:
                ins.append('%s:$%s' % (ty, name))
            asm.append('$' + name)
            j += 1
        if ls and ls[1] == 'x':
            # rA, rB as LLVM's SPE 1.1 X-forms: (memrr $RA, $RB).
            ins = [i for i in ins if not i.endswith(('$RA', '$RB'))]
            ins.append('(memrr $RA, $RB):$addr')
            asm = [a for a in asm if a not in ('$RA', '$RB')] + ['$addr']
        if ls and ls[1] in ('upd', 'mx'):
            # The modify forms use all 64 bits of rA: mode, offset and length
            # in a0:31, the index in a32:63; rA = 0 is illegal (3.2.3).
            outs.append('%s:$ea_res' % ('ptr_rc_nor0' if ls[1] == 'upd'
                                        else 'sperc_nor0'))
            constraint = '$RA = $ea_res'
            if ls[1] == 'mx':
                ins = ['sperc_nor0:$RA' if i == 'gprc:$RA' else i for i in ins]
        if m in ('evlvsl', 'evlvsr'):
            ins = ['(memrr $RA, $RB):$addr']
            asm = ['$RT', '$addr']
        if m in tied:
            # "d <- a": rD is also an input (SPE2PIM "Maps to").
            assert outs[0] == 'sperc:$RT' and not constraint, m
            ins.insert(0, 'sperc:$RTi')
            constraint = '$RTi = $RT'
        lay = tuple(sorted(layout, key=lambda x: x[1][0]))
        cname = 'SPE2Form_' + '_'.join(n for n, _ in lay)
        prev = classes.setdefault(cname, lay)
        assert prev == lay, (cname, prev, lay)
        itin = {'load': 'IIC_LdStLoad', 'store': 'IIC_LdStStore'}.get(
            ls[0] if ls else None, 'IIC_VecGeneral')
        if ls and ls[1] in ('upd', 'mx'):
            itin = 'IIC_LdStLoadUpd' if ls[0] == 'load' else 'IIC_LdStSTU'
        u, d = acc.get(m, (False, False))
        defs.append(dict(r=r, cname=cname, outs=outs, ins=ins,
                         asm=m + (' ' + ', '.join(asm) if asm else ''),
                         itin=itin, constraint=constraint, ls=ls,
                         uses=u, defs=d))

    w = sys.stdout.write
    w('''//===-- PPCInstrSPE2.td - The PowerPC SPE2 instructions ---*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// The SPE2 (SPE 2.1) instructions of the e200z760n3 that SPE 1.1 does not
// have. Mnemonics and operand order are those of the SPE2PIM "Maps to" tables
// (SPE2PIM Rev. 1.0-2, 3.7.1; the comment on each def gives the page), plus
// seven of the e200z7 RM ch. 6 (marked Z7RM). No manual gives the SPE2
// encodings: they come from plans/spe2-encodings.tsv, a black-box probe of
// the NXP assembler (plans/tools/probe_spe2_encodings.py), which reproduces
// the SPEPEM encodings of every SPE 1.1 instruction it shares with
// PPCInstrSPE.td. The accumulator uses and defs follow the SPE2PIM pages.
//
// Generated by plans/tools/gen_spe2_td.py. Do not edit.
//
//===----------------------------------------------------------------------===//

class SPE2Form<bits<32> fixed, dag OOL, dag IOL, string asmstr,
               InstrItinClass itin>
    : I<4, OOL, IOL, asmstr, itin> {
  // A range gives its first bit the MSB, which is bit 0 here.
  let Inst{0...31} = fixed;
}
''')
    for cname, lay in classes.items():
        # A displacement(base) operand: the asm parser checks memory operands
        # against the MemriOp flag.
        memri = ', MemriOp' if any(n == 'D' for n, _ in lay) else ''
        w('\nclass %s<bits<32> fixed, dag OOL, dag IOL, string asmstr,\n'
          '%s InstrItinClass itin>\n'
          '    : SPE2Form<fixed, OOL, IOL, asmstr, itin>%s {\n'
          % (cname, ' ' * (len(cname) + 6), memri))
        for name, pos in lay:
            w('  bits<%d> %s;\n' % (len(pos), name))
        for name, pos in lay:
            # Contiguous runs of instruction bits, value bits MSB first.
            i, vb = 0, len(pos) - 1
            while i < len(pos):
                j = i
                while j + 1 < len(pos) and pos[j + 1] == pos[j] + 1:
                    j += 1
                n = j - i + 1
                ib = ('%d' % pos[i] if n == 1 else
                      '%d...%d' % (pos[i], pos[j]))
                if n == len(pos):
                    w('  let Inst{%s} = %s;\n' % (ib, name))
                else:
                    vbs = ('%d' % vb if n == 1 else
                           '%d...%d' % (vb, vb - n + 1))
                    w('  let Inst{%s} = %s{%s};\n' % (ib, name, vbs))
                vb -= n
                i = j + 1
        w('}\n')

    w('\nlet DecoderNamespace = "SPE", Predicates = [HasSPE, HasSPE2] in {\n')
    for d in defs:
        r = d['r']
        lets = []
        uses = ['SPEACC'] if d['uses'] else []
        dfs = (['SPEACC'] if d['defs'] else []) + (
            ['CR0'] if r['mnem'].endswith('.') else [])
        if uses:
            lets.append('Uses = [%s]' % ', '.join(uses))
        if dfs:
            lets.append('Defs = [%s]' % ', '.join(dfs))
        if d['ls']:
            lets.append('mayLoad = 1' if d['ls'][0] == 'load'
                        else 'mayStore = 1')
        cite = ('SPE2PIM p. %s' % r['page'] if not r['page'].startswith('Z7RM')
                else 'e200z7 RM Table %s' % r['page'].split('T')[1])
        w('// %s\n' % cite)
        if lets:
            w('let %s in\n' % ', '.join(lets))
        sfx = (', RegConstraint<"%s">' % d['constraint']
               if d['constraint'] else '')
        w('def %s : %s<0x%s,\n'
          '    (outs %s), (ins %s),\n'
          '    "%s", %s>%s;\n'
          % (tdname(r['mnem']), d['cname'], r['fixed'][2:],
             ', '.join(d['outs']), ', '.join(d['ins']), d['asm'], d['itin'],
             sfx))
    w('} // DecoderNamespace = "SPE", Predicates = [HasSPE, HasSPE2]\n')
    w('''
// SPE2PIM p. 3-743: __ev_rndw and __ev_rndwh are one instruction, evrndw.
// Parse-only (priority 0), so the printer keeps evrndw.
let Predicates = [HasSPE2] in
def : InstAlias<"evrndwh $RT, $RA", (EVRNDW sperc:$RT, sperc:$RA), 0>;
''')
    sys.stderr.write('%d defs, %d classes, %d use ACC, %d def ACC\n' % (
        len(defs), len(classes), sum(d['uses'] for d in defs),
        sum(d['defs'] for d in defs)))


if __name__ == '__main__':
    main()
