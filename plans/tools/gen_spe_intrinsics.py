#!/usr/bin/env python3
r"""Generate the SPE intrinsics, their patterns and the clang builtins.

The SPE2PIM operation intrinsics (3.7.1 SPE2, 3.7.2 EFP2) that map to an
instruction LLVM implements become:

  llvm/include/llvm/IR/IntrinsicsPowerPC.td  int_ppc_spe_* intrinsics
  llvm/lib/Target/PowerPC/PPCInstrSPE.td     selection patterns
  clang/include/clang/Basic/BuiltinsPPC.def  __builtin_spe_* builtins

Each file has a section between "BEGIN SPE intrinsics" and "END SPE
intrinsics" marker lines, which this script rewrites in place.

Usage:
  llvm-tblgen --dump-json -I llvm/include -I llvm/lib/Target/PowerPC \
      llvm/lib/Target/PowerPC/PPC.td -o ppc.json
  python3 plans/tools/gen_spe_intrinsics.py plans/spe2pim-index.tsv ppc.json

Builtin shapes (the __ev_* macros of <spe.h> map onto them):
  operations      __builtin_spe_<mn>(a[, b])            -> __ev64_opaque__
  immediates      __builtin_spe_<mn>(a, imm)            evaddiw, evslwi, ...
                  __builtin_spe_evsubifw(b, imm)        GCC argument order
                  __builtin_spe_evsplati(imm)           evsplati, evsplatfi
  loads           __builtin_spe_<mn>(const void *ea)    D-form mnemonic
  stores          __builtin_spe_<mn>(v, void *ea)       D-form mnemonic
  predicates      __builtin_spe_<cmp>(kind, a, b)       kind: 0 all, 1 any,
                                                        2 upper, 3 lower
  select          __builtin_spe_evsel_<cmp>(a, b, c, d) evsel c, d on <cmp> a, b
  bit reverse     __builtin_spe_brinc(a, b)
The load and store builtins take the effective address: SPE2PIM scales the
5-bit literal of a D-form intrinsic by the access size (8, 4 or 2) and the
X-form intrinsics take a byte offset.
"""
import json
import re
import sys

BEGIN = 'BEGIN SPE intrinsics'
END = 'END SPE intrinsics'

# SPEPEM Table 3-1: the accumulator options of the multiply instructions.
MULT_RE = re.compile(r'^evm(heg|hog|he|ho|wh|wl|w)(smf|smi|ssf|ssi|umi|usi)'
                     r'(a|aa|aaw|an|anw)?$')
# SPEPEM: evadd*iaaw and evsubf*iaaw add a register to the accumulator words.
ACCW_RE = re.compile(r'^ev(add|subf)(sm|ss|um|us)iaaw$')

# Predicate kinds (GCC order) and the CR field bit each one reads: evcmp*
# sets crD to ch || cl || (ch | cl) || (ch & cl) (SPEPEM, evcmpgts).
PRED_KINDS = [('all', 'sub_un'), ('any', 'sub_eq'), ('upper', 'sub_lt'),
              ('lower', 'sub_gt')]


def acc_use(mn):
    """Return '', 'def' or 'use' for how mn treats the accumulator."""
    if mn == 'evmra':
        return 'def'
    m = MULT_RE.match(mn)
    if m and m.group(3):
        return 'def' if m.group(3) == 'a' else 'use'
    if ACCW_RE.match(mn):
        return 'use'
    return ''


def load_instrs(path):
    d = json.load(open(path))
    out = {}
    for name in d['!instanceof']['Instruction']:
        r = d[name]
        if r.get('DecoderNamespace') != 'SPE' or r.get('isCodeGenOnly'):
            continue
        asm = r['AsmString'].split()[0] if r['AsmString'] else ''
        cls = lambda a: (a[0]['def'] if 'def' in a[0]
                         else a[0]['operator']['def'])
        ins = [cls(a) for a in r['InOperandList']['args']]
        outs = [cls(a) for a in r['OutOperandList']['args']]
        preds = [p['def'] for p in r.get('Predicates', [])]
        out[asm] = dict(name=name, ins=ins, outs=outs, preds=preds)
    return out


def feature(instr):
    if 'HasEFPU2' in instr['preds']:
        return 'efpu2', 'HasEFPU2'
    if 'HasEFPMulAdd' in instr['preds']:
        return 'efp-madd', 'HasEFPMulAdd'
    return 'spe', None


