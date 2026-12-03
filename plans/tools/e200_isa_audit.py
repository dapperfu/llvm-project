#!/usr/bin/env python3
r"""Check LLVM's e200 instruction set against the instruction tables of the manuals.

Usage:
  python3 -I plans/tools/e200_isa_audit.py [--ref reference] [--bin build-e200/bin]
      [--txt DIR] [--gnu DIR] [CHECK...]

The manuals in reference/ are converted with pdftotext -layout into --txt
(default: a directory under /tmp), once. Each check decodes the words that a
table defines with llvm-mc --disassemble --show-inst for the core the table
belongs to, and compares the instruction LLVM names (the mnemonic of its
TableGen record, so aliases do not matter) with the table's mnemonic:

  booke       "Instructions Sorted by Mnemonic" of the e200z1, e200z3, e200z4,
              e200z6, e200z759n3 and e200z760n3 RMs (Book E rows), each word
              also re-assembled with llvm-mc
  vlepem      VLEPEM Table B-2, VLE and shared rows, in VLE mode (-mcpu=e200z4)
  spepem      SPEPEM Table B-1 (-mcpu=e500, which has the double-precision
              instructions)
  efpu-spe    EFPU and SPE opcode tables of the core RMs: e200z4 RM ch. 6,
              e200z759n3 RM Tables 5-16, 5-17, 6-8 to 6-11, e200z7 RM Tables
              5-16, 5-17
  z3-full     e200z3 RM Table 112, the full instruction listing (mnemonics)
  simplified  the VLEPIM Table A-23 simplified mnemonics against the
              instructions they stand for
  mpc5744p    the e200z4251n3 of the MPC5744P (-mcpu=e200z4251n3): every
              mnemonic of MPC5744P RM Tables 15-4, 15-5 and 15-6 is known, the
              mpure/mpuwe/mpusync words of 15.9.3-15.9.5 and the decorated
              load and store words of Table 34-1 decode, and of SPEPEM
              Table B-1 and e200z4 RM ch. 6 only the scalar single-precision
              efs* rows decode (no SPE APU, 32-bit GPRs)
  gnu16       (needs --gnu) every 16-bit VLE word decoded by llvm-objdump and
              by the NXP GNU objdump, as a differential oracle only

Rows that the manuals mark as not implemented, and known errors in the
manuals, are listed in KNOWN with the reason; anything else is reported and
makes the exit status 1. LLVM tools only, except the optional gnu16 check.
"""
import argparse
import concurrent.futures
import json
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

PDF = {
    'Z1RM': 'e200z1RM', 'Z3RM': 'um0434-e200z3-powerpc-core-reference-manual-stmicroelectronics',
    'Z4RM': 'e200Z4', 'Z6RM': 'E200Z6_RM', 'Z759CRM': 'e200z759CRM', 'Z7RM': 'e200z760RM',
    'VLEPEM': 'VLEPEM', 'VLEPIM': 'VLEPIM', 'SPEPEM': 'SPEPEM',
    'MPC5744PRM': 'MPC5744PRM-cankao',
}

# (manual, first heading, end heading, -mcpu, -mattr) of each Book E index.
BOOKE = {
    'z1': ('Z1RM', r'^3\.12\.1\s+Instruction Index Sorted by Mnemonic$',
           r'^3\.12\.2\s+Instruction Index Sorted by Opcode$', 'e200z1', ''),
    'z3': ('Z3RM', r'^5\.13\.1\s+Instruction index sorted by mnemonic$',
           r'^5\.13\.2\s+Instruction index sorted by opcode$', 'e200z3', ''),
    'z4': ('Z4RM', r'^3\.18\.1\s+Instruction Index Sorted by Mnemonic$',
           r'^3\.18\.2\s+Instruction Index Sorted by Opcode$', 'e200z4', ''),
    'z6': ('Z6RM', r'^3\.9\.1\s+Instruction Index Sorted by Mnemonic$',
           r'^3\.9\.2\s+Instruction Index Sorted by Opcode$', 'e200z6', ''),
    'z759': ('Z759CRM', r'^3\.17\.1\s+Instruction index sorted by mnemonic$',
             r'^3\.17\.2\s+Instruction index sorted by opcode$', 'e200z7', '-spe2'),
    'z760': ('Z7RM', r'Table 3-2\. Instructions Sorted by Mnemonic$',
             r'Table 3-3\. Instructions Sorted by Opcode$', 'e200z7', ''),
}

# Mnemonic -> reason, for rows LLVM does not (and should not) name as listed.
FP = ('the core has no floating-point unit: unimplemented-instruction or '
      'FP-unavailable exception (e200z3 RM Table 100, footnote 1 of Table 110)')
