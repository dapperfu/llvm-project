#!/usr/bin/env python3
r"""Index the intrinsics of SPE2PIM and the instructions they map to.

SPE2PIM is "Enhanced Signal Processing Extension and Embedded Floating-Point
Version 2 Auxiliary Processing Units Programming Interface Manual", Rev. 1.0-2,
08/2013 (reference/228988733-Freescale-Signal-Processing-Extension-2-ISA-
Reference-Manual.pdf). It defines the C interface to SPE2 and EFP2. Every
intrinsic page in 3.7.1 (SPE2) and 3.7.2 (EFP2) ends with a "Maps to" table
that gives the instruction and its assembler operands; 3.8 lists the C
prototypes. The manual has no instruction encodings.

Usage:
  pdftotext -layout reference/228988733-*.pdf spe2pim.txt
  python3 plans/tools/gen_spe2pim_index.py spe2pim.txt > plans/spe2pim-index.tsv

Output columns (tab separated, one row per intrinsic):
  intrinsic   the C name, e.g. __ev_lddmx
  section     3.7.1 (SPE2), 3.7.2 (EFP2), or 3.8 for a prototype whose
              intrinsic has no page in 3.7
  page        printed page of the intrinsic's "Maps to" table, e.g. 3-418,
              or of its 3.8 prototype
  maps_to     the instruction(s), "; "-separated, operands as printed
              ("evlddmx d,a,b"); "d=a " in front means the table reads
              "d <- a" (the instruction accumulates into its first operand);
              "-" when the manual gives no mapping
  prototype   the C prototype from 3.8, or "-" where 3.8 has none
  note        corrections and gaps in the manual's text, or "-"
"""
import re
import sys

TYPES = r'(?:void|_Bool|float|u?int\d+_t|__ev64_opaque__)'
# The page header repeats the intrinsic name, left and right.
HEADER = re.compile(r'^\s*(_+[A-Za-z0-9_\[\]]+)\s+(_+[A-Za-z0-9_\[\]]+)\s*$')
# "d = __ev_ldd (a,b)   (U = 0)" or, for stores, "__ev_stdb (a,b,c)  (U = 0)".
SYNTAX = re.compile(r'^\s*(?:[a-z]\s*=\s*)?(_+[a-z0-9_]+)\s*\([^)]*\)'
                    r'\s*(?:\(\s*([A-Z][a-z]?)\s*=\s*(\d)\s*\))?\s*$')
COND = re.compile(r'^\s*([A-Z][a-z]?)\s*=\s*(\d)\b')
# The last column of a "Maps to" row: "evldd d,b(a)", "evsel e,c,d,x".
ASM = re.compile(r'(?:^|\s{2,})(__ev_[a-z0-9]+|[a-z][a-z0-9]*\.?)'
                 r'\s+([a-zA-Z][a-zA-Z0-9()]*(?:\s*,\s*[a-zA-Z0-9()]+)*)\s*$')
# The parameter-type columns that start a row of a "Maps to" table.
ROW = re.compile(r'__ev64_opaque|_Bool|\bu?int\d+_t\b|\bfloat\b|literal')
TIED = re.compile(r'\bd\s*←\s*a\s*$')
PROTO = re.compile(r'^\s*(' + TYPES + r'\s*\*?)\s*(_+[a-z0-9_]+)\s*\((.*)\)\s*$')
PAGE = re.compile(r'(?:^|\s)(\d-\d{1,4})(?:\s|$)')
# "Maps to" entries that name no instruction, corrected from the page itself
# and from SPEPEM: intrinsic -> (as printed, corrected, reason).
ERRATA = {
    '__ev_rndw': ('evrnd', 'evrndw', 'SPEPEM evrndw; the page says __ev_rndw '
                  'and __ev_rndwh are the same instruction'),
    '__ev_mwlsmianw': ('evmwlsmfanw', 'evmwlsmianw', 'the page title says '
                       'Integer; SPEPEM evmwlsmianw'),
}
END = ('Architecture Note', 'Programming Interface Manual', 'NOTE', 'Figure ')
RUNNING_HEADS = ('SPE2 Operations', 'Basic Instruction Mapping')


