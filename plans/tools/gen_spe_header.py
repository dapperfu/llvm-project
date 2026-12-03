#!/usr/bin/env python3
r"""Generate the SPE2PIM operation intrinsics of clang/lib/Headers/spe.h.

Every intrinsic of SPE2PIM 3.7.1 (SPE2) and 3.7.2 (EFP2) whose instruction has
a __builtin_spe_* builtin becomes an inline function (or a macro, when it takes
a literal the builtin needs as a constant) over that builtin, preceded by a
comment that cites its SPE2PIM page. The aliases and compositions that
SPE2PIM 3.8 gives for intrinsics without a page follow. Intrinsics whose
instructions LLVM does not have (the SPE2 additions, see plans/spe2pim.md)
are left out.

Usage:
  python3 plans/tools/gen_spe_header.py plans/spe2pim-index.tsv \
      clang/include/clang/Basic/BuiltinsPPC.def clang/lib/Headers/spe.h
  clang-format -i clang/lib/Headers/spe.h

The section of spe.h between the "BEGIN SPE2PIM 3.7 intrinsics" and "END
SPE2PIM 3.7 intrinsics" lines is rewritten in place. The builtin conventions
are those of plans/tools/gen_spe_intrinsics.py.
"""
import re
import sys

BEGIN = '/* BEGIN SPE2PIM 3.7 intrinsics'
END = '/* END SPE2PIM 3.7 intrinsics */'

# The scale of the 5-bit literal of the D-form loads and stores: EA = base +
# EXTZ(literal * scale) in the RTL of each page (for example __ev_ldd[u],
# p. 3-417, UIMM*8; __ev_lwhe[u], b*4; __ev_lhhesplat[u], UIMM*2). The X forms
# take a byte offset (EA = base + b).
SCALE = {
    'evldd': 8, 'evldw': 8, 'evldh': 8,
    'evlhhesplat': 2, 'evlhhossplat': 2, 'evlhhousplat': 2,
    'evlwhe': 4, 'evlwhos': 4, 'evlwhou': 4, 'evlwhsplat': 4,
    'evlwwsplat': 4,
    'evstdd': 8, 'evstdw': 8, 'evstdh': 8,
    'evstwhe': 4, 'evstwho': 4, 'evstwwe': 4, 'evstwwo': 4,
}

# SPE2PIM 2.2.4.2: the predicate forms of a compare, in the order of the
# builtins' first argument.
KINDS = {'all': 0, 'any': 1, 'upper': 2, 'lower': 3}


def read_builtins(path):
    """__builtin_spe_<name> -> (type string, required features)"""
    out = {}
    for line in open(path):
        m = re.match(r'TARGET_BUILTIN\(__builtin_spe_(\w+),\s*"([^"]*)",\s*'
                     r'"[^"]*",\s*"([^"]*)"\)', line)
        if m:
            out[m.group(1)] = (m.group(2), m.group(3))
    return out


def parse_proto(proto):
    """'T f(T1 a, T2 b)' -> (T, [(T1, 'a'), (T2, 'b')])"""
    m = re.match(r'(.*?)\s*(__\w+)\((.*)\)$', proto)
    ret, args = m.group(1).strip(), m.group(3).strip()
    params = []
    for i, arg in enumerate(a.strip() for a in args.split(',') if a.strip()):
        name = 'abcdefgh'[i]
        if 'literal' in arg:
            params.append(('signed literal' if 'signed literal' in arg and
                           'unsigned' not in arg else 'literal', name))
            continue
        am = re.match(r'(.*?[\s*&])\s*(\w+)$', arg)
        typ = re.sub(r'\s+', ' ', am.group(1)).strip() if am else arg
        params.append((typ.replace(' *', '*').replace('* ', '*'), name))
    return ret, params


def ctype(t):
    """C spelling of a parameter or result type in the header."""
    return {'__ev64_opaque__': '__ev64_opaque__', '_Bool': '__SPE_BOOL',
            'uint32_t': 'uint32_t', 'int32_t': 'int32_t', 'void': 'void',
            'literal': 'uint32_t', 'signed literal': 'int32_t'}.get(t, t)


def vec(p):
    return '__spe_as_v2s32(__%s)' % p