KNOWN = {
    'booke': {
        'cmp': 'LLVM names the 32-bit form (L = 0) cmpw',
        'cmpi': 'LLVM names the 32-bit form (L = 0) cmpwi',
        'cmpl': 'LLVM names the 32-bit form (L = 0) cmplw',
        'cmpli': 'LLVM names the 32-bit form (L = 0) cmplwi',
        'msync': 'same word as sync 0; LLVM prints sync (msync assembles)',
        'lswx': 'string instructions are unsupported (e200 RMs, "Unsupported Instructions")',
        'stswx': 'string instructions are unsupported (e200 RMs, "Unsupported Instructions")',
        'mfdcrx': 'unsupported (e200 RMs, "Unsupported Instructions")',
        'mtdcrx': 'unsupported (e200 RMs, "Unsupported Instructions")',
        'mfapidi': 'unsupported (e200 RMs, "Unsupported Instructions")',
        'dcbtlst': 'e200z6 RM Table 3-9 typo for dcbtls (same opcode)',
    },
    'vlepem': {
        'cmp': 'LLVM names the 32-bit form cmpw', 'cmpl': 'LLVM names the 32-bit form cmplw',
        'mbar': 'mbar 0 is the eieio word; LLVM prints eieio (mbar assembles)',
        'mfdcrx': 'unsupported on e200', 'mtdcrx': 'unsupported on e200',
        'mfdcrux': 'unsupported on e200', 'mtdcrux': 'unsupported on e200',
        'mfocrf': 'needs a one-bit FXM; Table B-2 lists FXM = 0',
        'mtocrf': 'needs a one-bit FXM; Table B-2 lists FXM = 0',
        'evmwhsmfaaw': 'in VLEPEM only; not in SPEPEM or any e200 RM',
        'evmwhsmfanw': 'in VLEPEM only; not in SPEPEM or any e200 RM',
        'evmwhsmiaaw': 'in VLEPEM only; not in SPEPEM or any e200 RM',
        'evmwhsmianw': 'in VLEPEM only; not in SPEPEM or any e200 RM',
        'evmwhssfaaw': 'in VLEPEM only; not in SPEPEM or any e200 RM',
        'evmwhssfanw': 'in VLEPEM only; not in SPEPEM or any e200 RM',
        'evmwhssianw': 'in VLEPEM only; not in SPEPEM or any e200 RM',
        'evmwhumiaaw': 'in VLEPEM only; not in SPEPEM or any e200 RM',
        'evmwhumianw': 'in VLEPEM only; not in SPEPEM or any e200 RM',
        'evmwhusiaaw': 'SPEPEM opcode tables only, no instruction page, in no e200 RM',
        'evmwhusianw': 'SPEPEM opcode tables only, no instruction page, in no e200 RM',
    },
    'spepem': {
        'evmwhusiaaw': 'SPEPEM opcode tables only, no instruction page, in no e200 RM',
        'evmwhusianw': 'SPEPEM opcode tables only, no instruction page, in no e200 RM',
        'evrndw': 'SPEPEM Table B-1 shows UIMM in the rB field; the page says rD,rA',
    },
    'mpc5744p': {
        'e_dni': 'Debug Notify Interrupt: no reference in reference/ encodes it',
        'se_dni': 'Debug Notify Interrupt: no reference in reference/ encodes it',
    },
    'z3-full': {
        'mfdcrx': 'Table 112 lists it, Table 100 says unsupported',
        'mtdcrx': 'Table 112 lists it, Table 100 says unsupported',
        'evmwlsmi': 'e200z3 RM typo for evmwlumi ("Low Unsigned, Modulo, Integer")',
    },
}
# VLEPEM Table B-2 copies the efd* opcodes into the efs* rows (the VLE shared
# table uses the EREF and SPEPEM opcodes instead); categories not on e200.
VLEPEM_SKIP_CATS = {'VEC', '64', 'LIM', 'E.CD', 'E.CI', 'E.PC', 'E.PD', 'MA', 'SP.FD', 'SP.FS'}


def text(args, key):
    path = os.path.join(args.txt, PDF[key] + '.txt')
    if not os.path.exists(path):
        os.makedirs(args.txt, exist_ok=True)
        subprocess.run(['pdftotext', '-layout', os.path.join(args.ref, PDF[key] + '.pdf'), path],
                       check=True)
    return open(path, encoding='utf-8', errors='replace').read()


def records(args):
    """Instruction record name -> mnemonic of its AsmString."""
    out = subprocess.run([os.path.join(args.bin, 'llvm-tblgen'), '--dump-json',
                          '-I', os.path.join(ROOT, 'llvm/include'),
                          '-I', os.path.join(ROOT, 'llvm/lib/Target/PowerPC'),
                          os.path.join(ROOT, 'llvm/lib/Target/PowerPC/PPC.td')],
                         capture_output=True, text=True, check=True).stdout
    d = json.loads(out)
    res = {}
    for n in d['!instanceof']['Instruction']:
        a = d[n].get('AsmString') or ''
        res[n] = a.split()[0].split('$')[0] if a.split() else ''
    return res


