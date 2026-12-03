#!/usr/bin/env python3
r"""Generate the SPE intrinsics, their patterns and the clang builtins.

The SPE2PIM operation intrinsics (3.7.1 SPE2, 3.7.2 EFP2) that map to an
instruction LLVM implements become:

  llvm/include/llvm/IR/IntrinsicsPowerPC.td  int_ppc_spe_* intrinsics
  llvm/lib/Target/PowerPC/PPCInstrSPE.td     selection patterns
  clang/include/clang/Basic/BuiltinsPPC.def  __builtin_spe_* builtins
  clang/lib/CodeGen/TargetBuiltins/PPC.cpp   the builtins that write back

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
  SPE2, other     __builtin_spe_<mn>(params)            SPE2PIM prototype
                                                        order, literals as
                                                        immediates (evinsb,
                                                        evxtrd, the "d=a"
                                                        dot products, ...)
  update          __builtin_spe_<mn>u(void *pp, n)      loads; n is the
                  __builtin_spe_<mn>u(v, void *pp, n)   stores; 1-31 units
  modify          __builtin_spe_<mn>mx(V2i *pa, b)      loads
                  __builtin_spe_<mn>mx(v, V2i *pa, b)   stores
The load and store builtins take the effective address: SPE2PIM scales the
5-bit literal of a D-form intrinsic by the access size (8, 4, 2 or 1) and the
X-form intrinsics take a byte offset. The update and modify builtins write
back an address operand, so they take its address: pp points to the pointer
(the new effective address is stored there, SPE2PIM 3.2.2); pa points to the
64-bit control word, element 0 = a0:31 (mode, offset, length) and element 1 =
a32:63 (index), which is updated in place (SPE2PIM 3.2.3).
"""
import json
import re
import sys

BEGIN = 'BEGIN SPE intrinsics'
END = 'END SPE intrinsics'

# SPE2PIM names the parameters a, b, c, d by position except here (the
# synopsis "d = __ev_insb (a,b,c,s)", pp. 3-403, 3-404).
PARAM_NAMES = {'evinsb': 'abcs', 'evinsh': 'abcs'}
# Immediate leaves by instruction operand class.
LEAVES = {'u2imm': 'SPEu2timm', 'u3imm': 'SPEu3timm', 'u4imm': 'SPEu4timm',
          'u5imm': 'SPEu5timm', 's5imm': 'SPEs5timm',
          'u3imm_nz': 'SPEu3nztimm'}
VECTOR_CLASSES = ('sperc', 'sperc_nor0')

# Predicate kinds (GCC order) and the CR field bit each one reads: evcmp*
# sets crD to ch || cl || (ch | cl) || (ch & cl) (SPEPEM, evcmpgts).
PRED_KINDS = [('all', 'sub_un'), ('any', 'sub_eq'), ('upper', 'sub_lt'),
              ('lower', 'sub_gt')]
# The bit of the CR field each subregister names, for SPE_CRBIT.
CR_BIT = {'sub_lt': 0, 'sub_gt': 1, 'sub_eq': 2, 'sub_un': 3}


def acc_use(instr):
    """Return '', 'def' or 'use' for how the instruction treats the
    accumulator (its Uses and Defs of SPEACC)."""
    if instr['uses']:
        return 'use'
    return 'def' if instr['defs'] else ''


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
        acc = lambda l: any(x['def'] == 'SPEACC' for x in r.get(l, []))
        out[asm] = dict(name=name, ins=ins, outs=outs, preds=preds,
                        innames=[a[1] for a in r['InOperandList']['args']],
                        asm=r['AsmString'], uses=acc('Uses'), defs=acc('Defs'))
    return out


def feature(instr):
    if 'HasSPE2' in instr['preds']:
        return 'spe2', 'HasSPE2'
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


SCALE = {'SPEAddr1': 1, 'SPEAddr2': 2, 'SPEAddr4': 4, 'SPEAddr8': 8}


def spe_addr(ins):
    """The address pattern of a D-form load or store: SPEAddr2/4/8."""
    dis = [c for c in ins['ins'] if c.startswith('spe') and c.endswith('dis')]
    return {'spe1dis': 'SPEAddr1', 'spe2dis': 'SPEAddr2',
            'spe4dis': 'SPEAddr4', 'spe8dis': 'SPEAddr8'}[dis[0]]


def upd_scale(ins):
    """Access size of an update form: its spe<N>disnz operand."""
    dis = [c for c in ins['ins'] if re.match(r'^spe\ddisnz$', c)]
    return int(dis[0][3])


