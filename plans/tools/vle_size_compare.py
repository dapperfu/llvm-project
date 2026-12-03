#!/usr/bin/env python3
"""Compare the VLE code size of clang and NXP GCC on the DEVKIT-MPC5744P sources.

  python3 -I plans/tools/vle_size_compare.py build DEVKIT_DIR OUT_DIR [--levels O0,Os,Oz,O2]
  python3 -I plans/tools/vle_size_compare.py report OUT_DIR

`build` compiles every Examples/MPC5744P/*/src/*.c that both compilers accept
without a C library, with GCC (-mcpu=e200z4 -mvle, how NXP builds for the
MPC5744P) and clang (-mcpu=e200z4251n3), -mhard-float -fsigned-char
-ffunction-sections -fdata-sections, into OUT_DIR/<g|c><level>_<hash>.o.
GCC 4.9 has no -Oz, so that level is built with clang only.
GCC is a local oracle only (plans/ppc-vle-e200.md, ground rules).

`report` prints, per compiler and level: code bytes (executable sections, the
shared .core_exceptions_table excluded), instructions and the 16-bit share.
For clang it also estimates what later passes would save:
  - se_ tiers: 32-bit instructions with a 16-bit se_ form [VLEPEM Table A-1
    register classes, se_ instruction pages] with the current operands (1),
    with every GPR in RX = r0-r7, r24-r31 (2), and with two-address
    constraints also met (3);
  - rebasing: loads and stores whose displacement leaves the SD4 range but
    would fit if a group sharing one base value used base+D (upper bound);
  - tail calls, constant e_lis, e_lis/e_or2i pairs that fit e_li (LI20), and
    symbol@l accesses (small-data candidates).
"""
import argparse
import collections
import concurrent.futures
import glob
import hashlib
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BIN = os.path.join(ROOT, 'build-e200', 'bin')
GCC = os.path.join(ROOT, 'S32DS/build_tools/powerpc-eabivle-4_9/bin/powerpc-eabivle-gcc')
COMMON = ['-mhard-float', '-fsigned-char', '-ffunction-sections', '-fdata-sections']
COMPILERS = {
    'g': [GCC, '-mcpu=e200z4', '-mvle'],
    'c': [os.path.join(BIN, 'clang'), '--target=powerpc-unknown-eabi', '-mcpu=e200z4251n3', '-w'],
}
SKIP_SECTIONS = ('.core_exceptions',)
RX = set(range(0, 8)) | set(range(24, 32))
SCALE = {'lwz': 4, 'stw': 4, 'lhz': 2, 'sth': 2, 'lbz': 1, 'stb': 1}


# --------------------------------------------------------------------- build
def sources(devkit):
    return sorted(glob.glob(os.path.join(devkit, 'Examples/MPC5744P/*/src/*.c')))


def compile_one(kind, level, src, out):
    ex = os.path.dirname(os.path.dirname(src))
    cmd = COMPILERS[kind] + COMMON + ['-' + level, '-I' + os.path.join(ex, 'include'),
                                      '-I' + os.path.join(ex, 'src'), '-c', src, '-o', out]
    return subprocess.run(cmd, capture_output=True).returncode == 0


def build(args):
    os.makedirs(args.out, exist_ok=True)
    levels = args.levels.split(',')
    srcs = sources(args.devkit)
    jobs = {}
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        for src in srcs:
            h = hashlib.md5(src.encode()).hexdigest()[:8]
            for level in levels:
                for kind in COMPILERS:
                    if kind == 'g' and level == 'Oz':
                        continue  # GCC 4.9 has no -Oz
                    out = os.path.join(args.out, f'{kind}{level}_{h}.o')
                    jobs[(src, level, kind, out)] = pool.submit(compile_one, kind, level, src, out)
    kept = 0
    for src in srcs:
        ok = all(f.result() for (s, _, _, _), f in jobs.items() if s == src)
        if not ok:
            for (s, _, _, out), _ in jobs.items():
                if s == src and os.path.exists(out):
                    os.remove(out)
        kept += ok
    print(f'{kept} of {len(srcs)} sources built by both compilers at {args.levels}')


# -------------------------------------------------------------------- report
def disasm(path):
    """Yield (function, size, mnemonic, operands, address, relocated)."""
    text = subprocess.run([os.path.join(BIN, 'llvm-objdump'), '-d', '-r', '--mcpu=e200z4251n3', path],
                          capture_output=True, text=True).stdout
    sec = fn = None
    pending = None
    for line in text.splitlines():
        m = re.match(r'Disassembly of section (\S+):', line)
        if m:
            sec = m.group(1)
            continue
        m = re.match(r'[0-9a-f]+ <(.+)>:', line)
        if m:
            fn = m.group(1)
            continue
        if re.match(r'\s+[0-9a-f]+:\s+R_PPC', line) and pending:
            pending[5] = True
            continue
        m = re.match(r'\s+([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*\t(\S+)\s*(.*)', line)
        if m and sec and not sec.startswith(SKIP_SECTIONS):
            if pending:
                yield tuple(pending)
            pending = [fn, len(m.group(2).split()), m.group(3),
                       m.group(4).split('#')[0].strip(), int(m.group(1), 16), False]
    if pending:
        yield tuple(pending)