def decode(args, word, nbytes, cpu, attrs=''):
    """(record, text) llvm-mc decodes word as, or (None, None)."""
    a = [os.path.join(args.bin, 'llvm-mc'), '--disassemble', '--show-inst',
         '-triple=powerpc-unknown-eabi', '-mcpu=' + cpu]
    if attrs:
        a.append('-mattr=' + attrs)
    p = subprocess.run(a, input=' '.join('0x%02x' % b for b in word.to_bytes(nbytes, 'big')),
                       capture_output=True, text=True)
    for line in p.stdout.split('\n'):
        m = re.search(r'<MCInst #\d+ (\w+)', line)
        if m:
            return m.group(1), line.split('#')[0].strip()
    return None, None


def assemble(args, line, cpu, attrs=''):
    a = [os.path.join(args.bin, 'llvm-mc'), '-triple=powerpc-unknown-eabi', '-mcpu=' + cpu,
         '--show-encoding']
    if attrs:
        a.append('-mattr=' + attrs)
    p = subprocess.run(a, input=line + '\n', capture_output=True, text=True)
    m = re.search(r'encoding: \[([^\]]*)\]', p.stdout)
    return m.group(1) if m else 'error: ' + p.stderr.strip().split('\n')[0]


def pmap(fn, items):
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as ex:
        return list(ex.map(fn, items))


class Report:
    def __init__(self):
        self.bad = 0

    def check(self, name, rows, known):
        """rows: (mnemonic, ok, detail)."""
        ok = sum(1 for r in rows if r[1])
        kn = [r for r in rows if not r[1] and r[0] in known]
        bad = [r for r in rows if not r[1] and r[0] not in known]
        print('%-24s %4d rows: %4d ok, %3d known exceptions, %3d unexpected' %
              (name, len(rows), ok, len(kn), len(bad)))
        for r in kn:
            print('    known  %-12s %s' % (r[0], known[r[0]]))
        for r in bad:
            print('    ERROR  %-12s %s' % (r[0], r[2]))
        self.bad += len(bad)


# --- booke -----------------------------------------------------------------
ROW = re.compile(r'^\s*([A-Z][A-Z0-9-]*|\?\?)?\s+([01]{6})\s+([-/?01]{5})\s*([-/?01]{5,6})'
                 r'\s*([-/?01])?\s+([a-z][a-z0-9_.]*)(\s?\(\d\))?(?:\s+(.*))?$')
FILLS = [(3, 4, 5), (0, 0, 0), (3, 0, 0), (0, 4, 5), (3, 4, 0), (12, 2, 0), (8, 0, 0)]
EXTFILL = '00010111010'


def booke_rows(t, start, end):
    lines = t.split('\n')
    i = next(k for k, l in enumerate(lines) if k > 2000 and re.search(start, l.strip()))
    j = next(k for k, l in enumerate(lines) if k > i and re.search(end, l.strip()))
    for l in lines[i:j]:
        l = l.replace('\u2013', '-').replace('\u2014', '-')
        l = re.sub(r'(/ ){4,}/(\d) /', lambda m: '///// ////' + m.group(2) + ' /', l)
        m = ROW.match(l)
        if not m:
            continue
        mn, fn = m.group(6), m.group(7)
        mm = re.match(r'(.*[a-z.])(\d)$', mn)
        if mm and mn not in ('mtfsb0', 'mtfsb1', 'mtfsb0.', 'mtfsb1.'):
            mn, fn = mm.group(1), mm.group(2)
        ext = (m.group(3) + m.group(4) + (m.group(5) or ''))
        yield mn, m.group(2), ext


def booke_word(prim, ext, fill):
    a, b, c = fill
    w = int(prim, 2) << 26 | a << 21 | b << 16 | c << 11
    for k, ch in enumerate(ext):
        v = {'0': 0, '1': 1, '/': 0, '?': 0, '-': int(EXTFILL[k])}[ch]
        w |= v << (31 - (21 + k))
    return w


def check_booke(args, rec, rep):
    fp = re.compile(r'^(f[a-z]|lf|stf|mcrfs|mffs|mtfs)')
    for core, (doc, s, e, cpu, attrs) in BOOKE.items():
        rows = list(booke_rows(text(args, doc), s, e))

        def one(r):
            mn, prim, ext = r
            first = None
            for fill in FILLS:
                w = booke_word(prim, ext, fill)
                op, txt = decode(args, w, 4, cpu, attrs)
                if not op:
                    continue
                if rec.get(op) == mn:
                    enc = assemble(args, txt, cpu, attrs)
                    good = enc.startswith('error') is False and (
                        not all(re.fullmatch(r'0x[0-9a-f]{2}', x) for x in enc.split(',')) or
                        int(''.join(x[2:] for x in enc.split(',')), 16) == w)
                    if good:
                        return (mn, True, '')
                    first = first or (mn, False, '%08x %s re-assembles as [%s]' % (w, txt, enc))
                else:
                    first = first or (mn, False, '%08x decodes as %s (%s)' % (w, op, txt))
            return first or (mn, False, 'no fill decodes')
        res = pmap(one, rows)
        known = dict(KNOWN['booke'])
        for r in res:
            if fp.match(r[0]):
                known[r[0]] = FP
        rep.check('booke %s (%s%s)' % (core, cpu, ' ' + attrs if attrs else ''), res, known)