def generic(mn, maps, args, tied, ins):
    """Intrinsic operands and instruction operands of the other SPE2 shapes.

    Returns [(param, type)] in prototype order and, in the order of the
    instruction's inputs, the param each input takes. The "Maps to" operands
    (after d) name the params; the asm string names the inputs; a tied rD
    ("d=a") takes a."""
    names = PARAM_NAMES.get(mn, 'abcd')[:len(args)] if args != [''] else ''
    params = list(zip(names, args))
    letters = maps.split(' ', 1)[1].split(',') if ' ' in maps else ['d']
    asmops = re.findall(r'\$(\w+)', ins['asm'])
    by_name = dict(zip(asmops, letters))
    if tied:
        by_name['RTi'] = 'a'
    return params, [by_name[n] for n in ins['innames']]


def classify(rows, instrs):
    ops = {}
    for r in rows:
        maps = r['maps_to']
        tied = maps.startswith('d=a ')
        if tied:
            maps = maps[4:]
        mn = maps.split()[0] if maps else ''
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
        V = '__ev64_opaque__'
        if ret == '_Bool':
            kind = 'pred'
        elif ';' in maps:
            kind = 'select'
        elif ret == 'void':
            upd = '&' in args[1]
            if args[2].startswith('int32'):
                if not upd:
                    continue  # The X form uses the D-form builtin.
                kind = 'storemx'
            else:
                kind = 'storeu' if upd else 'store'
        elif '*' in args[0]:
            upd = '&' in args[0]
            if args[1].startswith('int32'):
                if not upd:
                    continue
                kind = 'loadmx'
            else:
                kind = 'loadu' if upd else 'load'
        elif tied or 'HasSPE2' in instrs[mn]['preds'] and not (
                args in ([V, V], [V], ['5-bit signed'],
                         [V, '5-bit unsigned'], ['5-bit unsigned', V])):
            kind = 'generic'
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
            key = mn.replace('.', '_rc')
        ops.setdefault(key, dict(kind=kind, mn=mn, maps=maps, args=args,
                                 tied=tied))
    return ops