def operand(cls, val):
    """Pattern operand for an instruction input of register class cls."""
    if cls == 'sperc':
        return val
    if cls in ('gprc', 'spe4rc'):
        return f'(i32 (EXTRACT_SUBREG {val}, sub_32))'
    raise ValueError(cls)


SCALE = {'SPEAddr2': 2, 'SPEAddr4': 4, 'SPEAddr8': 8}


def spe_addr(ins):
    """The address pattern of a D-form load or store: SPEAddr2/4/8."""
    dis = [c for c in ins['ins'] if c.startswith('spe') and c.endswith('dis')]
    return {'spe2dis': 'SPEAddr2', 'spe4dis': 'SPEAddr4',
            'spe8dis': 'SPEAddr8'}[dis[0]]


def classify(rows, instrs):
    ops = {}
    for r in rows:
        mn = r['maps_to'].split()[0] if r['maps_to'] else ''
        if mn not in instrs or r['section'] not in ('3.7.1', '3.7.2'):
            continue
        # A few index rows hold two prototypes; the first is this one.
        proto = r['prototype'].split(')')[0] + ')'
        if r['prototype'] in ('', '-'):
            # No prototype in the index: rebuild a vector one from the
            # "Maps to" operands (d,a or d,a,b).
            n = len(r['maps_to'].split()[1].split(',')) - 1
            proto = ('__ev64_opaque__ x(' +
                     ', '.join(f'__ev64_opaque__ {c}' for c in 'ab'[:n]) + ')')
        ret = proto.split(' __')[0].strip()
        args = [re.sub(r'\s+\w+$', '', a.strip())
                for a in re.sub(r'^.*?\((.*)\)\s*$', r'\1', proto).split(',')]
        if ret == '_Bool':
            kind = 'pred'
        elif len(args) == 4:
            kind = 'select'
        elif ret == 'void':
            if args[2].startswith('int32'):
                continue  # The X form uses the D-form builtin.
            kind = 'store'
        elif args[0].endswith('*'):
            if args[1].startswith('int32'):
                continue
            kind = 'load'
        elif ret.startswith('uint32'):
            kind = 'brinc'
        elif args == ['5-bit signed']:
            kind = 'splat'
        elif args == ['__ev64_opaque__', '5-bit unsigned']:
            kind = 'imm'
        elif args == ['5-bit unsigned', '__ev64_opaque__']:
            kind = 'immfirst'
        elif args == ['__ev64_opaque__', '__ev64_opaque__']:
            kind = 'bin'
        elif args == ['__ev64_opaque__']:
            kind = 'un'
        else:
            raise ValueError(f'unhandled prototype: {proto}')
        if kind == 'select':
            key = 'evsel_' + re.sub(r'^ev(fs)?(cmp)?', lambda m: m.group(1) or '', mn)
        else:
            key = mn
        ops.setdefault(key, dict(kind=kind, mn=mn))
    return ops