# --- vlepem ----------------------------------------------------------------
B2 = re.compile(r'^\s*([A-Z][A-Z0-9_-]*)\s+([0-9A-F]{4}(?:[0-9A-F]{4}|----)?)\s+'
                r'([A-Z0-9.\s]*?)\s+([a-z][a-z0-9_.\[\]]*)\s+(.*)$')
RC = {'SCI8': 0x800, 'RR': 0x100, 'OIM5': 0x200}
LK = {'BD8': 0x100, 'C': 0x1, 'BD24': 0x1, 'BD15': 0x1}


def expand(mn):
    base = re.sub(r'\[.*', '', mn)
    res = [(base, False, False, False)]
    for o in re.findall(r'\[([^\]]*)\]', mn):
        if o == 'o':
            res += [(b + 'o', True, r, l) for b, _, r, l in res]
        elif o == '.':
            res += [(b + '.', v, True, l) for b, v, _, l in res]
        elif o == 'l':
            res += [(b + 'l', v, r, True) for b, v, r, _ in res]
    return res


def check_vlepem(args, rec, rep):
    t = text(args, 'VLEPEM').split('\n')
    i = next(k for k, l in enumerate(t) if k > 4000 and 'Table B-2. VLE Instruction Set Sorted by Mnemonic' in l)
    j = next(k for k, l in enumerate(t) if k > i and 'Table B-3.' in l)
    items = []
    for l in t[i:j]:
        m = B2.match(l)
        if not m:
            continue
        form, op, mid, mn = m.group(1), m.group(2), m.group(3).split(), m.group(4)
        cat = mid[-1] if mid else ''
        if cat in VLEPEM_SKIP_CATS:
            continue
        n = 2 if op.endswith('----') or len(op) == 4 else 4
        base = int(op.replace('----', ''), 16)
        for name, ov, rc, lk in expand(mn):
            w = base | (0x400 if ov else 0) | (RC.get(form, 1) if rc else 0) | (LK.get(form, 1) if lk else 0)
            items.append((name, w, n))

    def one(it):
        name, w, n = it
        op, txt = decode(args, w, n, 'e200z4', '+vle')
        return (name, rec.get(op) == name, '%0*x decodes as %s (%s)' % (2 * n, w, op, txt))
    rep.check('vlepem Table B-2', pmap(one, items), KNOWN['vlepem'])


# --- spepem / efpu-spe -------------------------------------------------------
FIELD = {'rd': '00011', 'rs': '00011', 'ra': '00100', 'rb': '00101', 'uimm': '00110',
         'simm': '00110', 'crfd': '001', 'crfs': '001', 'uimm1': '00110', 'uimm2': '00110',
         'uimm3': '00110'}


def spe_word(toks):
    bits = ''
    for t in toks:
        tl = t.lower()
        if re.fullmatch(r'[01]+', t):
            bits += t
        elif tl in FIELD:
            bits += FIELD[tl]
        elif t == '///':
            bits += '00000'
        elif t == '/':
            bits += '0'
        elif re.fullmatch(r'\d', t):
            continue          # footnote marker after UIMM
        else:
            break
        if len(bits) >= 26:
            break
    return (4 << 26) | int(bits, 2) if len(bits) == 26 else None


def check_table(args, rec, rep, name, rows, cpu, attrs, known):
    """rows: (mnemonic, word) or (mnemonic, word, implemented); a row the
    manual marks as not implemented must not decode."""
    def one(r):
        mn, w, impl = (r + (True,))[:3]
        if w is None:
            return (mn, False, 'table row not parsed')
        op, txt = decode(args, w, 4, cpu, attrs)
        if not impl:
            return (mn, op is None, '%08x decodes as %s (%s), but the table says not implemented'
                    % (w, op, txt))
        return (mn, rec.get(op) == mn, '%08x decodes as %s (%s)' % (w, op, txt))
    rep.check(name, pmap(one, rows), known)


def spepem_rows(args):
    t = text(args, 'SPEPEM').split('\n')
    i = next(k for k, l in enumerate(t) if k > 10000 and 'Table B-1. Instructions (Binary) by Mnemonic' in l)
    j = next(k for k, l in enumerate(t) if k > i and 'Table B-2.' in l)
    rows = []
    for l in t[i:j]:
        m = re.match(r'^\s*([a-z][a-z0-9.]*)\s+((?:[01]\s+){6})(.*?)\s+(EVX|EFX|X|EVSEL|D|XO)\s+([a-z][a-z0-9.]*)\s*$', l)
        if m and m.group(1) == m.group(5) and m.group(1) != 'evsel':
            # Footnote markers: "UIMM1" or "UIMM 1" (at most one space).
            mid = re.sub(r'UIMM ?[1-3](?=\s{2})', 'UIMM', m.group(3))
            rows.append((m.group(1), spe_word(mid.split())))
    return rows