def gen(ops, instrs):
    intr, pats, blts, custom = [], [], [], []
    pats.append('def SPEu5timm : TImmLeaf<i32, [{ return isUInt<5>(Imm); }]>;')
    pats.append('def SPEs5timm : TImmLeaf<i32, [{ return isInt<5>(Imm); }]>;')
    for n in (2, 3, 4):
        pats.append(f'def SPEu{n}timm : TImmLeaf<i32, [{{ return isUInt<{n}>(Imm); }}]>;')
    pats.append('def SPEu3nztimm : TImmLeaf<i32, '
                '[{ return Imm >= 1 && Imm <= 7; }]>;')
    pats.append('def SPEu5nztimm : TImmLeaf<i32, '
                '[{ return Imm >= 1 && Imm <= 31; }]>;')
    for n in (2, 4, 8):
        pats.append(f'def SPEdisp{n} : SDNodeXForm<timm, [{{\n'
                    f'  return CurDAG->getTargetConstant(N->getZExtValue() * {n}, '
                    f'SDLoc(N), MVT::i32);\n}}]>;')
    for i, (kind, _) in enumerate(PRED_KINDS):
        pats.append(f'def SPEpred_{kind} : TImmLeaf<i32, [{{ return Imm == {i}; }}]>;')
    pats.append('')
    for key in sorted(ops):
        op = ops[key]
        mn, kind = op['mn'], op['kind']
        ins = instrs[mn]
        feat, pred = feature(ins)
        preds = '[HasSPE' + (f', {pred}' if pred else '') + ']'
        acc = acc_use(ins)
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
            if ins['ins'] == ['memrr']:
                # evlvsl/evlvsr: the EA is (a32:63|0) + b32:63 and nothing
                # is loaded (SPE2PIM pp. 3-436, 3-437).
                dst = ', '.join(f'(i32 (EXTRACT_SUBREG {x}, sub_32))'
                                for x in names)
            else:
                dst = ', '.join(operand(c, x)
                                for c, x in zip(ins['ins'], names))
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
            # With CR bits: isel on the bit. Without (below -O2), CR bits
            # are not allocatable: read the bit with SPE_CRBIT.
            base = 'HasSPE' + (f', {pred}' if pred else '')
            for k, sub in PRED_KINDS:
                src = f'(i32 ({iname} SPEpred_{k}, v2i32:$a, v2i32:$b))'
                pats.append(f'let Predicates = [{base}, UseCRBits] in\n'
                            f'def : Pat<{src},\n          (ISEL (LI 1), (LI 0), '
                            f'(EXTRACT_SUBREG ({I} $a, $b), {sub}))>;')
                pats.append(f'let Predicates = [{base}, NoCRBits] in\n'
                            f'def : Pat<{src},\n          '
                            f'(SPE_CRBIT ({I} $a, $b), {CR_BIT[sub]})>;')
            btype = 'iIiV2iV2i'
        elif kind == 'select':
            sig = f'[{v}], [{v}, {v}, {v}, {v}], [IntrNoMem]'
            pats.append(f'def : Pat<(v2i32 ({iname} v2i32:$a, v2i32:$b, '
                        f'v2i32:$c, v2i32:$d)),\n          '
                        f'(EVSEL $c, $d, ({I} $a, $b))>;')
            btype = 'V2iV2iV2iV2iV2i'
        elif kind == 'generic':
            params, dst = generic(mn, op['maps'], op['args'], op['tied'], ins)
            leaf = {}
            for p, c in zip(dst, ins['ins']):
                if c not in VECTOR_CLASSES:
                    leaf[p] = LEAVES[c]
            tys = [v if t == '__ev64_opaque__' else 'llvm_i32_ty'
                   for _, t in params]
            imms = ''.join(f', ImmArg<ArgIndex<{i}>>'
                           for i, (p, _) in enumerate(params) if p in leaf)
            m0 = mem[1:-1]
            sig = f'[{v}], [{", ".join(tys)}], [{m0}{imms}]'
            src = ', '.join(f'{leaf[p]}:${p}' if p in leaf else f'v2i32:${p}'
                            for p, _ in params)
            dstops = ', '.join(f'{leaf[p]}:${p}' if p in leaf else f'${p}'
                               for p in dst)
            assert ins['outs'] == ['sperc'], mn
            pats.append(f'def : Pat<(v2i32 ({iname}{" " if src else ""}{src})), '
                        f'({I}{" " if dstops else ""}{dstops})>;')
            btype = 'V2i' + ''.join('IUi' if p in leaf else 'V2i'
                                    for p, _ in params)
        elif kind in ('loadu', 'storeu'):
            n = upd_scale(ins)
            disp = f'(SPEdisp{n} $n)' if n > 1 else 'SPEu5nztimm:$n'
            attrs = 'n'
            if kind == 'loadu':
                sig = (f'[{v}, llvm_ptr_ty], [llvm_ptr_ty, llvm_i32_ty], '
                       '[IntrReadMem, IntrArgMemOnly, ImmArg<ArgIndex<1>>]')
                pats.append(f'def : Pat<({iname} iPTR:$p, SPEu5nztimm:$n), '
                            f'({I} {disp}, $p)>;')
                btype = 'V2iv*IUi'
            else:
                sig = (f'[llvm_ptr_ty], [{v}, llvm_ptr_ty, llvm_i32_ty], '
                       '[IntrWriteMem, IntrArgMemOnly, ImmArg<ArgIndex<2>>]')
                pats.append(f'def : Pat<({iname} v2i32:$v, iPTR:$p, '
                            f'SPEu5nztimm:$n), ({I} $v, {disp}, $p)>;')
                btype = 'vV2iv*IUi'
            custom.append((bname, iname, kind == 'loadu', False))
        elif kind in ('loadmx', 'storemx'):
            attrs = 'n'
            if kind == 'loadmx':
                sig = f'[{v}, {v}], [{v}, llvm_i32_ty], [IntrReadMem]'
                pats.append(f'def : Pat<({iname} v2i32:$a, i32:$b), '
                            f'({I} $a, $b)>;')
                btype = 'V2iV2i*i'
            else:
                sig = f'[{v}], [{v}, {v}, llvm_i32_ty], [IntrWriteMem]'
                pats.append(f'def : Pat<({iname} v2i32:$v, v2i32:$a, '
                            f'i32:$b), ({I} $v, $a, $b)>;')
                btype = 'vV2iV2i*i'
            custom.append((bname, iname, kind == 'loadmx', True))
        elif kind == 'brinc':
            sig = '[llvm_i32_ty], [llvm_i32_ty, llvm_i32_ty], [IntrNoMem]'
            pats.append(f'def : Pat<(i32 ({iname} i32:$a, i32:$b)), '
                        f'({I} $a, $b)>;')
            btype = 'UiUiUi'
        if pats[-1] is None:
            raise ValueError(f'{mn}: unexpected outputs {ins["outs"]}')
        if custom and custom[-1][0] == bname:
            # Lowered by emitSPEWriteBack in clang, not by name.
            intr.append(f'def {iname} : DefaultAttrsIntrinsic<{sig}>;')
        else:
            intr.append(f'def {iname} : ClangBuiltin<"{bname}">,\n'
                        f'    DefaultAttrsIntrinsic<{sig}>;')
        blts.append(f'TARGET_BUILTIN({bname}, "{btype}", "{attrs}", "{feat}")')
        if pred and kind != 'pred':
            # Group the patterns of instructions with an extra predicate.
            last = pats.pop()
            n = 1
            group = [last] + [pats.pop() for _ in range(n - 1)]
            pats.extend(f'let Predicates = {preds} in {{\n{p}\n}}' if '\n' in p
                        else f'let Predicates = {preds} in {p}'
                        for p in reversed(group))
    return intr, pats, blts, custom


