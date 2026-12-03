#!/usr/bin/env python3
r"""Check LLVM's SPE assembler syntax against the SPE2PIM "Maps to" tables.

Usage:
  python3 plans/tools/check_spe2pim_syntax.py plans/spe2pim-index.tsv \
      llvm/lib/Target/PowerPC/PPCInstrSPE.td

plans/spe2pim-index.tsv comes from gen_spe2pim_index.py. For every mnemonic
that both have, the check compares the operand kinds in assembler order:
"r" for a register, "i" for an immediate, "c" for a CR field and "m" for a
displacement(base) operand. SPE2PIM gives the kinds through the C prototype
(SPE2PIM 3.8): a parameter declared as an "n-bit ... literal" is an
immediate, "x" is the CR field of a compare (SPE2PIM 2.2.4.2), and "b(a)" is
the base + scaled immediate form (SPE2PIM 3.2.1.1).

It prints the mnemonics that differ, those only LLVM has, and a summary of
those only SPE2PIM has.
"""
import re
import sys


def pim_forms(path):
    """mnemonic -> (operand kinds, intrinsic, page)"""
    forms = {}
    for line in open(path):
        if not line.startswith('__'):
            continue
        name, sec, page, maps, proto, note = line.rstrip('\n').split('\t')
        if maps == '-':
            continue
        params = {}
        m = re.match(r'.*?\((.*)\)$', proto)
        if m:
            for i, arg in enumerate(a.strip() for a in m.group(1).split(',')):
                letter = 'abcdefgh'[i]
                params[letter] = 'i' if 'literal' in arg else 'r'
        for insn in maps.split('; '):
            insn = insn.replace('d=a ', '')
            mnem, _, ops = insn.partition(' ')
            kinds = []
            for op in ops.split(','):
                if '(' in op:
                    kinds.append('m')
                elif op == 'x':
                    kinds.append('c')
                else:
                    kinds.append(params.get(op, 'r') if op != 'd' or
                                 'd' in params else 'r')
            forms.setdefault(mnem, (''.join(kinds), name, page))
    return forms


def balanced(s, i):
    """Index just past the parenthesised group that starts at s[i]."""
    depth = 0
    for j in range(i, len(s)):
        depth += {'(': 1, ')': -1}.get(s[j], 0)
        if depth == 0:
            return j + 1
    return len(s)


def llvm_forms(path):
    """mnemonic -> (operand kinds, record name)"""
    text = open(path).read()
    forms = {}
    for m in re.finditer(r'\bdef\s+(\w+)\s*:\s*\w+\s*<', text):
        body = text[m.end():m.end() + 600]
        operands = {}
        for dag in ('outs', 'ins'):
            k = body.find('(' + dag)
            if k < 0:
                continue
            inner = body[k + len(dag) + 1:balanced(body, k) - 1]
            for sub in re.finditer(r'\((memr[ir]x?|spe\d+dis)\s+([^)]*)\)\s*:\s*\$(\w+)',
                                   inner):
                operands[sub.group(3)] = 'm' if sub.group(1) != 'memrr' else 'rr'
            inner = re.sub(r'\([^)]*\)\s*:\s*\$\w+', '', inner)
            for cls, name in re.findall(r'(\w+)\s*:\s*\$(\w+)', inner):
                operands[name] = ('c' if cls.startswith('crrc') else
                                  'i' if 'imm' in cls else 'r')
        a = re.search(r'"([a-z][a-z0-9.]*)\s*([^"]*)"', body)
        if not a:
            continue
        kinds = ''
        for op in re.findall(r'\$(\w+)', a.group(2)):
            kinds += operands.get(op, '?')
        forms.setdefault(a.group(1), (kinds, m.group(1)))
    return forms


def main(index, td):
    pim, llvm = pim_forms(index), llvm_forms(td)
    common = sorted(set(pim) & set(llvm))
    bad = [(n, llvm[n], pim[n]) for n in common if llvm[n][0] != pim[n][0]]
    print('%d mnemonics in SPE2PIM, %d in %s, %d in both'
          % (len(pim), len(llvm), td.split('/')[-1], len(common)))
    print('\nOperand kinds that differ (LLVM record, LLVM kinds, SPE2PIM '
          'kinds, intrinsic, page):')
    for n, (lk, rec), (pk, intr, page) in bad:
        print('  %-14s %-14s %-5s %-5s %s p. %s' % (n, rec, lk, pk, intr, page))
    print('\nIn LLVM, not in SPE2PIM:')
    print('  ' + ' '.join(sorted(set(llvm) - set(pim))))
    only = sorted(set(pim) - set(llvm))
    print('\nIn SPE2PIM, not in LLVM: %d mnemonics' % len(only))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