def code_bytes(path):
    out = subprocess.run([os.path.join(BIN, 'llvm-readelf'), '-S', '-W', path],
                         capture_output=True, text=True).stdout
    total = 0
    for line in out.splitlines():
        m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)\s+\S+\s+(\S*)', line)
        if m and 'X' in m.group(3) and not m.group(1).startswith(SKIP_SECTIONS):
            total += int(m.group(2), 16)
    return total


def single_bit(v):
    v &= 0xffffffff
    return v != 0 and v & (v - 1) == 0


def low_mask(v):
    v &= 0xffffffff
    return v != 0 and v & (v + 1) == 0


def rlw_mask(mb, me):
    m, i = 0, mb
    while True:
        m |= 1 << (31 - i)
        if i == me:
            return m
        i = (i + 1) % 32


def se_form(mn, ops, addr, relocated, tier):
    """The se_ instruction a 32-bit instruction could become, or None."""
    o = [x.strip() for x in ops.split(',')] if ops else []
    rx = (lambda *rs: True) if tier >= 2 else (lambda *rs: all(r in RX for r in rs))
    tied = (lambda a, b: True) if tier >= 3 else (lambda a, b: a == b)
    try:
        if mn == 'e_li' and len(o) == 2:
            rd, v = int(o[0]), int(o[1])
            if rx(rd):
                if 0 <= v <= 127:
                    return 'se_li'
                if single_bit(v):
                    return 'se_bgeni'
                if low_mask(v):
                    return 'se_bmaski'
        if mn == 'e_lis' and len(o) == 2 and not relocated:
            if rx(int(o[0])) and single_bit(int(o[1]) << 16):
                return 'se_bgeni'
        if mn.startswith('e_') and mn[2:] in SCALE and len(o) == 2:
            m = re.match(r'(-?\d+)\((\d+)\)', o[1])
            s = SCALE[mn[2:]]
            if m and not relocated:
                d, ra = int(m.group(1)), int(m.group(2))
                if rx(int(o[0]), ra) and 0 <= d <= 15 * s and d % s == 0:
                    return 'se_' + mn[2:]
        if mn == 'mr' and len(o) == 2:
            if tier >= 2 or int(o[0]) in RX or int(o[1]) in RX:
                return 'se_mr'
        if mn in ('or', 'and', 'add', 'mullw', 'andc', 'slw', 'srw', 'sraw', 'subf') and len(o) == 3:
            rd, ra, rb = map(int, o)
            comm = mn in ('or', 'and', 'add', 'mullw', 'subf')
            if rx(rd, ra, rb) and (tied(rd, ra) or (comm and tied(rd, rb))):
                return 'se_' + mn
        if mn in ('not', 'neg', 'extsb', 'extsh') and len(o) == 2:
            rd, rs = map(int, o)
            if rx(rd, rs) and tied(rd, rs):
                return 'se_' + mn
        if mn in ('e_add16i', 'e_addi') and len(o) == 3 and not relocated:
            rd, ra, v = map(int, o)
            if rx(rd, ra) and tied(rd, ra) and (1 <= v <= 32 or -32 <= v <= -1):
                return 'se_addi' if v > 0 else 'se_subi'
        if mn in ('e_slwi', 'e_srwi', 'srawi') and len(o) == 3:
            rd, rs, _ = map(int, o)
            if rx(rd, rs) and tied(rd, rs):
                return 'se_' + mn.replace('e_', '')
        if mn == 'e_rlwinm' and len(o) == 5:
            rd, rs, sh, mb, me = map(int, o)
            if rx(rd, rs) and tied(rd, rs):
                if sh == 0 and (mb, me) == (24, 31):
                    return 'se_extzb'
                if sh == 0 and (mb, me) == (16, 31):
                    return 'se_extzh'
                if sh == 0 and single_bit(~rlw_mask(mb, me)):
                    return 'se_bclri'
                if sh == 0 and low_mask(rlw_mask(mb, me)) and rlw_mask(mb, me) < 32:
                    return 'se_andi'
                if mb == 0 and me == 31 - sh:
                    return 'se_slwi'
                if me == 31 and sh == (32 - mb) % 32:
                    return 'se_srwi'
        if mn == 'e_ori' and len(o) == 3:
            rd, rs, v = map(int, o)
            if rx(rd, rs) and tied(rd, rs) and single_bit(v):
                return 'se_bseti'
        if mn == 'e_or2i' and len(o) == 2 and not relocated:
            if rx(int(o[0])) and single_bit(int(o[1])):
                return 'se_bseti'
        if mn in ('e_andi.', 'e_and2i.') and single_bit(int(o[-1])) and rx(*map(int, o[:-1])):
            return 'se_btsti'  # only if the result register is dead
        if mn in ('e_cmpi', 'e_cmpli') and len(o) == 3:
            crf, ra, v = map(int, o)
            if crf == 0 and rx(ra):
                if mn == 'e_cmpi' and 0 <= v <= 31:
                    return 'se_cmpi'
                if mn == 'e_cmpli' and 1 <= v <= 32:
                    return 'se_cmpli'
        if mn in ('e_cmp16i', 'e_cmpl16i') and len(o) == 2:
            ra, v = map(int, o)
            if rx(ra) and ((mn == 'e_cmp16i' and 0 <= v <= 31) or (mn == 'e_cmpl16i' and 1 <= v <= 32)):
                return 'se_cmpi' if mn == 'e_cmp16i' else 'se_cmpli'
        if mn in ('cmpw', 'cmplw') and len(o) in (2, 3):
            v = list(map(int, o))
            if (len(v) == 2 or v[0] == 0) and rx(*v[-2:]):
                return 'se_cmp' if mn == 'cmpw' else 'se_cmpl'
        if mn in ('mflr', 'mtlr', 'mfctr', 'mtctr') and len(o) == 1 and rx(int(o[0])):
            return 'se_' + mn
        if re.match(r'e_(b|beq|bne|blt|bgt|ble|bge|bso|bns)$', mn) and not relocated:
            m = re.match(r'(?:(\d+), )?0x([0-9a-f]+)', ops)
            if m and m.group(1) in (None, '0') and -256 <= int(m.group(2), 16) - addr <= 254:
                return 'se_' + mn[2:]
    except ValueError:
        return None
    return None