def check_spepem(args, rec, rep):
    check_table(args, rec, rep, 'spepem Table B-1', spepem_rows(args), 'e500', '',
                KNOWN['spepem'])


def core_table_rows(t, start, end):
    lines = t.split('\n')
    i = next(k for k, l in enumerate(lines) if start in l and '....' not in l)
    j = next(k for k, l in enumerate(lines) if k > i and end in l and '....' not in l)
    for l in lines[i:j]:
        m = re.match(r'^\s*([a-z][a-z0-9.]*)\s+4\s+(.*)$', l)
        if m and m.group(1) != 'evsel':
            # efscfd: "optional, not implemented" (e200z4 RM Table 6-17).
            yield m.group(1), spe_word(m.group(2).split()), 'not implemented' not in l and \
                'optional, not' not in l


def check_efpu_spe(args, rec, rep):
    tables = [
        ('Z4RM', 'Table 6-15. Opcode Space Division', 'Chapter 7', 'e200z4', '', 'e200z4 RM ch. 6 EFPU2'),
        ('Z759CRM', 'Table 5-15. Opcode space division', 'Table 5-17. Embedded scalar single', 'e200z7', '-spe2',
         'e200z759 RM Table 5-16'),
        ('Z759CRM', 'Table 5-17. Embedded scalar single', 'Chapter 6', 'e200z7', '-spe2', 'e200z759 RM Table 5-17'),
        ('Z759CRM', 'Table 6-8. Opcodes for integer simple', 'Table 6-11. Opcodes for complex integer', 'e200z7',
         '-spe2', 'e200z759 RM Tables 6-8..6-10'),
        ('Z7RM', 'Table 5-15. Opcode Space Division', 'Chapter 6', 'e200z7', '', 'e200z7 RM Tables 5-16, 5-17'),
    ]
    for doc, s, e, cpu, attrs, name in tables:
        t = text(args, doc)
        # Skip the table of contents: start at the last occurrence.
        k = t.rfind(s)
        rows = list(core_table_rows(t[k - 10:], s, e))
        check_table(args, rec, rep, name, rows, cpu, attrs, {})


# --- z3-full -----------------------------------------------------------------
def accepted(args, mnems, cpu, attrs):
    """Mnemonics llvm-mc knows: assembling the bare mnemonic gives no
    'invalid instruction' error."""
    a = [os.path.join(args.bin, 'llvm-mc'), '-triple=powerpc-unknown-eabi', '-mcpu=' + cpu,
         '-filetype=null'] + (['-mattr=' + attrs] if attrs else [])
    p = subprocess.run(a, input='\n'.join(mnems) + '\n', capture_output=True, text=True)
    unknown = set()
    for m in re.finditer(r'<stdin>:(\d+):\d+: error: invalid instruction', p.stderr):
        unknown.add(mnems[int(m.group(1)) - 1])
    return [(mn, mn not in unknown, 'unknown mnemonic') for mn in mnems]


def check_z3_full(args, rec, rep):
    t = text(args, 'Z3RM').split('\n')
    i = next(k for k, l in enumerate(t) if k > 7000 and l.startswith('Table 112. Full instruction listing'))
    j = next(k for k, l in enumerate(t) if k > i and re.match(r'^\s*6\.1\s', l))
    rows = {}
    for l in t[i:j]:
        m = re.match(r'^\s+([a-z][a-z0-9_.]*)\s+(\S.*?)\s{2,}(Book E|SPE|VLE \(\d+-bit opcodes\)|EIS|Debug)\s*$', l)
        if m:
            mn = re.sub(r'(?<=[a-z.])[1-5]$', '', m.group(1))   # footnote marker
            rows.setdefault(m.group(3).split(' (')[0], []).append(mn)
    fp = re.compile(r'^(f[a-z]|lf|stf|mcrfs|mffs|mtfs)')
    for src, mns in sorted(rows.items()):
        res = accepted(args, mns, 'e200z3', '+vle' if src == 'VLE' else '')
        known = dict(KNOWN['z3-full'])
        known.update({r[0]: FP for r in res if fp.match(r[0])})
        rep.check('z3-full %s' % src, res, known)