def gen_test(ops, instrs, spe2):
    """One function per intrinsic, checking the instruction it selects."""
    v = '<2 x i32>'
    cpu = 'e200z7' if spe2 else 'e200z4'
    out = ['; Generated by plans/tools/gen_spe_intrinsics.py; do not edit.',
           f'; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu={cpu} '
           '-verify-machineinstrs < %s | FileCheck %s',
           f'; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu={cpu} -mattr=+vle '
           '-verify-machineinstrs < %s | FileCheck %s',
           '']
    if spe2:
        out += ['; Each SPE2 intrinsic (SPE2PIM 3.7.1) selects its instruction.'
                ' Update loads and',
                '; stores return the new address; modify loads and stores '
                'return the new',
                '; 64-bit control word.', '']
    else:
        out += ['; Each SPE intrinsic (SPE2PIM 3.7.1, 3.7.2) selects its '
                'instruction. Loads and',
                '; stores use the indexed form; predicates read a bit of the CR '
                'field with isel.', '']
    for key in sorted(ops):
        mn, kind = ops[key]['mn'], ops[key]['kind']
        if (feature(instrs[mn])[0] == 'spe2') != spe2:
            continue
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
        elif kind == 'generic':
            ps, _ = generic(mn, ops[key]['maps'], ops[key]['args'],
                            ops[key]['tied'], instrs[mn])
            vec = [p for p, t in ps if t == '__ev64_opaque__']
            params = ', '.join(f'{v} %{p}' for p in vec)
            # Literal 1 fits every field, including evxtrd's 1-7.
            call = ', '.join(f'{v} %{p}' if p in vec else 'i32 1'
                             for p, _ in ps)
            decl, want = v, [mn]
        elif kind == 'loadu':
            n = upd_scale(instrs[mn])
            params, call, decl = 'ptr %p', 'ptr %p, i32 3', f'{{{v}, ptr}}'
            want = [f'{mn} {{{{[0-9]+}}}}, {3 * n}(3)']
        elif kind == 'storeu':
            n = upd_scale(instrs[mn])
            params, call, decl = f'{v} %v, ptr %p', f'{v} %v, ptr %p, i32 3', \
                'ptr'
            want = [f'{mn} 3, {3 * n}(4)']
        elif kind == 'loadmx':
            params = call = f'{v} %a, i32 %b'
            decl, want = f'{{{v}, {v}}}', [f'{mn} {{{{[0-9]+}}}}, 3, 4']
        elif kind == 'storemx':
            params = call = f'{v} %v, {v} %a, i32 %b'
            decl, want = v, [f'{mn} 3, 4, 5']
        name = key
        fdecl = v if kind in ('loadu', 'loadmx') else decl
        out.append(f'define {fdecl} @{name}({params}) {{')
        out.append(f'; CHECK-LABEL: {name}:')
        out += [f'; CHECK: {w}' for w in want]
        if kind in ('load', 'store'):
            # A displacement of three units fits the D form.
            off = SCALE[spe_addr(instrs[mn])] * 3
            out.append(f'  %q = getelementptr i8, ptr %p, i32 {off}')
        if decl == 'void':
            out.append(f'  call void {f}({call})')
            out.append('  ret void')
        elif kind in ('loadu', 'loadmx'):
            # The loaded value; the written-back operand is checked by the
            # instruction's register constraint.
            out.append(f'  %r = call {decl} {f}({call})')
            out.append(f'  %d = extractvalue {decl} %r, 0')
            out.append(f'  ret {v} %d')
        else:
            out.append(f'  %r = call {decl} {f}({call})')
            out.append(f'  ret {decl} %r')
        out.append('}')
        out.append('')
        if kind in ('load', 'store'):
            # A register + register address uses the indexed form.
            xn = instrs[mn + 'x']['asm'].split()[0]
            if kind == 'load':
                xparams, xcall, xwant = 'ptr %p, i32 %n', 'ptr %q', \
                    f'{xn} 3, 3, 4'
            else:
                xparams, xcall, xwant = f'{v} %v, ptr %p, i32 %n', \
                    f'{v} %v, ptr %q', f'{xn} 3, 4, 5'
            out.append(f'define {decl} @{name}_x({xparams}) {{')
            out.append(f'; CHECK-LABEL: {name}_x:')
            out.append(f'; CHECK: {xwant}')
            out.append('  %q = getelementptr i8, ptr %p, i32 %n')
            if decl == 'void':
                out.append(f'  call void {f}({xcall})')
                out.append('  ret void')
            else:
                out.append(f'  %r = call {decl} {f}({xcall})')
                out.append(f'  ret {decl} %r')
            out.append('}')
            out.append('')
    path = 'llvm/test/CodeGen/PowerPC/%s-intrinsics.ll' % (
        'spe2' if spe2 else 'spe')
    open(path, 'w').write('\n'.join(out))