def page_number(lines):
    for line in reversed(lines[-6:]):
        m = PAGE.search(line)
        if m:
            return m.group(1)
    return '?'


def expand(header, cond):
    """__ev_ldd[m]x with M=1 is __ev_lddmx; with M=0 it is __ev_lddx."""
    on = cond is not None and cond[1] == '1'
    return re.sub(r'\[([a-z0-9_]+)\]', lambda m: m.group(1) if on else '',
                  header)


class Table:
    """One "Maps to" table and the intrinsic page it belongs to."""

    def __init__(self, header, syntax, section, page):
        self.header, self.syntax = header, syntax
        self.section, self.page = section, page
        self.rows = []      # [cond, tied, [asm]]
        self.notes = []


def parse(pages):
    tables, proto_lines = [], []
    section, header, syntax, table = None, None, [], None
    in_protos = False
    for text in pages:
        lines = text.split('\n')
        pn = page_number(lines)
        for line in lines:
            if '....' not in line:
                if re.match(r'^3\.7\.1\s+SPE2 Intrinsic Definitions', line):
                    section = '3.7.1'
                elif re.match(r'^3\.7\.2\s+EFP2 Intrinsic Definitions', line):
                    section = '3.7.2'
                elif re.match(r'^3\.8\s+Basic Instruction Mapping', line):
                    section, in_protos, table = None, True, None
                elif re.match(r'^Chapter 4\b', line):
                    in_protos = False
            if in_protos:
                proto_lines.append((pn, line))
                continue
            if section is None:
                continue
            m = HEADER.match(line)
            if m and m.group(1).lstrip('_') == m.group(2).lstrip('_'):
                header, syntax, table = m.group(1), [], None
                if m.group(1) != m.group(2):
                    header += ' ' + m.group(2)
                continue
            if table is None:
                m = SYNTAX.match(line)
                if m and header:
                    cond = (m.group(2), m.group(3)) if m.group(2) else None
                    syntax.append((m.group(1), cond))
                    continue
            if 'Maps to' in line and header:
                # A remark such as "Maps to evotphssmi[a] since no overflow
                # can occur" comes before the table header on the same page.
                if table is None or table.rows:
                    table = Table(header, list(syntax), section, pn)
                    tables.append(table)
                remark = line.split('Maps to', 1)[1].strip()
                if remark:
                    table.notes.append('page says "Maps to %s"' % remark)
                continue
            if table is None:
                continue
            if line.lstrip().startswith(END) or any(e in line for e in END[:2]):
                # A table can start at the bottom of one page and have its
                # rows on the next.
                if table.rows:
                    table = None
                continue
            c = COND.match(line)
            m = ASM.search(line)
            # A row starts at its condition label or its type columns; an
            # instruction line without either continues the row above.
            if c or ROW.search(line[:m.start()] if m else line):
                table.rows.append([(c.group(1), c.group(2)) if c else None,
                                   bool(TIED.search(line)), []])
                if not table.rows[0][2]:
                    table.page = pn
            if m and table.rows:
                mnem, ops = m.group(1), re.sub(r'\s+', '', m.group(2))
                if mnem.startswith('__ev_'):
                    fixed = 'ev' + mnem[len('__ev_'):]
                    table.notes.append('Maps to reads %s for %s'
                                       % (mnem, fixed))
                    mnem = fixed
                row = table.rows[-1]
                row[2].append(('d=a ' if row[1] and not row[2] else '')
                              + mnem + ' ' + ops)
    return tables, proto_lines