# --- simplified ----------------------------------------------------------------
# VLEPIM Table A-23 (and A-1, A-2, A-20) with operands, and what each stands for.
SIMPLIFIED = '''
e_bdnz L|e_bc 2, 0, L
e_bdnzl L|e_bcl 2, 0, L
e_bdz L|e_bc 3, 0, L
e_bdzl L|e_bcl 3, 0, L
e_beq cr1, L|e_bc 1, 6, L
se_beq L|se_bc 1, 2, L
e_beql cr1, L|e_bcl 1, 6, L
e_bf 5, L|e_bc 0, 5, L
se_bf 3, L|se_bc 0, 3, L
e_bfl 5, L|e_bcl 0, 5, L
e_bge cr2, L|e_bc 0, 8, L
se_bge L|se_bc 0, 0, L
e_bgel cr2, L|e_bcl 0, 8, L
e_bgt cr3, L|e_bc 1, 13, L
se_bgt L|se_bc 1, 1, L
e_bgtl cr3, L|e_bcl 1, 13, L
e_ble cr1, L|e_bc 0, 5, L
se_ble L|se_bc 0, 1, L
e_blel cr1, L|e_bcl 0, 5, L
e_blt cr1, L|e_bc 1, 4, L
se_blt L|se_bc 1, 0, L
e_bltl cr1, L|e_bcl 1, 4, L
e_bne cr1, L|e_bc 0, 6, L
se_bne L|se_bc 0, 2, L
e_bnel cr1, L|e_bcl 0, 6, L
e_bng cr1, L|e_bc 0, 5, L
se_bng L|se_bc 0, 1, L
e_bngl cr1, L|e_bcl 0, 5, L
e_bnl cr1, L|e_bc 0, 4, L
se_bnl L|se_bc 0, 0, L
e_bnll cr1, L|e_bcl 0, 4, L
e_bns cr1, L|e_bc 0, 7, L
se_bns L|se_bc 0, 3, L
e_bnsl cr1, L|e_bcl 0, 7, L
e_bnu cr1, L|e_bc 0, 7, L
se_bnu L|se_bc 0, 3, L
e_bnul cr1, L|e_bcl 0, 7, L
e_bso cr1, L|e_bc 1, 7, L
se_bso L|se_bc 1, 3, L
e_bsol cr1, L|e_bcl 1, 7, L
e_bt 5, L|e_bc 1, 5, L
se_bt 3, L|se_bc 1, 3, L
e_btl 5, L|e_bcl 1, 5, L
e_bun cr1, L|e_bc 1, 7, L
se_bun L|se_bc 1, 3, L
e_bunl cr1, L|e_bcl 1, 7, L
e_clrlslwi 3, 4, 10, 4|e_rlwinm 3, 4, 4, 6, 27
e_clrlwi 3, 4, 7|e_rlwinm 3, 4, 0, 7, 31
e_clrrwi 3, 4, 7|e_rlwinm 3, 4, 0, 0, 24
cmplw 1, 3, 4|cmpl 1, 0, 3, 4
e_cmplwi 1, 3, 100|e_cmpli 1, 3, 100
e_cmplwi 0, 3, 1000|e_cmpl16i 3, 1000
cmpw 1, 3, 4|cmp 1, 0, 3, 4
e_cmpwi 1, 3, 100|e_cmpi 1, 3, 100
e_cmpwi 0, 3, -1000|e_cmp16i 3, -1000
e_extlwi 3, 4, 5, 6|e_rlwinm 3, 4, 6, 0, 4
e_extrwi 3, 4, 5, 6|e_rlwinm 3, 4, 11, 27, 31
e_inslwi 3, 4, 5, 6|e_rlwimi 3, 4, 26, 6, 10
e_insrwi 3, 4, 5, 6|e_rlwimi 3, 4, 21, 6, 10
iseleq 3, 4, 5|isel 3, 4, 5, 2
iselgt 3, 4, 5|isel 3, 4, 5, 1
isellt 3, 4, 5|isel 3, 4, 5, 0
e_la 3, 100(4)|e_add16i 3, 4, 100
e_nop|e_ori 0, 0, 0
se_nop|se_or 0, 0
not 3, 4|nor 3, 4, 4
e_rotlwi 3, 4, 5|e_rlwinm 3, 4, 5, 0, 31
e_rotrwi 3, 4, 5|e_rlwinm 3, 4, 27, 0, 31
sub 3, 4, 5|subf 3, 5, 4
sub. 3, 4, 5|subf. 3, 5, 4
subo 3, 4, 5|subfo 3, 5, 4
subo. 3, 4, 5|subfo. 3, 5, 4
subc 3, 4, 5|subfc 3, 5, 4
subc. 3, 4, 5|subfc. 3, 5, 4
subco 3, 4, 5|subfco 3, 5, 4
subco. 3, 4, 5|subfco. 3, 5, 4
e_sub16i 3, 4, 100|e_add16i 3, 4, -100
e_sub2i. 3, 100|e_add2i. 3, -100
e_sub2is 3, 100|e_add2is 3, -100
e_subi 3, 4, 1|e_addi 3, 4, -1
e_subic 3, 4, 1|e_addic 3, 4, -1
e_subic. 3, 4, 1|e_addic. 3, 4, -1
trap|tw 31, 0, 0
tweq 3, 4|tw 4, 3, 4
twge 3, 4|tw 12, 3, 4
twgt 3, 4|tw 8, 3, 4
twle 3, 4|tw 20, 3, 4
twlge 3, 4|tw 5, 3, 4
twlgt 3, 4|tw 1, 3, 4
twlle 3, 4|tw 6, 3, 4
twllt 3, 4|tw 2, 3, 4
twlng 3, 4|tw 6, 3, 4
twlnl 3, 4|tw 5, 3, 4
twlt 3, 4|tw 16, 3, 4
twne 3, 4|tw 24, 3, 4
twng 3, 4|tw 20, 3, 4
twnl 3, 4|tw 12, 3, 4
mtcr 3|mtcrf 255, 3
mr. 3, 4|or. 3, 4, 4
'''
# Not checked: e_slwi and e_srwi, which Table A-23 lists as e_rlwinm forms but
# VLEPEM defines as X-form instructions (LLVM uses those), and twlge, where
# Table A-23 says tw 12 but Table A-19 gives lge = 5 (checked against 5).