def gen_pred_test(ops, instrs):
    """The predicate intrinsics without allocatable CR bits (below -O2)."""
    v = '<2 x i32>'
    out = ['; Generated by plans/tools/gen_spe_intrinsics.py; do not edit.',
           '; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -O0 '
           '-verify-machineinstrs < %s | FileCheck %s',
           '; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -O1 '
           '-verify-machineinstrs < %s | FileCheck %s',
           '; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -O2 '
           '-mattr=-crbits -verify-machineinstrs < %s | FileCheck %s',
           '; RUN: llc -mtriple=powerpc-unknown-eabi -mcpu=e200z4 -O0 '
           '-mattr=+vle -verify-machineinstrs < %s | FileCheck %s',
           '',
           '; Without allocatable CR bits, an SPE predicate reads its bit of '
           'the compare\'s',
           '; CR field with mfcr and rlwinm: bit 4 * crN + k (k = 3 all, 2 '
           'any, 0 upper, 1',
           '; lower) rotated to bit 31. Each compare here uses cr0.', '']
    for key in sorted(ops):
        if ops[key]['kind'] != 'pred':
            continue
        mn = ops[key]['mn']
        f = f'@llvm.ppc.spe.{key}'
        for i, (k, sub) in enumerate(PRED_KINDS):
            name = f'{key}_{k}'
            out += [f'define i32 @{name}({v} %a, {v} %b) {{',
                    f'; CHECK-LABEL: {name}:',
                    f'; CHECK: {mn} 0, 3, 4',
                    '; CHECK-NEXT: mfcr 3',
                    # Book E prints rlwinm 3, 3, 1, 31, 31 as srwi; VLE
                    # uses se_srwi.
                    '; CHECK-NEXT: ' + (
                        '{{srwi 3, 3, 31|se_srwi 3, 31}}'
                        if CR_BIT[sub] == 0 else
                        f'rlwinm 3, 3, {CR_BIT[sub] + 1}, 31, 31'),
                    f'  %r = call i32 {f}(i32 {i}, {v} %a, {v} %b)',
                    '  ret i32 %r', '}', '']
    open('llvm/test/CodeGen/PowerPC/spe-predicates-nocrbits.ll', 'w').write(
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
    intr, pats, blts, custom = gen(ops, instrs)
    splice('llvm/include/llvm/IR/IntrinsicsPowerPC.td',
           ['let TargetPrefix = "ppc" in {'] + intr + ['}'], '//')
    leaves = [p for p in pats if p.startswith('def SPE') or p == '']
    rest = [p for p in pats if p not in leaves]
    splice('llvm/lib/Target/PowerPC/PPCInstrSPE.td',
           leaves + ['let Predicates = [HasSPE] in {'] +
           [p for p in rest if not p.startswith('let Predicates')] + ['}'] +
           [p for p in rest if p.startswith('let Predicates')], '//')
    splice('clang/include/clang/Basic/BuiltinsPPC.def', blts, '//')
    splice('clang/lib/CodeGen/TargetBuiltins/PPC.cpp',
           [f'  case PPC::BI{b}:\n'
            f'    return emitSPEWriteBack(*this, E, Intrinsic::'
            f'{i[len("int_"):]},\n'
            f'                            /*IsLoad=*/{str(ld).lower()}, '
            f'/*IsModify=*/{str(md).lower()});'
            for b, i, ld, md in custom], '//')
    gen_test(ops, instrs, False)
    gen_test(ops, instrs, True)
    gen_pred_test(ops, instrs)
    print(f'{len(ops)} builtins', file=sys.stderr)


if __name__ == '__main__':
    main()