def prototypes(proto_lines):
    """C prototypes of 3.8: name -> (prototype, page, how 3.8 defines it).

    3.8 wraps long prototypes over two lines, puts "// maps to __ev_x" before
    an alias, and gives some intrinsics an inline body built from others.
    """
    protos, stmt, first, alias, body = {}, '', None, None, None

    def add(text, how):
        m = PROTO.match(text)
        if m:
            args = re.sub(r'\s+', ' ', m.group(3)).strip()
            protos.setdefault(m.group(2), ('%s %s(%s)' % (
                m.group(1).strip(), m.group(2), args), first, how))

    for pn, line in proto_lines:
        s = line.strip()
        if not s or s.startswith('#') or 'Freescale' in s or \
                'Programming Interface Manual' in s or s in RUNNING_HEADS:
            continue
        if body is not None:
            if s.startswith('}'):
                add(body[0], '3.8 defines it as { %s }' % ' '.join(body[1:]))
                body = None
            else:
                body.append(s)
            continue
        if s.startswith('//'):
            m = re.match(r'//\s*(maps to|equivalent to)\s*(\S+)', s)
            alias = '3.8: %s %s' % (m.group(1), m.group(2)) if m else None
            continue
        # 3.8 leaves out the ';' after __ev_fsnabs, so a complete prototype
        # can run into the next one.
        if stmt.endswith(')') and re.match(TYPES + r'\b', s) and \
                PROTO.match(stmt):
            add(stmt, '3.8 has no semicolon after this prototype')
            stmt, alias = '', None
        if not stmt:
            if not re.match(TYPES + r'\b', s):
                continue
            first = pn
        stmt = (stmt + ' ' + s) if stmt else s
        if stmt.endswith('{'):
            body, stmt = [stmt[:-1].strip()], ''
        elif stmt.endswith(';'):
            add(stmt[:-1], alias)
            stmt, alias = '', None
    return protos


def main(path):
    pages = open(path, encoding='utf-8', errors='replace').read().split('\f')
    tables, proto_lines = parse(pages)
    protos = prototypes(proto_lines)
    # 3.8 spells two names with three leading underscores, as their pages do.
    for typo in [n for n in protos if n.startswith('___')]:
        name = '__' + typo.lstrip('_')
        if name not in protos:
            proto, pn, how = protos.pop(typo)
            protos[name] = (proto.replace(typo, name), pn, how)

    out, seen = [], set()
    for t in tables:
        table_notes = list(t.notes)
        if not re.fullmatch(r'__[a-z0-9_\[\]]+', t.header):
            table_notes.append('page header reads %s' % t.header)
            t.header = t.header.split()[0]
        rows = [r for r in t.rows if r[2]]
        for i, (cond, tied, asm) in enumerate(rows):
            notes = list(table_notes)
            if cond:
                names = [n for n, c in t.syntax if c == cond]
            elif len(rows) == len(t.syntax):
                names = [t.syntax[i][0]]       # rows in the order of syntax
            elif len(rows) == 1:
                names = [n for n, c in t.syntax]
            else:
                names = []
            name = names[0] if len(names) == 1 else expand(t.header.lower(),
                                                            cond)
            if not name.startswith('__') or name.startswith('___'):
                notes.append('page reads %s' % name)
                name = '__' + name.lstrip('_')
            if name in seen:
                continue
            seen.add(name)
            if name in ERRATA:
                bad, good, why = ERRATA[name]
                asm = [re.sub(r'\b%s\b' % bad, good, a) for a in asm]
                notes.append('Maps to reads %s for %s (%s)' % (bad, good, why))
            proto, _, how = protos.get(name, ('-', None, None))
            if proto == '-':
                notes.append('no prototype in 3.8')
            if how:
                notes.append(how)
            out.append((name, t.section, t.page, '; '.join(asm), proto,
                        '; '.join(notes) or '-'))
    for name, (proto, pn, how) in sorted(protos.items()):
        if name not in seen:
            out.append((name, '3.8', pn, '-', proto,
                        how or 'prototype only; no intrinsic page in 3.7'))

    print('# Generated by plans/tools/gen_spe2pim_index.py from SPE2PIM '
          'Rev. 1.0-2 (08/2013).')
    print('intrinsic\tsection\tpage\tmaps_to\tprototype\tnote')
    for r in out:
        print('\t'.join(r))
    print('%d intrinsic pages; %d prototypes in 3.8 without a page'
          % (len(seen), len(out) - len(seen)), file=sys.stderr)


if __name__ == '__main__':
    main(sys.argv[1])