def check_simplified(args, rec, rep):
    pairs = [l.split('|') for l in SIMPLIFIED.strip().split('\n')]

    def one(p):
        a = assemble(args, 'L:\n' + p[0], 'e200z4', '+vle')
        b = assemble(args, 'L:\n' + p[1], 'e200z4', '+vle')
        return (p[0].split()[0], a == b and not a.startswith('error'), '%s -> [%s], %s -> [%s]' % (p[0], a, p[1], b))
    rep.check('simplified VLEPIM A-23', pmap(one, pairs), {})


# --- gnu16 -------------------------------------------------------------------
def norm(t):
    t = t.split('#')[0].split('<')[0].strip()
    if not t or t.startswith(('.long', '.short', '(bad)')) or t.startswith('<unknown>'):
        return 'INVALID'
    mn, _, ops = t.partition(' ')
    ops = re.sub(r'\b(r|cr)(\d+)\b', r'\2', ops.replace(' ', '').replace('\t', ''))
    ops = re.sub(r'-?0x[0-9a-fA-F]+|-?\b\d+\b',
                 lambda m: str(int(m.group(0), 16) if 'x' in m.group(0) else int(m.group(0))), ops)
    return mn + ' ' + ops


def objdump(path):
    d = {}
    for line in open(path):
        m = re.match(r'^\s*([0-9a-f]+):\s*(.*)$', line.rstrip())
        if m:
            d[int(m.group(1), 16)] = m.group(2).strip()
    return d


def check_gnu16(args, rec, rep):
    if not args.gnu:
        print('gnu16: skipped (no --gnu)')
        return
    words = [w for w in range(0x10000) if not w & 0x1000]
    with tempfile.TemporaryDirectory() as tmp:
        s = os.path.join(tmp, 'h16.s')
        with open(s, 'w') as f:
            f.write('.section .text,"axv"\n')
            for w in words:
                f.write('.short 0x%04x\n.short 0x4400\n' % w)   # each word then se_nop
        o = os.path.join(tmp, 'h16.o')
        subprocess.run([os.path.join(args.bin, 'llvm-mc'), '-triple=powerpc-unknown-eabi', '-mcpu=e200z4',
                        '-mattr=+vle', '-filetype=obj', s, '-o', o], check=True)
        for tool, out in ((os.path.join(args.bin, 'llvm-objdump'), 'l.txt'),
                          (os.path.join(args.gnu, 'powerpc-eabivle-objdump'), 'g.txt')):
            flag = '--mcpu=e200z4' if 'llvm' in tool else '-Me200z4'
            with open(os.path.join(tmp, out), 'w') as f:
                subprocess.run([tool, '-d', flag, '--no-show-raw-insn', o], stdout=f, check=True)
        a, b = objdump(os.path.join(tmp, 'l.txt')), objdump(os.path.join(tmp, 'g.txt'))
    rows = []
    for k, w in enumerate(words):
        x, y = norm(a.get(4 * k, '')), norm(b.get(4 * k, ''))
        rows.append(('%04x' % w if x != y else x, x == y, 'llvm %r, gnu %r' % (a.get(4 * k), b.get(4 * k))))
    known = {'000c': 'se_rfgi: Power ISA 2.07B only, in no e200 RM (not defined)',
             '000f': 'se_dnh: e200z4 RM 3.11.1; GNU objdump does not know it'}
    rep.check('gnu16 differential', rows, known)