class Gen:
    def __init__(self, builtins):
        self.builtins = builtins
        self.out = []
        self.defined = set()
        self.skipped = []

    def emit(self, name, page, mn, text, feats):
        cite = '/* SPE2PIM p. %s: %s */' % (page, mn) if page else mn
        attrs = '__SPE_ATTRS'
        if feats == 'efpu2':
            attrs = '__SPE_EFPU2_ATTRS'
        self.out.append(cite)
        self.out.append(text.replace('@ATTRS', attrs))
        self.out.append('')
        self.defined.add(name)

    def function(self, name, page, mn, ret, params, body, feats):
        sig = ', '.join('%s __%s' % (t, p) for t, p in params) or 'void'
        text = ('static __inline__ %s @ATTRS %s(%s) {\n  %s;\n}'
                % (ret, name, sig, body))
        self.emit(name, page, mn, text, feats)

    def macro(self, name, page, mn, params, body, feats):
        if feats:
            # A macro cannot carry a target attribute; the builtin's own
            # feature check diagnoses the use.
            pass
        text = '#define %s(%s) (%s)' % (
            name, ', '.join('__%s' % p for _, p in params), body)
        self.emit(name, page, mn, text, '')

    def row(self, name, sec, page, maps, proto):
        if maps == '-' or proto == '-':
            self.skipped.append(name)
            return
        ret, params = parse_proto(proto)
        insns = [i.strip() for i in maps.split(';')]
        first = insns[0]
        if first.startswith('d=a '):
            self.skipped.append(name)      # SPE2 three-operand accumulate
            return
        mn, _, ops = first.partition(' ')
        ops = ops.split(',')

        # Select: compare, then evsel (SPE2PIM 2.2.4.2).
        if len(insns) == 2 and insns[1].startswith('evsel '):
            key = re.sub(r'^ev(fs)?(cmp|tst)', lambda m: (m.group(1) or '') +
                         ('tst' if m.group(2) == 'tst' else ''), mn)
            b = 'evsel_' + key
            if b not in self.builtins:
                self.skipped.append(name)
                return
            body = 'return __spe_from_v2s32(__builtin_spe_%s(%s))' % (
                b, ', '.join(vec(p) for _, p in params))
            self.function(name, page, '%s, evsel' % mn, '__ev64_opaque__',
                          [('__ev64_opaque__', p) for _, p in params], body,
                          self.builtins[b][1])
            return

        # Predicates: the compare sets a CR field (operand x).
        if ops[0] == 'x':
            kind = re.match(r'__ev_(all|any|upper|lower)_', name)
            if not kind or mn not in self.builtins:
                self.skipped.append(name)
                return
            body = 'return __builtin_spe_%s(%d, %s)' % (
                mn, KINDS[kind.group(1)],
                ', '.join(vec(p) for _, p in params))
            self.function(name, page, mn, '__SPE_BOOL',
                          [('__ev64_opaque__', p) for _, p in params], body,
                          self.builtins[mn][1])
            return

        # Loads and stores take an effective address.
        dform = mn if mn in SCALE else (mn[:-1] if mn.endswith('x') and
                                        mn[:-1] in SCALE else None)
        if dform:
            if dform not in self.builtins:
                self.skipped.append(name)
                return
            xform = dform != mn
            store = dform.startswith('evst')
            if store:
                (vt, v), (pt, p), (_, o) = params
            else:
                (pt, p), (_, o) = params
            if '&' in pt:
                self.skipped.append(name)  # update and modify forms
                return
            off = '__%s' % o if xform else '__%s * %d' % (o, SCALE[dform])
            ptr = pt if store else 'const ' + pt
            cptr = '(char *)' if store else '(const char *)'
            sig = [(ptr, p), ('int32_t' if xform else 'uint32_t', o)]
            if store:
                body = '__builtin_spe_%s(%s, %s__%s + %s)' % (
                    dform, vec(v), cptr, p, off)
                sig = [('__ev64_opaque__', v)] + sig
                self.function(name, page, mn, 'void', sig, body,
                              self.builtins[dform][1])
            else:
                body = 'return __spe_from_v2s32(__builtin_spe_%s(%s__%s + %s))' \
                    % (dform, cptr, p, off)
                self.function(name, page, mn, '__ev64_opaque__', sig, body,
                              self.builtins[dform][1])
            return

        if mn not in self.builtins:
            self.skipped.append(name)
            return
        sig, feats = self.builtins[mn]
        if sig == 'UiUiUi':
            self.function(name, page, mn, 'uint32_t',
                          [('uint32_t', p) for _, p in params],
                          'return __builtin_spe_%s(__a, __b)' % mn, feats)
            return
        lits = [p for t, p in params if 'literal' in t]
        vecs = [p for t, p in params if 'literal' not in t]
        assert all(t == '__ev64_opaque__' for t, p in params
                   if 'literal' not in t), (name, params)
        if sig == 'V2iV2iIUi':
            # GCC order: the vector, then the literal; for __ev_subifw the
            # literal is the first intrinsic argument.
            args = '%s, (__%s)' % (vec(vecs[0]), lits[0])
            self.macro(name, page, mn, params,
                       '__spe_from_v2s32(__builtin_spe_%s(%s))' % (mn, args),
                       feats)
            return
        if sig == 'V2iIi':
            self.macro(name, page, mn, params,
                       '__spe_from_v2s32(__builtin_spe_%s((__%s)))'
                       % (mn, lits[0]), feats)
            return
        nvec = {'V2iV2i': 1, 'V2iV2iV2i': 2}[sig]
        assert ops[1:] == ['a', 'b'][:nvec] and len(vecs) == nvec, \
            (name, ops, params)
        body = 'return __spe_from_v2s32(__builtin_spe_%s(%s))' % (
            mn, ', '.join(vec(p) for p in vecs))
        self.function(name, page, mn, '__ev64_opaque__',
                      [('__ev64_opaque__', p) for p in vecs], body, feats)

    def from_38(self, name, page, proto, note):
        """The SPE2PIM 3.8 aliases and compositions of intrinsics."""
        m = re.match(r'3\.8: maps to (__ev_\w+)$', note)
        if m:
            if m.group(1) in self.defined:
                self.out.append('/* SPE2PIM p. %s (3.8): maps to %s */'
                                % (page, m.group(1)))
                self.out.append('#define %s %s' % (name, m.group(1)))
                self.out.append('')
                self.defined.add(name)
            else:
                self.skipped.append(name)
            return
        # "{ __ev64_opaque__ temp = F(a,b); G(temp[, (__ev64_u32__){1, 1}]); }"
        # 3.8 leaves out the return of G's result.
        m = re.search(r'temp = (__ev_\w+)\(a, ?b\);.*\b(__ev_\w+)\(temp'
                      r'(, \(__ev64_u32__\)\{1, 1\})?\);', note)
        if not m or not {m.group(1), m.group(2)} <= self.defined:
            self.skipped.append(name)
            return
        extra = ', __ev_create_u32(1, 1)' if m.group(3) else ''
        body = 'return %s(%s(__a, __b)%s)' % (m.group(2), m.group(1), extra)
        self.out.append('/* SPE2PIM p. %s (3.8): %s, then %s */'
                        % (page, m.group(1), m.group(2)))
        self.out.append(
            'static __inline__ __ev64_opaque__ __SPE_ATTRS %s(__ev64_opaque__ '
            '__a, __ev64_opaque__ __b) {\n  %s;\n}' % (name, body))
        self.out.append('')
        self.defined.add(name)


def main(index, builtins_def, header):
    builtins = read_builtins(builtins_def)
    gen = Gen(builtins)
    rows = [l.rstrip('\n').split('\t') for l in open(index)
            if l.startswith('__')]
    for name, sec, page, maps, proto, note in rows:
        if sec != '3.8':
            gen.row(name, sec, page, maps, proto)
    # Compositions first: some 3.8 aliases name a composed intrinsic.
    for aliases in (False, True):
        for name, sec, page, maps, proto, note in rows:
            if sec == '3.8' and note.startswith('3.8: maps to') == aliases:
                gen.from_38(name, page, proto, note)

    text = open(header).read()
    start = text.index(BEGIN)
    start = text.index('\n', start) + 1
    end = text.index(END)
    body = '\n'.join(gen.out)
    open(header, 'w').write(text[:start] + '\n' + body + text[end:])
    print('%d intrinsics defined, %d left out' % (len(gen.defined),
                                                  len(gen.skipped)),
          file=sys.stderr)


if __name__ == '__main__':
    main(*sys.argv[1:4])