def rebase_gain(insns):
    """Upper bound on loads and stores brought into SD4 range by rebasing."""
    groups = collections.defaultdict(list)
    gen = collections.Counter()
    for fn, size, mn, ops, addr, rel in insns:
        m = re.match(r'(\d+), (-?\d+)\((\d+)\)', ops)
        base = mn.split('_', 1)[-1]
        if base in SCALE and m and not rel:
            groups[(fn, int(m.group(3)), gen[(fn, int(m.group(3)))])].append((SCALE[base], int(m.group(2))))
        d = re.match(r'(\d+)', ops)
        if d and not re.search(r'(st[bhw]|cmp|^se_b|^e_b|^mt|btst)', mn):
            gen[(fn, int(d.group(1)))] += 1
    fits = lambda s, x: 0 <= x <= 15 * s and x % s == 0
    gain = 0
    for L in groups.values():
        now = sum(fits(s, x) for s, x in L)
        best = max(sum(fits(s, x - b) for s, x in L) for b in {x for _, x in L} | {0})
        gain += max(0, best - now - 1)
    return gain


def report(args):
    tags = sorted({os.path.basename(p).split('_')[0] for p in glob.glob(os.path.join(args.out, '*_*.o'))},
                  key=lambda t: (t[1:], t[0]))
    for tag in tags:
        files = sorted(glob.glob(os.path.join(args.out, tag + '_*.o')))
        insns = [i for f in files for i in disasm(f)]
        total = sum(code_bytes(f) for f in files)
        n16 = sum(1 for i in insns if i[1] == 2)
        print(f'{tag:4s} files={len(files)} code={total} insns={len(insns)} 16-bit={n16} '
              f'({100.0 * n16 / max(1, len(insns)):.1f}%)')
        if not tag.startswith('c'):
            continue
        for tier in (1, 2, 3):
            n = sum(1 for fn, size, mn, ops, addr, rel in insns
                    if size == 4 and se_form(mn, ops, addr, rel, tier))
            print(f'     se_ tier {tier}: {n} insns -> {total - 2 * n} bytes')
        g = rebase_gain(insns)
        print(f'     rebasing: up to {g} more 16-bit loads/stores (-{2 * g} bytes)')
        c = collections.Counter()
        prev = None
        for fn, size, mn, ops, addr, rel in insns:
            if mn in ('e_b', 'b') and rel:
                c['tail calls'] += 1
            if mn == 'e_lis':
                c['e_lis symbol' if rel else 'e_lis constant'] += 1
            if prev and prev[2] == 'e_lis' and not prev[5] and mn in ('e_or2i', 'e_add16i') and not rel:
                po, o = prev[3].split(','), ops.split(',')
                if po[0] == o[0]:
                    hi, lo = int(po[1]) & 0xffff, int(o[-1])
                    v = (hi << 16) + (lo if mn == 'e_add16i' else lo & 0xffff)
                    v = (v + 2 ** 31) % 2 ** 32 - 2 ** 31
                    c['e_lis pairs fitting e_li'] += -2 ** 19 <= v < 2 ** 19
            if rel and re.match(r'e_(lwz|stw|lhz|sth|lbz|stb|lha|add16i)$', mn):
                c['symbol@l accesses'] += 1
            prev = (fn, size, mn, ops, addr, rel)
        print('     ' + ', '.join(f'{k}={v}' for k, v in sorted(c.items())))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest='cmd', required=True)
    b = sub.add_parser('build')
    b.add_argument('devkit')
    b.add_argument('out')
    b.add_argument('--levels', default='O0,Os,Oz,O2')
    r = sub.add_parser('report')
    r.add_argument('out')
    args = p.parse_args()
    {'build': build, 'report': report}[args.cmd](args)


if __name__ == '__main__':
    sys.exit(main())