def gen(ops, instrs):
    intr, pats, blts = [], [], []
    pats.append('def SPEu5timm : TImmLeaf<i32, [{ return isUInt<5>(Imm); }]>;')
    pats.append('def SPEs5timm : TImmLeaf<i32, [{ return isInt<5>(Imm); }]>;')
    for i, (kind, _) in enumerate(PRED_KINDS):
        pats.append(f'def SPEpred_{kind} : TImmLeaf<i32, [{{ return Imm == {i}; }}]>;')
    pats.append('')
    for key in sorted(ops):
        op = ops[key]
        mn, kind = op['mn'], op['kind']
        ins = instrs[mn]
        feat, pred = feature(ins)
        preds = '[HasSPE' + (f', {pred}' if pred else '') + ']'
        acc = acc_use(mn)
        iname = f'int_ppc_spe_{key}'
        bname = f'__builtin_spe_{key}'
        v = 'llvm_v2i32_ty'
        mem = '[IntrInaccessibleMemOnly]' if acc else '[IntrNoMem]'
        attrs = 'n' if acc else 'nc'
        I = ins['name']
        if kind in ('bin', 'un'):
            n = 2 if kind == 'bin' else 1
            sig = f'[{v}], [{", ".join([v] * n)}], {mem}'
            names = ['$a', '$b'][:n]
            src = ', '.join(f'v2i32:{x}' for x in names)
            dst = ', '.join(operand(c, x) for c, x in zip(ins['ins'], names))
            pats.append(f'def : Pat<(v2i32 ({iname} {src})), ({I} {dst})>;'
                        if ins['outs'] == ['sperc'] else None)
            btype = 'V2i' * (n + 1)
        elif kind in ('imm', 'immfirst', 'splat'):
            leaf = 'SPEs5timm' if kind == 'splat' else 'SPEu5timm'
            if kind == 'splat':
                sig = f'[{v}], [llvm_i32_ty], [IntrNoMem, ImmArg<ArgIndex<0>>]'
                src = f'{leaf}:$imm'
                btype = 'V2iIi'
            else:
                sig = f'[{v}], [{v}, llvm_i32_ty], [IntrNoMem, ImmArg<ArgIndex<1>>]'
                src = f'v2i32:$a, {leaf}:$imm'
                btype = 'V2iV2iIUi'
            dst = ', '.join('$a' if c == 'sperc' else f'{leaf}:$imm'
                            for c in ins['ins'])
            pats.append(f'def : Pat<(v2i32 ({iname} {src})), ({I} {dst})>;')
        elif kind == 'load':
            X = instrs[mn + 'x']['name']
            A = spe_addr(ins)
            sig = f'[{v}], [llvm_ptr_ty], [IntrReadMem, IntrArgMemOnly]'
            pats.append(f'let AddedComplexity = 10 in\n'
                        f'def : Pat<(v2i32 ({iname} {A}:$src)), ({I} {A}:$src)>;\n'
                        f'def : Pat<(v2i32 ({iname} ForceXForm:$src)), '
                        f'({X} ForceXForm:$src)>;')
            btype = 'V2ivC*'
            attrs = 'n'
        elif kind == 'store':
            X = instrs[mn + 'x']['name']
            A = spe_addr(ins)
            sig = f'[], [{v}, llvm_ptr_ty], [IntrWriteMem, IntrArgMemOnly]'
            pats.append(f'let AddedComplexity = 10 in\n'
                        f'def : Pat<({iname} v2i32:$v, {A}:$dst), '
                        f'({I} $v, {A}:$dst)>;\n'
                        f'def : Pat<({iname} v2i32:$v, ForceXForm:$dst), '
                        f'({X} $v, ForceXForm:$dst)>;')
            btype = 'vV2iv*'
            attrs = 'n'
        elif kind == 'pred':
            sig = (f'[llvm_i32_ty], [llvm_i32_ty, {v}, {v}], '
                   '[IntrNoMem, ImmArg<ArgIndex<0>>]')
            for k, sub in PRED_KINDS:
                pats.append(f'def : Pat<(i32 ({iname} SPEpred_{k}, v2i32:$a, '
                            f'v2i32:$b)),\n          (ISEL (LI 1), (LI 0), '
                            f'(EXTRACT_SUBREG ({I} $a, $b), {sub}))>;')
            btype = 'iIiV2iV2i'
        elif kind == 'select':
            sig = f'[{v}], [{v}, {v}, {v}, {v}], [IntrNoMem]'
            pats.append(f'def : Pat<(v2i32 ({iname} v2i32:$a, v2i32:$b, '
                        f'v2i32:$c, v2i32:$d)),\n          '
                        f'(EVSEL $c, $d, ({I} $a, $b))>;')
            btype = 'V2iV2iV2iV2iV2i'
        elif kind == 'brinc':
            sig = '[llvm_i32_ty], [llvm_i32_ty, llvm_i32_ty], [IntrNoMem]'
            pats.append(f'def : Pat<(i32 ({iname} i32:$a, i32:$b)), '
                        f'({I} $a, $b)>;')
            btype = 'UiUiUi'
        if pats[-1] is None:
            raise ValueError(f'{mn}: unexpected outputs {ins["outs"]}')
        intr.append(f'def {iname} : ClangBuiltin<"{bname}">,\n'
                    f'    DefaultAttrsIntrinsic<{sig}>;')
        blts.append(f'TARGET_BUILTIN({bname}, "{btype}", "{attrs}", "{feat}")')
        if pred:
            # Group the patterns of instructions with an extra predicate.
            last = pats.pop()
            n = 4 if kind == 'pred' else 1
            group = [last] + [pats.pop() for _ in range(n - 1)]
            pats.extend(f'let Predicates = {preds} in {p}'
                        for p in reversed(group))
    return intr, pats, blts