# --- mpc5744p ------------------------------------------------------------------
def check_mpc5744p(args, rec, rep):
    if not os.path.exists(os.path.join(args.ref, PDF['MPC5744PRM'] + '.pdf')):
        print('mpc5744p                 skipped: reference/%s.pdf is missing' % PDF['MPC5744PRM'])
        return
    cpu = 'e200z4251n3'
    t = text(args, 'MPC5744PRM').split('\n')
    # Tables 15-4 and 15-5 (instruction timing by mnemonic) and 15-6 (EFPU),
    # after the table of contents.
    i = next(k for k, l in enumerate(t) if k > 30000 and
             'Table 15-4. Instruction timing by mnemonic' in l)
    j = next(k for k, l in enumerate(t) if k > i and 'Table 15-7. LSP simple' in l)
    mns = []
    for l in t[i:j]:
        m = re.match(r'^\s+([a-z][a-z0-9_]*)(\[\.\]|\.)?(?:\s+\(except\b.*|\s{2,}\S.*)$', l)
        if m and m.group(1) not in ('integer', 'loads', 'stores'):
            base, rc = m.group(1), m.group(2)
            for mn in ([base, base + '.'] if rc == '[.]' else [base + (rc or '')]):
                if mn not in mns:
                    mns.append(mn)
    rep.check('mpc5744p Tables 15-4..15-6', accepted(args, mns, cpu, ''), KNOWN['mpc5744p'])

    # 15.9.3-15.9.5: primary opcode 31, bit 6 = 1, bits 7-20 reserved, XO.
    rows = []
    for mn in ('mpure', 'mpuwe', 'mpusync'):
        k = max(k for k, l in enumerate(t) if re.search(r'Instruction \(%s\)$' % mn, l))
        f = next(re.match(r'^\s*31\s+1\s+///\s+([01]{10})\s+/\s*$', l) for l in t[k:k + 20]
                 if re.match(r'^\s*31\s+1\s+///\s+([01]{10})\s+/\s*$', l))
        rows.append((mn, (31 << 26) | (1 << 25) | (int(f.group(1), 2) << 1)))
    check_table(args, rec, rep, 'mpc5744p MPU 15.9', rows, cpu, '', {})

    # Table 34-1: the decorated loads and stores, with their cache-bypass
    # forms (primary opcode 31, rT/rS, rA, rB, extended opcode).
    i = next(k for k, l in enumerate(t) if k > 60000 and
             'Table 34-1. Power Architecture decorated load and store' in l)
    rows = []
    for l in t[i:i + 30]:
        m = re.match(r'^(l[bhw]d(?:cb)?x|st[bhw]d(?:cb)?x)\s+((?:[01]\s+){6})r[TS]\s+rA\s+rB'
                     r'\s+((?:[01]\s+){10})/\s*$', l)
        if m:
            po = int(''.join(m.group(2).split()), 2)
            xo = int(''.join(m.group(3).split()), 2)
            rows.append((m.group(1), (po << 26) | (xo << 1)))
    assert len(rows) == 12, rows
    check_table(args, rec, rep, 'mpc5744p Table 34-1', rows, cpu, '', {})

    # No SPE APU: of the SPE and EFPU2 opcode tables only the scalar
    # single-precision rows decode.
    z4 = text(args, 'Z4RM')
    k = z4.rfind('Table 6-15. Opcode Space Division')
    for name, rows in (('SPEPEM Table B-1', spepem_rows(args)),
                       ('e200z4 RM ch. 6 EFPU2', list(core_table_rows(
                           z4[k - 10:], 'Table 6-15. Opcode Space Division', 'Chapter 7')))):
        def one(r):
            mn, w = r[:2]
            if w is None:
                return (mn, False, 'table row not parsed')
            op, txt = decode(args, w, 4, cpu)
            if mn.startswith('efs') and mn != 'efscfd':
                return (mn, rec.get(op) == mn, '%08x decodes as %s (%s)' % (w, op, txt))
            return (mn, op is None, '%08x decodes as %s (%s), but the core has no %s' %
                    (w, op, txt, 'efd*' if mn.startswith('efd') else 'SPE APU'))
        rep.check('mpc5744p %s' % name, pmap(one, rows), KNOWN['spepem'])


CHECKS = {'booke': check_booke, 'vlepem': check_vlepem, 'spepem': check_spepem,
          'efpu-spe': check_efpu_spe, 'z3-full': check_z3_full, 'simplified': check_simplified,
          'mpc5744p': check_mpc5744p, 'gnu16': check_gnu16}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--ref', default=os.path.join(ROOT, 'reference'))
    ap.add_argument('--bin', default=os.path.join(ROOT, 'build-e200/bin'))
    ap.add_argument('--txt', default=os.path.join(tempfile.gettempdir(), 'e200_isa_audit_txt'))
    ap.add_argument('--gnu', help='NXP GNU bin directory, for the gnu16 differential')
    ap.add_argument('checks', nargs='*', choices=list(CHECKS) + [[]], default=[])
    args = ap.parse_args()
    rec = records(args)
    rep = Report()
    for c in args.checks or [c for c in CHECKS if c != 'gnu16' or args.gnu]:
        CHECKS[c](args, rec, rep)
    print('unexpected: %d' % rep.bad)
    return 1 if rep.bad else 0


if __name__ == '__main__':
    sys.exit(main())