def gen_test(ops, instrs):
    """One function per intrinsic, checking the instruction it selects."""
    v = '<2 x i32>'
    out = ['; Generated by plans/tools/gen_spe_intrinsics.py; do not edit.',
           '; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 '
           '-verify-machineinstrs < %s | FileCheck %s',
           '; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -mattr=+vle '
           '-verify-machineinstrs < %s | FileCheck %s',
           '',
           '; Each SPE intrinsic (SPE2PIM 3.7.1, 3.7.2) selects its instruction.'
           ' Loads and',
           '; stores use the indexed form; predicates read a bit of the CR field'
           ' with isel.', '']
    for key in sorted(ops):
        mn, kind = ops[key]['mn'], ops[key]['kind']
        f = f'@llvm.ppc.spe.{key.replace("_", ".")}'
        if kind in ('bin', 'un'):
            args = [f'{v} %a', f'{v} %b'][:2 if kind == 'bin' else 1]
            decl, call, want = v, ', '.join(args), [mn]
            params = ', '.join(args)
        elif kind in ('imm', 'immfirst'):
            params, call, decl, want = f'{v} %a', f'{v} %a, i32 7', v, [mn]
        elif kind == 'splat':
            params, call, decl, want = '', 'i32 -5', v, [mn]
        elif kind == 'load':
            params, call, decl, want = 'ptr %p', 'ptr %q', v, \
                [f'{mn} 3, {SCALE[spe_addr(instrs[mn])] * 3}(3)']
        elif kind == 'store':
            params, call, decl, want = f'{v} %v, ptr %p', f'{v} %v, ptr %q', \
                'void', [f'{mn} 3, {SCALE[spe_addr(instrs[mn])] * 3}(4)']
        elif kind == 'pred':
            params = f'{v} %a, {v} %b'
            call, decl, want = f'i32 1, {v} %a, {v} %b', 'i32', [mn, 'isel']
        elif kind == 'select':
            params = ', '.join(f'{v} %{c}' for c in 'abcd')
            call, decl, want = params, v, [mn, 'evsel']
        elif kind == 'brinc':
            params, call, decl, want = 'i32 %a, i32 %b', 'i32 %a, i32 %b', \
                'i32', [mn]
        name = key
        out.append(f'define {decl} @{name}({params}) {{')
        out.append(f'; CHECK-LABEL: {name}:')
        out += [f'; CHECK: {w}' for w in want]
        if kind in ('load', 'store'):
            # A displacement of three units fits the D form.
            off = SCALE[spe_addr(instrs[mn])] * 3
            out.append(f'  %q = getelementptr i8, ptr %p, i32 {off}')
        if decl == 'void':
            out.append(f'  call void {f}({call})')
            out.append('  ret void')
        else:
            out.append(f'  %r = call {decl} {f}({call})')
            out.append(f'  ret {decl} %r')
        out.append('}')
        out.append('')
    open('llvm/test/CodeGen/PowerPC/spe-intrinsics.ll', 'w').write(
        '\n'.join(out))


def splice(path, lines, comment):
    s = open(path).read()
    b = s.index(BEGIN)
    b = s.index('\n', b) + 1
    e = s.index(END)
    e = s.rindex('\n', 0, e) + 1
    s = s[:b] + '\n'.join(lines) + '\n' + s[e:]
    open(path, 'w').write(s)


def main():
    rows = [l.rstrip('\n').split('\t') for l in open(sys.argv[1])
            if not l.startswith('#')]
    hdr, rows = rows[0], [dict(zip(rows[0], r)) for r in rows[1:]]
    instrs = load_instrs(sys.argv[2])
    ops = classify(rows, instrs)
    intr, pats, blts = gen(ops, instrs)
    splice('llvm/include/llvm/IR/IntrinsicsPowerPC.td',
           ['let TargetPrefix = "ppc" in {'] + intr + ['}'], '//')
    leaves = [p for p in pats if p.startswith('def SPE') or p == '']
    rest = [p for p in pats if p not in leaves]
    splice('llvm/lib/Target/PowerPC/PPCInstrSPE.td',
           leaves + ['let Predicates = [HasSPE] in {'] +
           [p for p in rest if not p.startswith('let Predicates')] + ['}'] +
           [p for p in rest if p.startswith('let Predicates')], '//')
    splice('clang/include/clang/Basic/BuiltinsPPC.def', blts, '//')
    gen_test(ops, instrs)
    print(f'{len(ops)} builtins', file=sys.stderr)


if __name__ == '__main__':
    main()
