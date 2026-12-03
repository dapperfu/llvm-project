#!/usr/bin/env python3
r"""Check e200 ELF images before flashing, and compare a GCC-linked image with
an LLVM-linked image of the same program.

  smoke ELF [--map MAP] [--hex FILE]... [--flash A:S] [--ram A:S]
      Pre-flash checks of one image:
      - ELF header and entry point
      - PT_LOAD segments: overlaps, PF_PPC_VLE [VLEPIM 2.2.2]
      - load addresses inside flash (adjacent regions, such as an RCHW
        region and a reset vector region, count as one), copy-down (.data)
        load addresses
      - boot header (RCHW) and reset vector
      - stack pointer and small-data base registers set by the startup code
        before its first call, following it across its labels
        [PPCEABI pp. 5-6, 11]
      - every instruction decodes
      - the linker map agrees with the ELF
      - each Intel HEX or S-record file holds exactly the ELF load image.
        Without --hex, llvm-objcopy makes one, so the ELF-to-hex step is
        checked too.

  startup GCC_ELF GCC_MAP LLVM_ELF LLVM_MAP [--section S] [--object O]
      Compares the startup of two images: entry, boot header, startup
      sections, the startup code instruction by instruction (address operands
      compared by symbol), what the symbols it uses stand for (start(.data),
      lma(.data), end(ram), ...), the input sections the two maps place
      in the startup sections, and the objects whose data the startup copies
      or clears (GCC's crtbegin.o .bss and libgcc's __eabi .got2, say).

  opcodes A_ELF B_ELF [--function F]
      Compares the instructions of two images (for example the VLE builds of
      GCC and clang): totals, 16-bit and 32-bit instructions, VLE and shared
      Book E instructions, mnemonics by count, and each common function.
      The padding after each sized function is counted apart.

  registers ELF [ELF] [--header DEVICE.h] [--rules FILE] [--list] [--json FILE]
      The peripheral registers each function reads and writes, and how
      wide: constant propagation over each function (e_lis/e_or2i, e_add16i,
      ... and the stack slots of -O0 code) finds the address of every load
      and store, and the device header names it (SIUL2.MSCR[17],
      DMA_0.TCD[0].CITER): its '#define X (*(volatile struct X_tag *) ADDR)'
      instances, with the offsets from clang's record layouts
      (-fdump-record-layouts-complete). With a GCC and an LLVM image it
      compares them function by function, grouping accesses that overlap: a
      register only one image accesses is an error; a different width or
      offset (a byte store where the other reads and writes the 32-bit
      register, as GCC and clang do for an 8-bit volatile bit-field) is a
      warning. --rules FILE checks every access against the access sizes a
      device manual allows (mpc5744p_access_rules.tsv: the MPC5744P
      registers that take only 32-bit accesses, and the LINFlexD buffers).

  coverage JSON...
      Sums up the registers --json files of many examples: the registers and
      modules they exercise, and each example's comparison result.

The tools are LLVM's: llvm-readobj (JSON output) reads the ELF, llvm-objdump
disassembles it (VLE per SHF_PPC_VLE section, with the addresses that
lis/addi and e_lis/e_add16i pairs build), and llvm-objcopy writes the hex.
They come from --llvm-bin, $LLVM_BIN, build-e200/bin or PATH. No GNU tool is
used. Maps from GNU ld (-Map) and ld.lld (-Map) are both read.

--mcpu (and --mattr) go to llvm-objdump. Without them it decodes only the
instructions every core has: the e200z4/z7 e_lmv*/e_stmv* that interrupt
prologues use, dnh and SPE/EFPU2 do not decode. Pass the board's core, for
example --mcpu=e200z4251n3 for the MPC5744P; an instruction that core does
not have (SPE vector, efd*, Book E-only) is then a decode error.

Each finding is printed as "error:", "warning:" or "note:" with a check name.
The exit status is 1 when there is an error (or a warning, with --werror), so
a flashing script can stop on it.

The boot header layout is device-specific and not in reference/. The
"mpc55xx" profile is the BAM reset configuration halfword of the MPC55xx and
MPC56xx device reference manuals: RCHW at offset 0 with BOOT_ID 0x5A in bits
8-15 and VLE in bit 7, and the reset vector at offset 4. The "bootid"
profile checks only BOOT_ID and the reset vector, at --reset-vector-offset.
"""
import argparse
import bisect
import difflib
import fnmatch
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from collections import Counter, defaultdict

SHF_WRITE = 0x1
SHF_ALLOC = 0x2
SHF_EXECINSTR = 0x4
SHF_PPC_VLE = 0x10000000
PF_X = 0x1
PF_PPC_VLE = 0x10000000
EF_PPC_EMB = 0x80000000

# Instructions that write the high half of an address; their immediate is
# compared through the low half that completes it.
HIGH_HALF = {'lis', 'addis', 'oris', 'e_lis', 'e_add2is', 'e_or2is'}
# Instructions that complete an address in their first operand.
LOW_HALF = {'addi', 'la', 'ori', 'e_add16i', 'e_addi', 'e_ori', 'e_or2i',
            'se_addi', 'se_subi'}
# Base register -> (base symbol, its sections, where the ABI says the linker
# sets the symbol to 0 when none of the sections exists).
SMALL_DATA = {
    13: ('_SDA_BASE_', ('.sdata', '.sbss'), 'Power.org 32-bit ABI 4.8.1'),
    2: ('_SDA2_BASE_', ('.sdata2', '.sbss2'),
        'PPCEABI p. 11; Power.org 32-bit ABI 4.8.2'),
}
BOOT_SECTIONS = ('.rchw', '.RCHW', '.boot_header', '.bh', '.bam_bootarea',
                 '.boot', '.bootheader')
BOOT_SYMBOLS = ('__rchw', 'RCHW', '_rchw', 'rchw', 'boot_header',
                '__boot_header', '_boot_header', 'BOOT_HEADER')
# Tables that object files mark writable (SHF_WRITE) for dynamic linking but
# that nothing writes in a static image, so linker scripts put them in flash.
WRITABLE_TABLES = ('.ctors', '.dtors', '.preinit_array', '.init_array',
                   '.fini_array', '.eh_frame', '.gcc_except_table', '.jcr',
                   '.tm_clone_table')
STARTUP_NAME = re.compile(
    r'rchw|boot|bam|startup|reset|crt0|vector|ivor|exception|intc|^\.init',
    re.IGNORECASE)


# ---------------------------------------------------------------------------
# Reporting
# ---------------------------------------------------------------------------

class Report:
    def __init__(self, quiet=False):
        self.counts = Counter()
        self.quiet = quiet
        self.title = None

    def emit(self, level, check, msg):
        self.counts[level] += 1
        if level == 'ok' and self.quiet:
            return
        if self.title:
            print(f'\n== {self.title}')
            self.title = None
        print(f'{level}: [{check}] {msg}')

    def error(self, check, msg):
        self.emit('error', check, msg)

    def warning(self, check, msg):
        self.emit('warning', check, msg)

    def note(self, check, msg):
        self.emit('note', check, msg)

    def ok(self, check, msg):
        self.emit('ok', check, msg)

    def section(self, title):
        # Printed with the first finding under it.
        self.title = title

    def heading(self, title):
        # Printed now, for a table.
        self.title = None
        print(f'\n== {title}')

    def summary(self, werror):
        c = self.counts
        print(f'\n{c["error"]} error(s), {c["warning"]} warning(s), '
              f'{c["note"]} note(s), {c["ok"]} check(s) passed')
        return 1 if c['error'] or (werror and c['warning']) else 0


def hx(v):
    return f'0x{v:08x}'


def ranges_text(ranges, limit=4):
    parts = [f'{hx(a)}-{hx(b)}' for a, b in ranges[:limit]]
    if len(ranges) > limit:
        parts.append(f'... ({len(ranges)} ranges)')
    return ', '.join(parts)


# ---------------------------------------------------------------------------
# LLVM tools
# ---------------------------------------------------------------------------

class Tools:
    def __init__(self, bindir, mcpu=None, mattr=None):
        self.mcpu, self.mattr = mcpu, mattr
        root = os.path.dirname(os.path.dirname(os.path.dirname(
            os.path.abspath(__file__))))
        given = bindir or os.environ.get('LLVM_BIN')
        if given and not os.path.isfile(os.path.join(given, 'llvm-objdump')):
            sys.exit(f'error: no llvm-objdump in {given}')
        default = os.path.join(root, 'build-e200', 'bin')
        self.bindir = given or (default if os.path.isfile(
            os.path.join(default, 'llvm-objdump')) else None)

    def path(self, name):
        if self.bindir:
            return os.path.join(self.bindir, name)
        found = shutil.which(name)
        if not found:
            sys.exit(f'error: {name} not found; pass --llvm-bin')
        return found

    def run(self, name, *args):
        cmd = [self.path(name), *args]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode:
            sys.exit(f'error: {" ".join(cmd)} failed:\n{res.stderr}')
        return res.stdout


# ---------------------------------------------------------------------------
# ELF image (llvm-readobj --elf-output-style=JSON)
# ---------------------------------------------------------------------------

class Section:
    def __init__(self, s):
        self.index = s['Index']
        self.name = s['Name']['Name']
        self.type = s['Type']['Name']
        self.flags = s['Flags']['Value']
        self.addr = s['Address']
        self.offset = s['Offset']
        self.size = s['Size']
        self.align = s['AddressAlignment']
        self.lma = self.addr

    alloc = property(lambda self: bool(self.flags & SHF_ALLOC))
    write = property(lambda self: bool(self.flags & SHF_WRITE))
    exec = property(lambda self: bool(self.flags & SHF_EXECINSTR))
    vle = property(lambda self: bool(self.flags & SHF_PPC_VLE))
    nobits = property(lambda self: self.type == 'SHT_NOBITS')
    end = property(lambda self: self.addr + self.size)

    def flag_text(self):
        return ''.join(c for c, f in (('W', SHF_WRITE), ('A', SHF_ALLOC),
                                      ('X', SHF_EXECINSTR),
                                      ('V', SHF_PPC_VLE))
                       if self.flags & f)


class Segment:
    def __init__(self, p, index):
        self.index = index
        self.type = p['Type']['Name']
        self.offset = p['Offset']
        self.vaddr = p['VirtualAddress']
        self.paddr = p['PhysicalAddress']
        self.filesz = p['FileSize']
        self.memsz = p['MemSize']
        self.flags = p['Flags']['Value']



class Symbol:
    def __init__(self, s=None, name=None, value=None):
        if s is None:
            # A symbol that only the linker map has.
            self.name, self.value, self.size = name, value, 0
            self.type, self.bind, self.section = 'NoType', 'Global', '<map>'
            return
        self.name = s['Name']['Name']
        self.value = s['Value']
        self.size = s['Size']
        self.type = s['Type']['Name']
        self.bind = s['Binding']['Name']
        self.section = s['Section']['Name']


class Image:
    def __init__(self, path, tools, label=None):
        self.path = path
        self.label = label or os.path.basename(path)
        self.tools = tools
        out = tools.run('llvm-readobj', '--elf-output-style=JSON',
                        '--file-headers', '--sections', '--program-headers',
                        '--symbols', path)
        d = json.loads(out)[0]
        h = d['ElfHeader']
        self.elfclass = h['Ident']['Class']['Value']
        self.big_endian = h['Ident']['DataEncoding']['Value'] == 2
        self.machine = h['Machine']['Name']
        self.etype = h['Type']
        self.entry = h['Entry']
        self.eflags = h['Flags']['Value']
        self.sections = [Section(s['Section']) for s in d.get('Sections', [])]
        self.segments = [Segment(p['ProgramHeader'], i)
                         for i, p in enumerate(d.get('ProgramHeaders', []))]
        self.symbols = [Symbol(s['Symbol']) for s in d.get('Symbols', [])
                        if s['Symbol']['Name']['Name']
                        and s['Symbol']['Type']['Name'] not in ('Section',
                                                                 'File')]
        with open(path, 'rb') as f:
            self.data = f.read()
        self.loads = [p for p in self.segments if p.type == 'PT_LOAD']
        for s in self.alloc_sections():
            seg = self.segment_of(s)
            if seg:
                s.lma = seg.paddr + (s.addr - seg.vaddr)
        self.by_name = {s.name: s for s in self.sections}
        self._names_at = defaultdict(list)
        for sym in self.symbols:
            self._names_at[sym.value].append(sym.name)
        self.sym = {}
        for sym in self.symbols:
            if sym.name not in self.sym or sym.bind == 'Global':
                self.sym[sym.name] = sym
        self.elf_sym = dict(self.sym)
        counts = Counter(sym.name for sym in self.symbols)
        self.unique = {n for n, k in counts.items() if k == 1}
        self._disasm = None
        self._funcs = None
        self._code = None
        self.regions = []

    def add_map(self, mp):
        """Adds the map's memory regions and the symbols that only the map
        has. GNU ld, for one, lists _SDA_BASE_ in the map but may leave it out
        of the symbol table."""
        self.regions = self.regions or list(mp.regions)
        for name, value in mp.symbols.items():
            if name not in self.sym:
                sym = Symbol(name=name, value=value)
                self.symbols.append(sym)
                self.sym[name] = sym
                self._names_at[value].append(name)

    def alloc_sections(self):
        return [s for s in self.sections if s.alloc]

    def segment_of(self, sec):
        for p in self.loads:
            if p.vaddr <= sec.addr and sec.end <= p.vaddr + p.memsz and (
                    sec.size or p.vaddr <= sec.addr < p.vaddr + p.memsz):
                return p
        return None

    def sections_in(self, seg):
        return [s for s in self.alloc_sections() if s.size and
                seg.vaddr <= s.addr and s.end <= seg.vaddr + seg.memsz]

    def section_at(self, addr):
        for s in self.alloc_sections():
            if s.addr <= addr < s.end:
                return s
        return None

    def read(self, addr, n):
        s = self.section_at(addr)
        if not s or s.nobits or addr + n > s.end:
            return None
        off = s.offset + addr - s.addr
        return self.data[off:off + n]

    def word(self, addr):
        b = self.read(addr, 4)
        return int.from_bytes(b, 'big' if self.big_endian else 'little') \
            if b else None

    def names_at(self, addr):
        return set(self._names_at.get(addr, ()))

    def containing_symbol(self, addr):
        """The function or object symbol whose extent holds addr."""
        best = None
        for sym in self.symbols:
            if sym.type in ('Function', 'Object') and sym.size and \
                    sym.value <= addr < sym.value + sym.size:
                if not best or sym.value > best.value:
                    best = sym
        return best

    def symbolize(self, addr):
        names = sorted(self.names_at(addr))
        if names:
            return names[0]
        sym = self.containing_symbol(addr)
        if sym:
            return f'{sym.name}+{addr - sym.value:#x}'
        return hx(addr)

    def roles(self, addr):
        """What an address stands for in this image, for comparing images
        whose layouts differ: start(.data), end(.bss), lma(.data),
        end(ram), main, msg+0x6, ..."""
        r = set()
        if addr == 0:
            r.add('0')
        for s in self.alloc_sections():
            if not s.size:
                continue
            if addr == s.addr:
                r.add(f'start({s.name})')
            if addr == s.end:
                r.add(f'end({s.name})')
            if s.lma != s.addr:
                if addr == s.lma:
                    r.add(f'lma({s.name})')
                if addr == s.lma + s.size:
                    r.add(f'lma_end({s.name})')
        for name, origin, length, _ in self.regions:
            if addr == origin:
                r.add(f'origin({name})')
            if addr == origin + length:
                r.add(f'end({name})')
        for name in self.names_at(addr):
            sym = self.sym.get(name)
            if sym and (sym.type in ('Function', 'Object') or
                        self.is_code_label(sym)):
                r.add(name)
        if not r:
            sym = self.containing_symbol(addr)
            if sym:
                r.add(f'{sym.name}+{addr - sym.value:#x}')
        return r

    def is_code_label(self, sym):
        """An assembler label in code, such as an interrupt handler written
        without .type and .size."""
        s = self.by_name.get(sym.section)
        return bool(s and s.exec)

    def disassembly(self):
        if self._disasm is None:
            self._disasm = disassemble(self)
        return self._disasm

    def functions(self):
        """disassembly() without the padding after each sized function (the
        se_illegal that ld.lld fills VLE alignment gaps with, say)."""
        if self._funcs is None:
            ends = {(s.name, s.value): s.value + s.size for s in self.symbols
                    if s.type == 'Function' and s.size}
            self._funcs = {}
            for f, insns in self.disassembly().items():
                end = ends.get((f, insns[0].addr)) if insns else None
                self._funcs[f] = [i for i in insns
                                  if end is None or i.addr < end]
        return self._funcs

    def code(self):
        """Every instruction in address order, across labels."""
        if self._code is None:
            self._code = sorted((i for insns in self.disassembly().values()
                                 for i in insns), key=lambda i: i.addr)
        return self._code


# ---------------------------------------------------------------------------
# Disassembly (llvm-objdump)
# ---------------------------------------------------------------------------

class Insn:
    __slots__ = ('addr', 'size', 'raw', 'mnemonic', 'operands', 'target',
                 'ref', 'func', 'section')

    def text(self):
        return f'{self.mnemonic} {self.operands}'.strip()


FUNC_RE = re.compile(r'^([0-9a-f]+) <(.*)>:$')
SECT_RE = re.compile(r'^Disassembly of section (.*):$')
INSN_RE = re.compile(r'^\s*([0-9a-f]+):\s((?:[0-9a-f]{2} )+)\s*(.*)$')
TARGET_RE = re.compile(r'0x([0-9a-f]+) <[^>]*>')
REF_RE = re.compile(r'#\s*0x([0-9a-f]+)')


def disassemble(image):
    """Returns {function: [Insn]} for every executable section."""
    tools = image.tools
    opts = [f'--mcpu={tools.mcpu}'] if tools.mcpu else []
    opts += [f'--mattr={tools.mattr}'] if tools.mattr else []
    out = tools.run('llvm-objdump', '-d', '--no-print-imm-hex', *opts,
                    image.path)
    funcs = defaultdict(list)
    section = func = None
    for line in out.splitlines():
        m = SECT_RE.match(line)
        if m:
            section, func = m.group(1), None
            continue
        m = FUNC_RE.match(line)
        if m:
            func = m.group(2)
            continue
        m = INSN_RE.match(line)
        if not m or func is None:
            continue
        i = Insn()
        i.addr = int(m.group(1), 16)
        i.raw = m.group(2).replace(' ', '')
        i.size = len(i.raw) // 2
        text = m.group(3).strip()
        code, _, comment = text.partition('#')
        parts = code.split(None, 1)
        i.mnemonic = parts[0] if parts else '<unknown>'
        i.operands = parts[1].strip() if len(parts) > 1 else ''
        if text.startswith('<unknown>'):
            i.mnemonic, i.operands = '<unknown>', ''
        t = TARGET_RE.search(i.operands)
        i.target = int(t.group(1), 16) if t else None
        r = REF_RE.search('#' + comment) if comment else None
        i.ref = int(r.group(1), 16) if r else None
        i.func = func
        i.section = section
        funcs[func].append(i)
    return funcs


def split_operands(ops):
    return [o.strip() for o in ops.split(',')] if ops else []


def structural_key(insn):
    """The instruction with branch targets, high halves and resolved
    address operands replaced by placeholders."""
    ops = insn.operands
    if insn.target is not None:
        ops = TARGET_RE.sub('<T>', ops)
    elif insn.mnemonic in HIGH_HALF:
        parts = split_operands(ops)
        ops = ', '.join(parts[:-1] + ['<HI>'])
    elif insn.ref is not None:
        if '(' in ops:
            ops = re.sub(r'-?\d+(\(\d+\))$', r'<A>\1', ops)
        else:
            parts = split_operands(ops)
            ops = ', '.join(parts[:-1] + ['<A>'])
    return f'{insn.mnemonic} {ops}'.strip()


def same_place(a_img, a, b_img, b):
    """Whether address a in a_img and b in b_img stand for the same thing."""
    if a_img.names_at(a) & b_img.names_at(b):
        return True
    ra, rb = a_img.roles(a), b_img.roles(b)
    if ra & rb:
        return True
    return a == b and not ra and not rb


# ---------------------------------------------------------------------------
# Linker maps (GNU ld -Map, ld.lld -Map)
# ---------------------------------------------------------------------------

class MapFile:
    def __init__(self, path):
        self.path = path
        self.kind = None
        self.regions = []      # (name, origin, length, attrs)
        self.outputs = {}      # name -> (vma, lma, size)
        self.inputs = []       # (output, input section, file, vma, size)
        self.symbols = {}      # name -> value (symbols in input sections)
        with open(path, errors='replace') as f:
            lines = f.read().splitlines()
        head = next((l for l in lines if l.strip()), '')
        if re.match(r'\s*VMA\s+LMA\s+Size\s+Align\s+Out\s+In\s+Symbol', head):
            self.kind = 'lld'
            self._parse_lld(lines[1:])
        else:
            self.kind = 'gnu'
            self._parse_gnu(lines)

    def _parse_lld(self, lines):
        row = re.compile(r'^\s*([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+'
                         r'(\d+) (.*)$')
        out = None
        for line in lines:
            m = row.match(line)
            if not m:
                continue
            vma, lma, size = (int(m.group(i), 16) for i in (1, 2, 3))
            rest = m.group(5)
            depth = len(rest) - len(rest.lstrip(' '))
            text = rest.strip()
            if depth == 0:
                if '=' in text:
                    continue
                out = text
                self.outputs[out] = (vma, lma, size)
            elif depth == 8:
                if '=' in text or out is None:
                    continue
                mm = re.match(r'(.*):\((.*)\)$', text)
                if mm:
                    self.inputs.append((out, mm.group(2), mm.group(1), vma,
                                        size))
            elif depth >= 16 and '=' not in text:
                self.symbols[text] = vma

    def _parse_gnu(self, lines):
        region = re.compile(r'^(\S+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s*(\S*)$')
        out_re = re.compile(r'^(\S+)?\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)'
                            r'(?:\s+load address 0x([0-9a-f]+))?\s*$')
        in_re = re.compile(r'^ (\S+)?\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(.+)$')
        sym_re = re.compile(r'^\s{16}0x([0-9a-f]+)\s+(\S.*)$')
        mode = None
        pending = None
        out = None
        for line in lines:
            if line.startswith('Memory Configuration'):
                mode = 'mem'
                continue
            if line.startswith('Linker script and memory map'):
                mode = 'map'
                continue
            if line.startswith('Discarded input sections'):
                mode = 'discard'
                continue
            if mode == 'mem':
                m = region.match(line)
                if m and m.group(1) not in ('Name', '*default*'):
                    self.regions.append((m.group(1), int(m.group(2), 16),
                                         int(m.group(3), 16), m.group(4)))
                continue
            if mode != 'map' or not line.strip():
                continue
            if line.startswith(('LOAD ', 'OUTPUT(', 'START GROUP',
                                'END GROUP')):
                continue
            # A long section name sits alone on its line; its numbers follow.
            if pending is not None:
                line = pending + line
                pending = None
            if re.match(r'^ ?\S+$', line) and not line.lstrip().startswith(
                    ('*', '0x')):
                pending = line
                continue
            if not line.startswith(' '):
                m = out_re.match(line)
                if m:
                    out = m.group(1)
                    vma, size = int(m.group(2), 16), int(m.group(3), 16)
                    lma = int(m.group(4), 16) if m.group(4) else vma
                    self.outputs[out] = (vma, lma, size)
                continue
            m = sym_re.match(line)
            if m:
                text = m.group(2).strip()
                name = text.split('=')[0].strip()
                name = re.sub(r'^PROVIDE \(', '', name).strip()
                if name and name != '.' and re.match(r'^[\w.$]+$', name):
                    self.symbols[name] = int(m.group(1), 16)
                continue
            m = in_re.match(line)
            if m and out and not line.startswith(' *'):
                self.inputs.append((out, m.group(1), m.group(4).strip(),
                                    int(m.group(2), 16), int(m.group(3), 16)))


def object_key(path):
    """A file name that GCC and clang builds of one project share."""
    base = os.path.basename(path.split('(')[0])
    member = re.search(r'\((.*)\)$', path)
    if member:
        base = f'{base}({member.group(1)})'
    base = re.sub(r'-[0-9a-f]{6}(\.o\b)', r'\1', base)  # clang temp files
    if re.match(r'^cc[A-Za-z0-9]{6}\.o$', base):         # GCC temp files
        return '<temporary>'
    return base


# ---------------------------------------------------------------------------
# Memory images (ELF load image, Intel HEX, S-record)
# ---------------------------------------------------------------------------

class MemImage:
    def __init__(self):
        self.chunks = []  # (addr, bytes)
        self.start = None

    def add(self, addr, data):
        if data:
            self.chunks.append((addr, bytes(data)))

    def runs(self):
        """Merged (addr, bytearray) runs, and the overlapping ranges."""
        runs, overlaps = [], []
        for addr, data in sorted(self.chunks):
            if runs and addr <= runs[-1][0] + len(runs[-1][1]):
                base, buf = runs[-1]
                end = base + len(buf)
                if addr < end:
                    overlaps.append((addr, min(end, addr + len(data))))
                    buf[addr - base:addr - base + len(data)] = data
                else:
                    buf.extend(data)
            else:
                runs.append((addr, bytearray(data)))
        return runs, overlaps

    def ranges(self):
        return [(a, a + len(b)) for a, b in self.runs()[0]]

    def size(self):
        return sum(len(b) for _, b in self.runs()[0])


def hex_bytes(text, n):
    try:
        return bytes.fromhex(text)
    except ValueError:
        raise ValueError(f'line {n}: not hexadecimal: {text[:40]}') from None


def read_hex(path):
    img = MemImage()
    with open(path) as f:
        lines = [l.strip() for l in f if l.strip()]
    if not lines:
        raise ValueError('empty file')
    if lines[0].startswith(':'):
        base = 0
        for n, line in enumerate(lines, 1):
            b = hex_bytes(line[1:], n)
            if len(b) < 5 or len(b) != b[0] + 5:
                raise ValueError(f'line {n}: bad record length')
            if sum(b) & 0xFF:
                raise ValueError(f'line {n}: bad checksum')
            count, addr, rtype, data = b[0], int.from_bytes(b[1:3], 'big'), \
                b[3], b[4:4 + b[0]]
            if rtype == 0:
                img.add(base + addr, data)
            elif rtype == 1:
                break
            elif rtype == 2:
                base = int.from_bytes(data, 'big') << 4
            elif rtype == 4:
                base = int.from_bytes(data, 'big') << 16
            elif rtype in (3, 5):
                img.start = int.from_bytes(data, 'big')
            else:
                raise ValueError(f'line {n}: unknown record type {rtype}')
        return img, 'Intel HEX'
    if lines[0].startswith('S'):
        alen = {'1': 2, '2': 3, '3': 4, '7': 4, '8': 3, '9': 2}
        for n, line in enumerate(lines, 1):
            t = line[1:2]
            b = hex_bytes(line[2:], n)
            if not b:
                raise ValueError(f'line {n}: empty record')
            if len(b) != b[0] + 1:
                raise ValueError(f'line {n}: bad record length')
            if (sum(b) & 0xFF) != 0xFF:
                raise ValueError(f'line {n}: bad checksum')
            if t in alen:
                k = alen[t]
                addr = int.from_bytes(b[1:1 + k], 'big')
                if t in '123':
                    img.add(addr, b[1 + k:-1])
                else:
                    img.start = addr
            elif t not in '0456':
                raise ValueError(f'line {n}: unknown record S{t}')
        return img, 'S-record'
    raise ValueError('neither Intel HEX nor S-record')


def elf_load_image(image):
    """The bytes a programmer writes: SHF_ALLOC, non-NOBITS sections at their
    load addresses."""
    img = MemImage()
    for s in image.alloc_sections():
        if s.size and not s.nobits:
            img.add(s.lma, image.data[s.offset:s.offset + s.size])
    return img


def compare_mem(expected, actual):
    """Byte ranges missing from actual, extra in actual, and different."""
    exp, act = expected.runs()[0], actual.runs()[0]

    def piece(runs, starts, lo, hi):
        i = bisect.bisect_right(starts, lo) - 1
        if i >= 0 and lo < runs[i][0] + len(runs[i][1]):
            base, buf = runs[i]
            return buf[lo - base:hi - base]
        return None

    def add(out, lo, hi):
        if out and out[-1][1] == lo:
            out[-1] = (out[-1][0], hi)
        else:
            out.append((lo, hi))

    es, acs = [a for a, _ in exp], [a for a, _ in act]
    points = sorted({p for a, b in exp + act for p in (a, a + len(b))})
    missing, extra, diff = [], [], []
    for lo, hi in zip(points, points[1:]):
        e, a = piece(exp, es, lo, hi), piece(act, acs, lo, hi)
        if e is not None and a is None:
            add(missing, lo, hi)
        elif a is not None and e is None:
            add(extra, lo, hi)
        elif e is not None and e != a:
            for k, (x, y) in enumerate(zip(e, a)):
                if x != y:
                    add(diff, lo + k, lo + k + 1)
    return missing, extra, diff


# ---------------------------------------------------------------------------
# Memory regions
# ---------------------------------------------------------------------------

def parse_region(text, kind):
    m = re.match(r'^(?:(\w+)=)?(0x[0-9a-fA-F]+|\d+):(0x[0-9a-fA-F]+|\d+)'
                 r'([KkMm]?)$', text)
    if not m:
        raise argparse.ArgumentTypeError(
            f'{text}: expected [NAME=]START:SIZE, e.g. 0x00FC0000:256K')
    size = int(m.group(3), 0) * {'': 1, 'k': 1024, 'm': 1 << 20}[
        m.group(4).lower()]
    return (m.group(1) or kind, int(m.group(2), 0), size, kind)


def in_regions(regions, start, end):
    """Whether start..end lies in the union of the regions. Adjacent regions
    count as one: an RCHW region followed by a reset vector region holds the
    8 bytes that cross from one to the other."""
    pos = start
    for lo, hi in sorted((o, o + l) for _, o, l, _ in regions):
        if lo <= pos < hi:
            pos = hi
    return pos >= end


def classify_regions(regions):
    """Flash and RAM regions from --flash/--ram or GNU map attributes."""
    flash, ram = [], []
    for r in regions:
        name, _, _, attrs = r
        if attrs in ('flash', 'ram'):
            (flash if attrs == 'flash' else ram).append(r)
        elif 'w' in attrs.lower():
            ram.append(r)
        elif attrs:
            flash.append(r)
        elif re.search(r'flash|rom', name, re.IGNORECASE):
            flash.append(r)
        elif re.search(r'ram', name, re.IGNORECASE):
            ram.append(r)
    return flash, ram


# ---------------------------------------------------------------------------
# smoke
# ---------------------------------------------------------------------------

def find_boot_header(image, spec):
    if spec:
        if spec.startswith('0x') or spec.isdigit():
            return int(spec, 0), spec
        if spec in image.by_name:
            return image.by_name[spec].addr, spec
        if spec in image.sym:
            return image.sym[spec].value, spec
        return None, spec
    for name in BOOT_SECTIONS:
        s = image.by_name.get(name)
        if s and s.alloc and s.size:
            return s.addr, name
    for name in BOOT_SYMBOLS:
        if name in image.sym:
            return image.sym[name].value, name
    return None, None


STOP = {'e_b', 'se_b', 'b', 'ba', 'e_bl', 'se_bl', 'bl', 'bla', 'se_blr',
        'blr', 'se_bctr', 'bctr', 'se_blrl', 'blrl', 'se_bctrl', 'bctrl',
        'se_rfi', 'rfi', 'se_illegal'}


UNCONDITIONAL = {'e_b', 'se_b', 'b', 'ba'}


def startup_path(image):
    """The instructions the entry runs before its first call: from the entry
    in address order, across the labels of the startup code (sram_loop,
    bss_Init_end, ...) and through forward unconditional branches, up to the
    first call, return or backward branch. Returns (path, the instruction
    that ended it or None)."""
    code = image.code()
    addrs = [i.addr for i in code]
    k = bisect.bisect_left(addrs, image.entry)
    path, seen = [], set()
    while k < len(code) and addrs[k] not in seen:
        i = code[k]
        seen.add(i.addr)
        if i.mnemonic in UNCONDITIONAL and i.target is not None and \
                i.target > i.addr:
            k = bisect.bisect_left(addrs, i.target)
            if k == len(code) or addrs[k] != i.target:
                return path, i
            continue
        if i.mnemonic in STOP:
            return path, i
        path.append(i)
        k += 1
        if k < len(code) and (code[k].section != i.section or
                              addrs[k] != i.addr + i.size):
            break
    return path, None


def startup_registers(image):
    """{register: (value, label)} for the registers the startup path sets
    to an address, from the addresses llvm-objdump prints after the low
    halves, and the instruction that ended the path."""
    path, stop = startup_path(image)
    regs = {}
    for i in path:
        ops = split_operands(i.operands)
        if i.mnemonic in LOW_HALF and i.ref is not None and ops:
            try:
                regs[int(ops[0])] = (i.ref, i.func)
            except ValueError:
                pass
    return regs, stop


def entry_function(image):
    for func, insns in image.disassembly().items():
        if insns and insns[0].addr <= image.entry <= insns[-1].addr:
            return func
    return None


def check_header(image, r):
    c = 'elf-header'
    if image.elfclass != 1 or not image.big_endian or image.machine != 'EM_PPC':
        r.error(c, f'{image.machine}, class {image.elfclass}, '
                   f'{"big" if image.big_endian else "little"}-endian: not a '
                   '32-bit big-endian PowerPC ELF')
    else:
        r.ok(c, '32-bit big-endian EM_PPC')
    if not image.etype.startswith('Executable'):
        r.error(c, f'type is {image.etype}, not an executable')
    if not image.eflags & EF_PPC_EMB:
        r.note(c, 'e_flags lacks EF_PPC_EMB (0x80000000), which PPCEABI '
                  'p. 10 asks of EABI objects; flashing does not use it')


def check_entry(image, r):
    c = 'entry'
    s = image.section_at(image.entry)
    if not s or not s.exec:
        r.error(c, f'entry {hx(image.entry)} is not in an executable section')
        return
    align = 2 if s.vle else 4
    if image.entry % align:
        r.error(c, f'entry {hx(image.entry)} is not {align}-byte aligned '
                   f'({"VLE" if s.vle else "Book E"} section {s.name})')
    seg = image.segment_of(s)
    if not seg or not seg.flags & PF_X:
        r.error(c, f'entry section {s.name} is not in an executable PT_LOAD')
    r.ok(c, f'entry {hx(image.entry)} <{image.symbolize(image.entry)}> in '
            f'{s.name} ({"VLE" if s.vle else "Book E"})')


def check_segments(image, r):
    c = 'segments'
    if not image.loads:
        r.error(c, 'no PT_LOAD segments')
        return
    for s in image.alloc_sections():
        if s.size and not image.segment_of(s):
            r.error(c, f'{s.name} ({hx(s.addr)}, {s.size:#x} bytes) is in no '
                       'PT_LOAD segment')
    spans = sorted((p.paddr, p.paddr + p.filesz, p.index)
                   for p in image.loads if p.filesz)
    for (a0, a1, i), (b0, b1, j) in zip(spans, spans[1:]):
        if b0 < a1:
            r.error(c, f'load addresses of segments {i} and {j} overlap at '
                       f'{hx(b0)}-{hx(min(a1, b1))}')
    # VLEPIM 2.2.2: PF_PPC_VLE marks segments of VLE code, and a PF_PPC_VLE
    # segment holding a section without SHF_PPC_VLE is an error.
    c = 'vle-segments'
    bad = 0
    for p in image.loads:
        secs = image.sections_in(p)
        vle = [s.name for s in secs if s.vle]
        other = [s.name for s in secs if not s.vle]
        if p.flags & PF_PPC_VLE and other:
            bad += 1
            r.warning(c, f'segment {p.index} ({hx(p.vaddr)}) has PF_PPC_VLE '
                         f'but holds {", ".join(other)} without SHF_PPC_VLE, '
                         'which VLEPIM 2.2.2 calls an error; the hex is not '
                         'affected')
        if vle and not p.flags & PF_PPC_VLE:
            bad += 1
            r.warning(c, f'segment {p.index} ({hx(p.vaddr)}) holds VLE code '
                         f'({", ".join(vle)}) without PF_PPC_VLE; a loader '
                         'that reads only program headers treats it as Book '
                         'E [VLEPIM 2.2.2]')
        if any(s.vle for s in secs) and any(s.exec and not s.vle
                                             for s in secs):
            bad += 1
            r.error(c, f'segment {p.index} mixes VLE and Book E code')
    if not bad:
        r.ok(c, 'PF_PPC_VLE is set exactly on the VLE segments' if any(
            s.vle for s in image.alloc_sections()) else
            'no VLE code and no PF_PPC_VLE segment')


def check_regions(image, flash, ram, r):
    c = 'memory'
    if not flash and not ram:
        r.note(c, 'no memory regions: pass --flash/--ram or a GNU ld map')
        return
    load = elf_load_image(image)
    for a, b in load.ranges():
        if flash and not in_regions(flash, a, b):
            r.error(c, f'load image {hx(a)}-{hx(b)} is outside flash '
                       f'({", ".join(n for n, *_ in flash)})')
    for s in image.alloc_sections():
        if not s.size:
            continue
        if (s.write or s.nobits) and ram and not in_regions(ram, s.addr,
                                                            s.end):
            if s.name in WRITABLE_TABLES and not s.nobits and flash and \
                    in_regions(flash, s.addr, s.end):
                r.note(c, f'{s.name} ({hx(s.addr)}-{hx(s.end)}) is writable '
                          'but in flash: its input sections (GCC\'s crtbegin '
                          'and crtend, for one) are writable for dynamic '
                          'linking, and a static image only reads it')
            else:
                r.error(c, f'{s.name} ({hx(s.addr)}-{hx(s.end)}) is writable '
                           'but outside RAM')
        if not s.write and not s.nobits and flash and not in_regions(
                flash, s.lma, s.lma + s.size):
            r.error(c, f'{s.name} ({hx(s.lma)}) is read-only but outside '
                       'flash')
    for regions, is_flash in ((flash, True), (ram, False)):
        for name, origin, length, _ in regions:
            used = sum(s.size for s in image.alloc_sections()
                       if s.size and (not s.nobits if is_flash else
                                      s.write or s.nobits) and
                       origin <= (s.lma if is_flash else s.addr)
                       < origin + length)
            r.note(c, f'{name}: {hx(origin)}-{hx(origin + length)}, {used} of '
                      f'{length} bytes used')


def check_copy_down(image, r):
    c = 'copy-down'
    for s in image.alloc_sections():
        if not s.size or s.nobits or s.lma == s.addr:
            continue
        msg = (f'{s.name} runs at {hx(s.addr)} and loads from {hx(s.lma)} '
               f'({s.size} bytes)')
        if s.align > 1 and s.lma % s.align:
            r.warning(c, msg + f': the load address is not {s.align}-byte '
                               'aligned like the section, so a word-by-word '
                               'copy reads unaligned words from flash')
        else:
            r.ok(c, msg)


def check_boot(image, args, r):
    c = 'boot-header'
    addr, name = find_boot_header(image, args.boot_header)
    if addr is None:
        if args.boot_header:
            r.error(c, f'{args.boot_header}: not found')
        else:
            r.note(c, 'no boot header (.rchw, __rchw, ...): pass '
                      '--boot-header to check one')
        return
    if args.boot_profile == 'none':
        return
    head = image.read(addr, 2)
    vec = image.word(addr + args.reset_vector_offset)
    if head is None or vec is None:
        r.error(c, f'{name} at {hx(addr)} has no file contents')
        return
    if head[1] != 0x5A:
        r.error(c, f'{name} at {hx(addr)}: BOOT_ID byte is {head[1]:#04x}, '
                   'not 0x5a; the boot assist module will not boot from it')
    else:
        r.ok(c, f'{name} at {hx(addr)}: BOOT_ID 0x5a')
    s = image.section_at(vec)
    where = f'reset vector {hx(vec)} <{image.symbolize(vec)}>'
    if not s or not s.exec:
        r.error(c, f'{where} is not in an executable section')
        return
    if vec != image.entry:
        r.warning(c, f'{where} is not the ELF entry {hx(image.entry)}; a '
                     'debugger starts at the entry, the device at the vector')
    if args.boot_profile == 'mpc55xx':
        vle_bit = bool(head[0] & 0x01)
        if vle_bit != s.vle:
            r.error(c, f'RCHW VLE bit is {int(vle_bit)} but the {where} is in '
                       f'{"a VLE" if s.vle else "a Book E"} section ({s.name})')
        else:
            r.ok(c, f'RCHW {head.hex()}: VLE bit {int(vle_bit)} matches '
                    f'{s.name}; {where}')
    else:
        r.ok(c, f'{where} in {s.name}')


def check_startup_registers(image, ram, r):
    c = 'startup-regs'
    func = entry_function(image)
    if not func:
        r.warning(c, 'cannot disassemble the entry function')
        return
    regs, stop = startup_registers(image)
    sp, sp_where = regs.get(1, (None, None))
    if sp is None:
        at = (f' ({hx(stop.addr)} <{stop.func}>: {stop.text()})'
              if stop else '')
        r.warning(c, f'{func} does not set r1 before its first call{at}')
    else:
        msg = f'r1 = {hx(sp)} <{image.symbolize(sp)}> (set in {sp_where})'
        errors = r.counts['error']
        if sp % 8:
            r.error(c, msg + ': the EABI stack is 8-byte aligned '
                             '[PPCEABI p. 6]')
        if ram and not any(o < sp <= o + l for _, o, l, _ in ram):
            r.error(c, msg + ': not in RAM')
        s = image.section_at(sp - 1) if sp else None
        if s and not s.write:
            r.error(c, msg + f': below it is read-only {s.name}')
        if r.counts['error'] == errors:
            r.ok(c, msg)
    for reg, (base, secs, cite) in SMALL_DATA.items():
        present = [image.by_name[n] for n in secs
                   if n in image.by_name and image.by_name[n].size]
        sym = image.sym.get(base)
        uses = base_register_uses(image, reg)
        val, where = regs.get(reg, (None, func))
        if val is None:
            # The startup may leave it to a callee, as GCC's __eabi does.
            setters = register_setters(image, reg)
            if sym:
                setters.sort(key=lambda fv: fv[1] != sym.value)
            if setters:
                where, val = setters[0]
        if val is None:
            if uses:
                r.error(c, f'nothing sets r{reg}, but {len(uses)} '
                           f'instruction(s) address data through it, first '
                           f'{hx(uses[0].addr)} <{uses[0].func}>: '
                           f'{uses[0].text()}')
            elif present:
                r.note(c, f'nothing sets r{reg}; no instruction addresses '
                          f'{", ".join(s.name for s in present)} through it')
            continue
        msg = f'r{reg} = {hx(val)} (set in {where})'
        if sym and sym.value != val:
            r.error(c, f'{msg}, but {base} = {hx(sym.value)}')
            continue
        if present:
            lo = min(s.addr for s in present)
            hi = max(s.end for s in present)
            if lo < val - 0x8000 or hi > val + 0x8000:
                r.error(c, f'{msg} ({base}): {hx(lo)}-{hx(hi)} is not within '
                           f'a signed 16-bit offset [{cite}]')
            else:
                r.ok(c, f'{msg} ({base}) covers '
                        f'{", ".join(s.name for s in present)}')
        elif val == 0:
            r.note(c, f'{msg} ({base}): no {"/".join(secs)} output section, '
                      f'so the linker set it to 0 [{cite}]')
        else:
            r.ok(c, f'{msg} ({base}); no {"/".join(secs)} output section')


def register_setters(image, reg):
    """(function, value) for each low half that completes an address in reg,
    such as e_add16i r13, r13, _SDA_BASE_@l."""
    out = []
    for func, insns in image.disassembly().items():
        for i in insns:
            ops = split_operands(i.operands)
            if i.mnemonic in LOW_HALF and i.ref is not None and ops and \
                    ops[0] == str(reg):
                out.append((func, i.ref))
    return out


def base_register_uses(image, reg):
    """Instructions that address data relative to reg: d(reg) operands and
    e_add16i/addi rD, reg, d (the R_PPC_VLE_SDA21 and R_PPC_EMB_SDA21
    forms), other than the ones that set reg."""
    out = []
    r = str(reg)
    for insns in image.disassembly().values():
        for i in insns:
            ops = split_operands(i.operands)
            if any(o.endswith(f'({r})') for o in ops) or (
                    i.mnemonic in ('e_add16i', 'addi') and len(ops) == 3 and
                    ops[1] == r and ops[0] != r):
                out.append(i)
    return out


def mcpu_hint(tools):
    if tools.mcpu:
        return f' for --mcpu={tools.mcpu}'
    return ('; without --mcpu, core-specific instructions (e_lmv*/e_stmv*, '
            'dnh, SPE, EFPU2) do not decode: pass the core, e.g. '
            '--mcpu=e200z4251n3')


def check_decode(image, r):
    c = 'decode'
    unknown, padding = [], []
    count = 0
    funcs = [sym for sym in image.symbols if sym.type == 'Function' and
             sym.size]
    sized = {f.name for f in funcs}
    for label, insns in image.disassembly().items():
        last = max((k for k, i in enumerate(insns)
                    if i.mnemonic != '<unknown>'), default=-1)
        for k, i in enumerate(insns):
            count += 1
            if i.mnemonic != '<unknown>':
                continue
            # Bytes after the end of a sized function are padding. Under an
            # assembler label without a size (an interrupt prologue, say),
            # only the words after its last instruction are.
            inside = any(f.value <= i.addr < f.value + f.size for f in funcs)
            if not inside and label not in sized:
                inside = k < last
            (unknown if inside or not funcs else padding).append(i)
    for s in image.alloc_sections():
        if s.exec and s.size and (s.addr % (2 if s.vle else 4) or
                                  s.size % (2 if s.vle else 4)):
            r.error(c, f'{s.name} ({"VLE" if s.vle else "Book E"}) has '
                       f'address {hx(s.addr)} and size {s.size:#x}, not '
                       f'{2 if s.vle else 4}-byte multiples')
    if unknown:
        where = ', '.join(f'{hx(i.addr)} <{i.func}>: {i.raw}'
                          for i in unknown[:5])
        r.error(c, f'{len(unknown)} of {count} instruction words inside '
                   f'functions do not decode: {where}' +
                   mcpu_hint(image.tools))
    if padding:
        fills = Counter(i.raw[:4] for i in padding)
        where = ', '.join(f'{hx(i.addr)} <{i.func}>' for i in padding[:3])
        r.warning('padding', f'{len(padding)} gap(s) between functions hold '
                             f'bytes that are not instructions (first '
                             f'halfwords {", ".join(fills)}), e.g. {where}; '
                             'in VLE code se_illegal (0x0000) is the padding '
                             'that raises a program interrupt [VLEPEM ch. 3, '
                             'se_illegal]' if any(image.section_at(i.addr).vle
                                               for i in padding
                                               if image.section_at(i.addr))
                   else f'{len(padding)} gap(s) between functions hold bytes '
                        f'that are not instructions, e.g. {where}')
    if not unknown and not padding:
        r.ok(c, f'all {count} instructions decode')
    elif not unknown:
        r.ok(c, f'all {count - len(padding)} instructions inside functions '
                'decode')


def check_map(image, mp, r):
    c = 'map'
    bad = 0
    for name, (vma, lma, size) in mp.outputs.items():
        s = image.by_name.get(name)
        if not s or not s.alloc:
            continue
        if size and (s.addr, s.size) != (vma, size):
            bad += 1
            r.error(c, f'{name}: map says {hx(vma)} size {size:#x}, ELF '
                       f'{hx(s.addr)} size {s.size:#x}')
        elif size and lma != s.lma and not s.nobits:
            bad += 1
            r.error(c, f'{name}: map load address {hx(lma)}, ELF {hx(s.lma)}')
    for s in image.alloc_sections():
        if s.size and s.name not in mp.outputs:
            bad += 1
            r.warning(c, f'{s.name} is in the ELF but not in the map')
    for name, value in mp.symbols.items():
        sym = image.elf_sym.get(name)
        if sym and name in image.unique and sym.value != value:
            bad += 1
            r.error(c, f'symbol {name}: map {hx(value)}, ELF {hx(sym.value)}')
    if not bad:
        r.ok(c, f'{mp.kind} map agrees with the ELF ({len(mp.outputs)} '
                f'output sections, {len(mp.symbols)} symbols)')


def check_hex(image, args, flash, r):
    for path in args.hex or [None]:
        check_hex_file(image, args, path, flash, r)


def check_hex_file(image, args, path, flash, r):
    c = 'hex'
    tmp = None
    if not path:
        tmp = tempfile.mkdtemp(prefix='e200-image-check-')
        path = os.path.join(tmp, 'image.' + args.hex_format)
        image.tools.run('llvm-objcopy', '-O', args.hex_format, image.path,
                        path)
        if args.write_hex:
            shutil.copyfile(path, args.write_hex)
    try:
        mem, kind = read_hex(path)
    except (ValueError, OSError) as e:
        r.error(c, f'{path}: {e}')
        return
    finally:
        if tmp:
            shutil.rmtree(tmp, ignore_errors=True)
    src = path if not tmp else f'llvm-objcopy -O {args.hex_format}'
    _, overlaps = mem.runs()
    if overlaps:
        r.error(c, f'{src}: records overwrite each other at '
                   f'{ranges_text(overlaps)}')
    expected = elf_load_image(image)
    _, eoverlaps = expected.runs()
    if eoverlaps:
        r.error(c, f'sections overlap at load addresses '
                   f'{ranges_text(eoverlaps)}')
    missing, extra, diff = compare_mem(expected, mem)
    if missing:
        r.error(c, f'{src} lacks ELF bytes at {ranges_text(missing)}')
    if extra:
        r.error(c, f'{src} has bytes that are not in the ELF load image at '
                   f'{ranges_text(extra)}')
    if diff:
        r.error(c, f'{src} differs from the ELF at {ranges_text(diff)}')
    if flash:
        out = [(a, b) for a, b in mem.ranges()
               if not in_regions(flash, a, b)]
        if out:
            r.error(c, f'{src} writes outside flash at {ranges_text(out)}')
    if mem.start is not None and mem.start != image.entry:
        r.warning(c, f'{src} start address {hx(mem.start)} is not the entry '
                     f'{hx(image.entry)}')
    if not (missing or extra or diff):
        r.ok(c, f'{src} ({kind}) holds exactly the ELF load image: '
                f'{mem.size()} bytes at {ranges_text(mem.ranges())}')


def cmd_smoke(args, tools):
    r = Report(args.quiet)
    image = Image(args.elf, tools)
    mp = MapFile(args.map) if args.map else None
    regions = list(args.flash or []) + list(args.ram or [])
    image.regions = regions
    if mp:
        image.add_map(mp)
    flash, ram = classify_regions(image.regions)
    r.section(f'{image.label}: ELF')
    check_header(image, r)
    check_entry(image, r)
    check_segments(image, r)
    check_regions(image, flash, ram, r)
    check_copy_down(image, r)
    r.section(f'{image.label}: boot and startup')
    check_boot(image, args, r)
    check_startup_registers(image, ram, r)
    check_decode(image, r)
    if mp:
        r.section(f'{image.label}: map {os.path.basename(args.map)}')
        check_map(image, mp, r)
    r.section(f'{image.label}: hex')
    check_hex(image, args, flash, r)
    return r.summary(args.werror)


# ---------------------------------------------------------------------------
# startup
# ---------------------------------------------------------------------------

def startup_sections(img, mp, extra, objects):
    names = set(extra or [])
    s = img.section_at(img.entry)
    if s:
        names.add(s.name)
    addr, _ = find_boot_header(img, None)
    if addr is not None and img.section_at(addr):
        names.add(img.section_at(addr).name)
    for sec in img.alloc_sections():
        if sec.size and STARTUP_NAME.search(sec.name):
            names.add(sec.name)
    if mp and objects:
        for out, _, f, _, size in mp.inputs:
            if size and any(object_key(f) == o or os.path.basename(f) == o
                            for o in objects):
                names.add(out)
    return names


def cmd_startup(args, tools):
    r = Report(args.quiet)
    a = Image(args.gcc_elf, tools, args.labels[0])
    b = Image(args.llvm_elf, tools, args.labels[1])
    ma, mb = MapFile(args.gcc_map), MapFile(args.llvm_map)
    a.add_map(ma)
    b.add_map(mb)
    # ld.lld maps have no memory regions; the GNU ones describe the same
    # device.
    b.regions = b.regions or list(a.regions)
    a.regions = a.regions or list(b.regions)
    A, B = a.label, b.label

    r.section('entry')
    ea, eb = a.names_at(a.entry), b.names_at(b.entry)
    if ea & eb:
        r.ok('entry', f'both enter at {sorted(ea & eb)[0]} ({A} '
                      f'{hx(a.entry)}, {B} {hx(b.entry)})')
    else:
        r.error('entry', f'{A} enters at {a.symbolize(a.entry)}, {B} at '
                         f'{b.symbolize(b.entry)}')
    if a.eflags != b.eflags:
        r.warning('entry', f'e_flags differ: {A} {a.eflags:#x}, {B} '
                           f'{b.eflags:#x}')

    r.section('boot header')
    ba, na = find_boot_header(a, args.boot_header)
    bb, nb = find_boot_header(b, args.boot_header)
    if ba is None or bb is None:
        r.note('boot-header', f'boot header: {A} {na or "none"}, {B} '
                              f'{nb or "none"}')
    else:
        sa, sb = a.section_at(ba), b.section_at(bb)
        size = max(sa.end - ba if sa else 0, sb.end - bb if sb else 0, 8)
        ok = True
        for off in range(0, size, 4):
            wa, wb = a.word(ba + off), b.word(bb + off)
            if wa == wb:
                continue
            if wa is not None and wb is not None and same_place(a, wa, b, wb):
                both = (a.names_at(wa) & b.names_at(wb)) or \
                    (a.roles(wa) & b.roles(wb))
                r.ok('boot-header', f'+{off:#x}: {A} {hx(wa)}, {B} {hx(wb)}: '
                                    f'both {", ".join(sorted(both))}')
                continue
            ok = False
            r.error('boot-header',
                    f'+{off:#x}: {A} {hx(wa) if wa is not None else "-"}, '
                    f'{B} {hx(wb) if wb is not None else "-"}')
        if ok:
            r.ok('boot-header', f'{na} ({size} bytes) is the same')

    r.section('startup sections')
    names = sorted(startup_sections(a, ma, args.section, args.object) |
                   startup_sections(b, mb, args.section, args.object))
    for name in names:
        sa, sb = a.by_name.get(name), b.by_name.get(name)
        if not sa or not sb:
            r.error('sections', f'{name}: only in {A if sa else B}')
            continue
        line = (f'{name}: {A} {hx(sa.addr)} {sa.size:#x} {sa.flag_text()}, '
                f'{B} {hx(sb.addr)} {sb.size:#x} {sb.flag_text()}')
        if sa.flag_text() != sb.flag_text():
            r.error('sections', line + ': flags differ')
        elif sa.size != sb.size:
            r.warning('sections', line + ': sizes differ')
        elif (sa.addr, sa.lma) != (sb.addr, sb.lma):
            r.warning('sections', line + ': placed differently')
        else:
            r.ok('sections', line)

    r.section('startup code')
    funcs_a, funcs_b = a.functions(), b.functions()
    referenced = {}
    for func in sorted(set(funcs_a) & set(funcs_b)):
        ia, ib = funcs_a[func], funcs_b[func]
        if not ia or ia[0].section not in names:
            continue
        compare_function(func, a, ia, b, ib, r, referenced, args.show_diff)
    for func in sorted(set(funcs_a) ^ set(funcs_b)):
        f = funcs_a.get(func) or funcs_b.get(func)
        if f and f[0].section in names:
            r.error('code', f'{func}: only in {A if func in funcs_a else B}')

    r.section('symbols at the addresses the startup code uses')
    for name in sorted(referenced):
        va, vb = referenced[name]
        ra, rb = a.roles(va), b.roles(vb)
        if va == vb:
            r.ok('symbols', f'{name} = {hx(va)} in both')
        elif ra & rb:
            r.ok('symbols', f'{name}: {A} {hx(va)}, {B} {hx(vb)}, both '
                            f'{", ".join(sorted(ra & rb))}')
        else:
            why = ''
            for reg, (base, secs, cite) in SMALL_DATA.items():
                if name == base and 0 in (va, vb):
                    why = (f'; with no {"/".join(secs)} output section '
                           f'{base} is 0 [{cite}]. Small-data (SDA21) '
                           'relocations against data outside those sections '
                           f'do not link, so only code that reads {base} '
                           f'itself, such as a startup setting r{reg}, sees '
                           'the difference')
            da = ', '.join(sorted(ra)) or a.symbolize(va)
            db = ', '.join(sorted(rb)) or b.symbolize(vb)
            r.warning('symbols', f'{name}: {A} {hx(va)} ({da}), {B} {hx(vb)} '
                                 f'({db})' + why)

    r.section('map: input sections of the startup sections')
    for name in names:
        ia = Counter((object_key(f), sec, size) for out, sec, f, _, size
                     in ma.inputs if out == name and size)
        ib = Counter((object_key(f), sec, size) for out, sec, f, _, size
                     in mb.inputs if out == name and size)
        if any(o == '<temporary>' for o, _, _ in ia + ib):
            # A compiler driver's temporary object: match by section and size.
            ia = Counter((o if o != '<temporary>' else '?', s, n)
                         for o, s, n in ia.elements())
            ib = Counter((o if o != '<temporary>' else '?', s, n)
                         for o, s, n in ib.elements())
            if Counter((s, n) for _, s, n in ia.elements()) == \
                    Counter((s, n) for _, s, n in ib.elements()):
                r.ok('map', f'{name}: same input sections and sizes (object '
                            'names differ: one is a temporary file)')
                continue
        if ia == ib:
            r.ok('map', f'{name}: same inputs '
                        f'({", ".join(f"{o}({s})" for o, s, _ in ia)})')
            continue
        for key in sorted(set(ia) | set(ib)):
            if ia[key] != ib[key]:
                o, s, size = key
                r.warning('map', f'{name}: {o}({s}) {size:#x} bytes: {A} '
                                 f'{ia[key]}x, {B} {ib[key]}x')

    # What the copy-down and zeroing loops cover differs when one toolchain
    # links more data: GCC's crtbegin.o .bss and libgcc's __eabi .got2, say.
    r.section('map: input sections of the data the startup copies or clears')
    data = sorted({s.name for img in (a, b) for s in img.alloc_sections()
                   if s.size and (s.write or s.nobits) and
                   s.name not in WRITABLE_TABLES} - set(names))
    for name in data:
        oa, ob = Counter(), Counter()
        for mp, c in ((ma, oa), (mb, ob)):
            for out, _, f, _, size in mp.inputs:
                if out == name and size:
                    c[object_key(f)] += size
        if not oa and not ob:
            continue
        if oa == ob:
            r.ok('map', f'{name}: same inputs ({len(oa)} object(s), '
                        f'{sum(oa.values())} bytes)')
            continue
        parts = []
        for label, mine, other in ((A, oa, ob), (B, ob, oa)):
            only = [f'{o} {n:#x}' for o, n in sorted(mine.items())
                    if o not in other]
            if only:
                parts.append(f'only in {label}: {", ".join(only)}')
        sizes = [f'{o} {oa[o]:#x}/{ob[o]:#x}' for o in sorted(oa)
                 if o in ob and oa[o] != ob[o]]
        if sizes:
            parts.append(f'sizes {A}/{B}: {", ".join(sizes)}')
        r.note('map', f'{name}: {A} {sum(oa.values()):#x} bytes, {B} '
                      f'{sum(ob.values()):#x} bytes; ' + '; '.join(parts))
    for img, mp in ((a, ma), (b, mb)):
        check_map(img, mp, r)
    return r.summary(args.werror)


def uses_register(insn, reg):
    """Whether insn reads GPR reg (as an operand or a base register)."""
    ops = split_operands(insn.operands)
    return any(o == reg or o.endswith(f'({reg})') for o in ops)


def high_half_value(insn):
    try:
        return (int(split_operands(insn.operands)[-1], 0) << 16) & 0xFFFFFFFF
    except (ValueError, IndexError):
        return None


def addend(insn):
    """The constant an addi form adds to the address already in its
    register (rD = rA), or None."""
    ops = split_operands(insn.operands)
    try:
        if insn.mnemonic in ('se_addi', 'se_subi') and len(ops) == 2:
            v = int(ops[1], 0)
            return -v if insn.mnemonic == 'se_subi' else v
        if insn.mnemonic in ('e_addi', 'e_add16i', 'addi') and \
                len(ops) == 3 and ops[0] == ops[1]:
            return int(ops[2], 0)
    except ValueError:
        pass
    return None


def describe(img, addr):
    return ', '.join(sorted(img.roles(addr))) or img.symbolize(addr)


def compare_function(func, a, ia, b, ib, r, referenced, show_diff):
    """Compares one function of two images. Instructions must match after
    structural_key; their address operands must stand for the same symbol
    or role, and local branches must reach the same offset."""
    ka = [structural_key(i) for i in ia]
    kb = [structural_key(i) for i in ib]
    sm = difflib.SequenceMatcher(None, ka, kb, autojunk=False)
    problems = []
    symbolic = 0

    def note_refs(va, vb):
        for n in a.names_at(va) & b.names_at(vb):
            referenced[n] = (a.sym[n].value, b.sym[n].value)

    def local(insn, insns):
        return insns[0].addr <= insn.target <= insns[-1].addr

    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag != 'equal':
            problems.append((tag, ia[i1:i2], ib[j1:j2]))
            continue
        pairs = list(zip(ia[i1:i2], ib[j1:j2]))
        for n, (x, y) in enumerate(pairs):
            if x.raw == y.raw and x.ref == y.ref and x.target == y.target:
                if x.ref is not None:
                    note_refs(x.ref, y.ref)
                continue
            if x.mnemonic in HIGH_HALF:
                # Checked through the low half that completes it, or else by
                # the value of the high half itself.
                reg = split_operands(x.operands)[0]
                done = next(((p, q) for p, q in pairs[n + 1:n + 9]
                             if p.ref is not None and uses_register(p, reg)),
                            None)
                ha, hb = high_half_value(x), high_half_value(y)
                if done is None and not (ha is not None and hb is not None and
                                         same_place(a, ha, b, hb)):
                    problems.append(('high half', [x], [y]))
                continue
            if x.target is not None and y.target is not None:
                if local(x, ia) and local(y, ib) and \
                        x.target - ia[0].addr == y.target - ib[0].addr:
                    continue
                if same_place(a, x.target, b, y.target):
                    symbolic += 1
                    note_refs(x.target, y.target)
                    continue
                problems.append(('branch target', [x], [y]))
                continue
            if x.ref is not None and y.ref is not None:
                if same_place(a, x.ref, b, y.ref):
                    symbolic += 1
                    note_refs(x.ref, y.ref)
                    continue
                # An offset from an address already in the register, such as
                # e_subi r10, r10, 1 before a copy loop: compare what the
                # register held.
                da, db = addend(x), addend(y)
                if da is not None and da == db:
                    va = (x.ref - da) & 0xFFFFFFFF
                    vb = (y.ref - db) & 0xFFFFFFFF
                    if same_place(a, va, b, vb):
                        symbolic += 1
                        note_refs(va, vb)
                        continue
                problems.append(('address', [x], [y]))
                continue
            problems.append(('encoding', [x], [y]))
    if not problems:
        r.ok('code', f'{func}: {len(ia)} instruction(s) match'
                     + (f' ({symbolic} through symbols)' if symbolic else ''))
        return
    def show(img, insns, tag):
        return '; '.join(
            f'{hx(i.addr)} {i.text()}' +
            (f' = {hx(i.ref)} ({describe(img, i.ref)})'
             if tag == 'address' else '') for i in insns) or '-'

    for tag, xs, ys in problems[:8]:
        left, right = show(a, xs, tag), show(b, ys, tag)
        r.error('code', f'{func}: {tag}: {a.label} [{left}] vs {b.label} '
                        f'[{right}]')
    if len(problems) > 8:
        r.error('code', f'{func}: {len(problems) - 8} more differences')
    if show_diff:
        print('\n'.join(difflib.unified_diff(
            [i.text() for i in ia], [i.text() for i in ib],
            f'{a.label}:{func}', f'{b.label}:{func}', lineterm='')))


# ---------------------------------------------------------------------------
# opcodes
# ---------------------------------------------------------------------------

def is_vle_mnemonic(m):
    return m.startswith(('e_', 'se_'))


def code_stats(img):
    funcs = img.functions()
    vle_secs = {s.name for s in img.sections if s.vle}
    st = Counter()
    mn = Counter()
    st['padding'] = sum(i.size for i in img.code()) - sum(
        i.size for insns in funcs.values() for i in insns)
    for insns in funcs.values():
        for i in insns:
            mn[i.mnemonic] += 1
            st['insns'] += 1
            st['bytes'] += i.size
            if i.mnemonic == '<unknown>':
                st['unknown'] += 1
            elif i.section in vle_secs:
                st['vle16' if i.size == 2 else 'vle32'
                   if is_vle_mnemonic(i.mnemonic) else 'shared'] += 1
            else:
                st['booke'] += 1
    return st, mn, funcs


def cmd_opcodes(args, tools):
    r = Report(args.quiet)
    a = Image(args.a_elf, tools, args.labels[0])
    b = Image(args.b_elf, tools, args.labels[1])
    A, B = a.label, b.label
    sa, mna, fa = code_stats(a)
    sb, mnb, fb = code_stats(b)

    r.heading('totals')
    rows = [('instructions', 'insns'), ('code bytes', 'bytes'),
            ('16-bit VLE (se_)', 'vle16'), ('32-bit VLE (e_)', 'vle32'),
            ('Book E shared with VLE, in VLE sections', 'shared'),
            ('Book E, in Book E sections', 'booke'),
            ('undecodable words', 'unknown'),
            ('padding bytes after functions', 'padding')]
    w = max(len(t) for t, _ in rows)
    print(f'  {"":{w}}  {A:>10}  {B:>10}')
    for title, key in rows:
        print(f'  {title:{w}}  {sa[key]:>10}  {sb[key]:>10}')
    for img, st in ((a, sa), (b, sb)):
        if st['unknown']:
            r.warning('decode', f'{img.label}: {st["unknown"]} words do not '
                                'decode' + mcpu_hint(tools))

    r.heading('mnemonics')
    allm = sorted(set(mna) | set(mnb),
                  key=lambda m: (-abs(mna[m] - mnb[m]), m))
    print(f'  {"mnemonic":16}  {A:>8}  {B:>8}')
    for m in allm[:args.top]:
        if mna[m] != mnb[m] or not args.quiet:
            print(f'  {m:16}  {mna[m]:>8}  {mnb[m]:>8}')
    only_a = sorted(m for m in mna if m not in mnb)
    only_b = sorted(m for m in mnb if m not in mna)
    if only_a:
        r.note('mnemonics', f'only in {A}: {", ".join(only_a)}')
    if only_b:
        r.note('mnemonics', f'only in {B}: {", ".join(only_b)}')
    # 32-bit instructions with a 16-bit se_ form in the other image.
    for img, mn, other in ((a, mna, mnb), (b, mnb, mna)):
        pairs = []
        for m in sorted(mn):
            base = m[2:] if m.startswith('e_') else m
            if 'se_' + base in other and 'se_' + base not in mn:
                pairs.append(f'{m} ({mn[m]}x) / se_{base}')
        if pairs:
            r.note('mnemonics', f'{img.label} uses only the 32-bit form '
                                f'where the other also uses se_: '
                                f'{", ".join(pairs)}')

    r.heading('functions')
    common = sorted(set(fa) & set(fb))
    print(f'  {"function":24}  {A + " insns/bytes":>18}  '
          f'{B + " insns/bytes":>18}  same code')
    for f in common:
        if args.function and f not in args.function:
            continue
        xa, xb = fa[f], fb[f]
        same = [structural_key(i) for i in xa] == \
            [structural_key(i) for i in xb]
        print(f'  {f:24}  {len(xa):>8}/{sum(i.size for i in xa):<9}  '
              f'{len(xb):>8}/{sum(i.size for i in xb):<9}  '
              f'{"yes" if same else "no"}')
        if args.function and not same:
            print('\n'.join(difflib.unified_diff(
                [f'{i.text()}' for i in xa], [f'{i.text()}' for i in xb],
                f'{A}:{f}', f'{B}:{f}', lineterm='', n=3)))
    for label, only in ((A, sorted(set(fa) - set(fb))),
                        (B, sorted(set(fb) - set(fa)))):
        if only:
            more = f', ... ({len(only)} in all)' if len(only) > 12 else ''
            r.note('functions', f'only in {label}: {", ".join(only[:12])}'
                                + more)
    return r.summary(args.werror)


# ---------------------------------------------------------------------------
# registers
# ---------------------------------------------------------------------------

DEFINE_RE = re.compile(r'^\s*#\s*define\s+(\w+)\s+\(\s*\*\s*\(\s*volatile\s+'
                       r'(struct|union)\s+(\w+)\s*\*\s*\)\s*'
                       r'(0x[0-9A-Fa-f]+)[UuLl]*\s*\)')
TYPEDEF_RE = re.compile(r'^\s*typedef\s+(struct|union)\s+(\w+)\s*\{')
LAYOUT_RE = re.compile(r'^\s*(\d+)(:\d+-\d+)?\s*\|( +)(\S.*)$')
SIZEOF_RE = re.compile(r'\|\s*\[sizeof=(\d+)')


class RegisterMap:
    """The peripheral registers of a device header such as NXP's MPC5744P.h:
    the module instances from its '#define ADC_0 (*(volatile struct ADC_tag
    *) 0xFBE00000UL)' lines and the register offsets from clang's record
    layouts (-fdump-record-layouts-complete) for the PowerPC EABI."""

    def __init__(self, header, tools):
        insts = []
        self._typedefs = {}       # MSCR_tag -> union SIUL2_MSCR_union_tag
        depth, pending = 0, None
        with open(header, errors='replace') as f:
            for line in f:
                m = DEFINE_RE.match(line)
                if m:
                    insts.append((m.group(1), f'{m.group(2)} {m.group(3)}',
                                  int(m.group(4), 16)))
                m = TYPEDEF_RE.match(line)
                if m and not pending:
                    # Depth where it starts: the header may be inside an
                    # extern "C" { block.
                    pending = (f'{m.group(1)} {m.group(2)}', depth)
                depth += line.count('{') - line.count('}')
                m = re.match(r'^\s*}\s*(\w+)\s*;', line)
                if m and pending and depth == pending[1]:
                    self._typedefs[m.group(1)] = pending[0]
                    pending = None
        out = tools.run('clang', '--target=powerpc-unknown-eabi',
                        '-fsyntax-only', '-Xclang',
                        '-fdump-record-layouts-complete', '-I',
                        os.path.dirname(os.path.abspath(header)), '-x', 'c',
                        header)
        records = self._records = self._parse(out)
        self.modules = []    # (base, end, instance, [(offset, name, n, size)])
        for name, tag, base in insts:
            if tag in records:
                size, members = records[tag]
                self.modules.append((base, base + size, name, members))
        self.modules.sort()

    @staticmethod
    def _parse(text):
        """{'struct X_tag': (sizeof, [(offset, member, count, element
        size)])} for the members of each record; count is None for a member
        that is not an array."""
        records, cur, members = {}, None, []
        for line in text.splitlines():
            if 'Dumping AST Record Layout' in line:
                cur, members = None, []
                continue
            m = SIZEOF_RE.search(line)
            if m and cur:
                size = int(m.group(1))
                out = []
                for k, (off, name, count, etype) in enumerate(members):
                    end = members[k + 1][0] if k + 1 < len(members) else size
                    out.append((off, name, count,
                                (end - off) // (count or 1), etype))
                records[cur] = (size, out)
                cur = None
                continue
            m = LAYOUT_RE.match(line)
            if not m:
                continue
            off, bits, depth, rest = (int(m.group(1)), m.group(2),
                                      len(m.group(3)), m.group(4))
            if cur is None and depth == 1:
                cur = rest
            elif cur and depth == 3 and not bits:
                name = rest.split()[-1]
                etype = rest[:-len(name)].strip()
                dims = [int(n) for n in re.findall(r'\[(\d+)\]', etype)]
                etype = re.sub(r'\[\d+\]|\bvolatile\s+', '', etype).strip()
                count = None
                if dims:
                    count = 1
                    for n in dims:
                        count *= n
                members.append((off, name, count, etype))
        return records

    def lookup(self, addr):
        """(register, byte offset in it) for a peripheral address, such as
        ('SIUL2.MSCR[17]', 3), or None outside every module. Where modules
        overlap (MC_CGM and IRCOSC share 0xFFFB0000 on the MPC5744P), the one
        with a register there wins, then the smaller one."""
        best = None
        for base, end, inst, members in self.modules:
            if not base <= addr < end:
                continue
            hit, reserved = self._member(inst, members, addr - base)
            rank = (reserved, end - base)
            if best is None or rank < best[0]:
                best = (rank, hit)
        return best[1] if best else None

    def _member(self, prefix, members, off):
        """Names the member at off; descends into struct members (eDMA
        TCD[3] -> TCD[3].CITER) but not into the register unions."""
        for moff, name, count, size, etype in members:
            if size and moff <= off < moff + size * (count or 1):
                if 'reserved' in name.lower():
                    break
                n, within = divmod(off - moff, size)
                full = f'{prefix}.{name}' + (f'[{n}]' if count else '')
                rec = self._typedefs.get(etype, etype)
                sub = self._records.get(rec)
                if rec.startswith('struct ') and sub and sub[1]:
                    return self._member(full, sub[1], within)
                return (full, within), False
        return (f'{prefix}+{off:#x}', 0), True


# Loads and stores: base mnemonic (without e_/se_ and the u and x forms) ->
# bytes accessed.
LOADS = {'lbz': 1, 'lhz': 2, 'lha': 2, 'lwz': 4, 'lhbr': 2, 'lwbr': 4,
         'lbar': 1, 'lhar': 2, 'lwar': 4}
STORES = {'stb': 1, 'sth': 2, 'stw': 4, 'sthbr': 2, 'stwbr': 4, 'stbcx.': 1,
          'sthcx.': 2, 'stwcx.': 4}
MEM_RE = re.compile(r'^(-?\d+)\((\d+)\)$')
CALLS = {'e_bl', 'se_bl', 'bl', 'bla', 'bctrl', 'se_bctrl', 'blrl',
         'se_blrl', 'e_bcl'}
RETURNS = {'se_blr', 'blr', 'se_bctr', 'bctr', 'se_rfi', 'rfi', 'se_rfci',
           'rfci', 'se_rfdi', 'rfdi', 'rfmci', 'se_illegal'}
VOLATILE_GPRS = (0,) + tuple(range(3, 13))
# Instructions whose first operand is not a GPR they write.
NO_GPR_WRITE = re.compile(
    r'^(?:e_|se_)?(?:st|cmp|b|mt|tw|wrtee|isync|msync|mbar|sync|eieio|dcb|'
    r'icb|tlb|nop|rf|sc|dnh|btsti|ev(?:st|fscmp|fstst|cmp)|ef[sd](?:cmp|tst)|'
    r'wait|illegal)')


class Access:
    __slots__ = ('insn', 'addr', 'width', 'store')


def mem_access(insn):
    """(store?, bytes, update?, indexed?) of a load or store, or None."""
    m = insn.mnemonic
    b = m[2:] if m.startswith('e_') else m[3:] if m.startswith('se_') else m
    if b in STORES:
        return True, STORES[b], False, True
    idx = upd = False
    if b.endswith('x'):
        idx, b = True, b[:-1]
    if b.endswith('u'):
        upd, b = True, b[:-1]
    if b in LOADS:
        return False, LOADS[b], upd, idx
    if b in STORES:
        return True, STORES[b], upd, idx
    return None


def gpr(op):
    try:
        n = int(op)
    except ValueError:
        return None
    return n if 0 <= n < 32 else None


def imm(op):
    try:
        return int(op, 0)
    except ValueError:
        return None


def rotl32(v, n):
    v &= 0xFFFFFFFF
    return ((v << n) | (v >> (32 - n))) & 0xFFFFFFFF if n % 32 else v


def mask32(mb, me):
    m = 0
    i = mb
    while True:
        m |= 0x80000000 >> i
        if i == me:
            return m
        i = (i + 1) % 32


def add(a, b):
    """Sum of two abstract values: ints, ('sp', offset) or None."""
    if a is None or b is None:
        return None
    if isinstance(a, tuple) and isinstance(b, int):
        return ('sp', a[1] + b)
    if isinstance(b, tuple) and isinstance(a, int):
        return ('sp', b[1] + a)
    if isinstance(a, int) and isinstance(b, int):
        return (a + b) & 0xFFFFFFFF
    return None


def step(state, i):
    """Applies insn i to (GPR values, stack slot values). Returns the new
    state and the effective address and Access of a load or store."""
    regs, stack = dict(state[0]), dict(state[1])
    ops = split_operands(i.operands)
    m = i.mnemonic
    g = [gpr(o) for o in ops]
    v = [regs.get(n) if n is not None else None for n in g]
    k = [imm(o) for o in ops]
    acc = None

    def put(n, val):
        if n is not None:
            if val is None or (isinstance(val, int) and not
                               isinstance(val, bool)):
                val = None if val is None else val & 0xFFFFFFFF
            if val is None:
                regs.pop(n, None)
            else:
                regs[n] = val

    def known(x):
        return isinstance(x, int)

    ma = mem_access(i)
    if ma:
        store, width, upd, idx = ma
        ea = None
        if idx and len(ops) == 3:
            base = 0 if g[1] == 0 else v[1]
            ea = add(base, v[2])
        elif len(ops) == 2:
            mm = MEM_RE.match(ops[1])
            if mm:
                d, ra = int(mm.group(1)), int(mm.group(2))
                base = 0 if ra == 0 and not m.startswith('se_') and not upd \
                    else regs.get(ra)
                ea = add(base, d)
                if upd:
                    put(ra, ea)
        acc = Access()
        acc.insn, acc.addr, acc.width, acc.store = i, ea, width, store
        if isinstance(ea, tuple):
            if store:
                for off in range(ea[1] - 3, ea[1] + width):
                    stack.pop(off, None)
                if width == 4 and v[0] is not None:
                    stack[ea[1]] = v[0]
            else:
                put(g[0], stack.get(ea[1]) if width == 4 else None)
        elif not store:
            put(g[0], None)
        return (regs, stack), acc

    if m in CALLS:
        for n in VOLATILE_GPRS:
            regs.pop(n, None)
        return (regs, stack), None
    d = g[0] if g else None
    if m in ('e_lis', 'lis') and len(ops) == 2 and known(k[1]):
        put(d, k[1] << 16)
    elif m in ('e_li', 'se_li', 'li') and len(ops) == 2 and known(k[1]):
        put(d, k[1])
    elif m in ('se_mr', 'mr', 'se_mfar', 'se_mtar') and len(ops) == 2:
        put(d, v[1])
    elif m in ('e_or2i', 'e_or2is', 'e_and2i.', 'e_and2is.', 'e_add2i.',
               'e_add2is') and len(ops) == 2:
        x, c = v[0], k[1]
        if c is None:
            put(d, None)
        elif m.startswith('e_add2'):
            put(d, add(x, c << 16 if m == 'e_add2is' else c))
        elif not known(x):
            put(d, None)
        elif m.startswith('e_or2'):
            put(d, x | (c << 16 if m == 'e_or2is' else c))
        else:
            put(d, x & ((c << 16) if m == 'e_and2is.' else c))
    elif m in ('e_ori', 'ori', 'oris', 'e_xori', 'xori', 'e_andi', 'andi.')\
            and len(ops) == 3:
        x, c = v[1], k[2]
        if not known(x) or c is None:
            put(d, None)
        elif m in ('oris',):
            put(d, x | (c << 16))
        elif 'xor' in m:
            put(d, x ^ c)
        elif 'and' in m:
            put(d, x & c)
        else:
            put(d, x | c)
    elif m in ('e_add16i', 'addi', 'e_addi', 'addis', 'e_addic') and \
            len(ops) == 3 and k[2] is not None:
        base = 0 if m in ('addi', 'addis') and g[1] == 0 else v[1]
        put(d, add(base, k[2] << 16 if m == 'addis' else k[2]))
    elif m in ('se_addi', 'se_subi') and len(ops) == 2 and known(k[1]):
        put(d, add(v[0], -k[1] if m == 'se_subi' else k[1]))
    elif m in ('add', 'se_add') and len(ops) in (2, 3):
        put(d, add(v[-2], v[-1]) if len(ops) == 3 else add(v[0], v[1]))
    elif m in ('se_bgeni', 'se_bmaski', 'se_bseti', 'se_bclri') and \
            len(ops) == 2 and known(k[1]):
        bit = 0x80000000 >> k[1]
        if m == 'se_bgeni':
            put(d, bit)
        elif m == 'se_bmaski':
            put(d, (1 << k[1]) - 1 if k[1] else 0xFFFFFFFF)
        elif known(v[0]):
            put(d, v[0] | bit if m == 'se_bseti' else v[0] & ~bit)
        else:
            put(d, None)
    elif m in ('e_rlwinm', 'rlwinm') and len(ops) == 5 and known(v[1]):
        put(d, rotl32(v[1], k[2]) & mask32(k[3], k[4]))
    elif m in ('e_slwi', 'slwi', 'se_slwi') and len(ops) in (2, 3):
        x, n = (v[0], k[1]) if len(ops) == 2 else (v[1], k[2])
        put(d, (x << n) if known(x) and n is not None else None)
    elif m in ('e_srwi', 'srwi', 'se_srwi') and len(ops) in (2, 3):
        x, n = (v[0], k[1]) if len(ops) == 2 else (v[1], k[2])
        put(d, (x >> n) if known(x) and n is not None else None)
    elif m in ('e_lmw', 'lmw') and d is not None:
        for n in range(d, 32):
            regs.pop(n, None)
    elif m.startswith('e_lmv'):
        for n in VOLATILE_GPRS:
            regs.pop(n, None)
    elif m in ('e_stwu', 'stwu'):
        pass
    elif d is not None and not NO_GPR_WRITE.match(m):
        put(d, None)
    return (regs, stack), None


def meet(a, b):
    return ({n: x for n, x in a[0].items() if b[0].get(n) == x},
            {n: x for n, x in a[1].items() if b[1].get(n) == x})


def function_accesses(insns):
    """The loads and stores of one function, with the addresses that
    constant propagation over its branches finds (None when unknown,
    ('sp', offset) on the stack)."""
    if not insns:
        return []
    at = {i.addr: n for n, i in enumerate(insns)}
    state = [None] * len(insns)
    state[0] = ({1: ('sp', 0)}, {})
    work = [0]
    while work:
        n = work.pop()
        i = insns[n]
        out, _ = step(state[n], i)
        succ = []
        m = i.mnemonic
        if i.target is not None and m not in CALLS:
            if i.target in at:
                succ.append(at[i.target])
            if m not in UNCONDITIONAL:
                succ.append(n + 1)
        elif m not in RETURNS and m not in UNCONDITIONAL:
            succ.append(n + 1)
        for s in succ:
            if s >= len(insns):
                continue
            if state[s] is None:
                state[s] = out
                work.append(s)
            else:
                merged = meet(state[s], out)
                if merged != state[s]:
                    state[s] = merged
                    work.append(s)
    accs = []
    for n, i in enumerate(insns):
        if state[n] is not None:
            _, acc = step(state[n], i)
            if acc:
                accs.append(acc)
    return accs


class RegAccess:
    """A load or store of a peripheral register: the register (or the first
    and last of the ones a wide access spans), the byte offset in it, the
    registers it covers, bytes, read or write, the address and the
    instruction."""
    __slots__ = ('name', 'off', 'covered', 'width', 'store', 'addr', 'insn')

    def kind(self):
        return 'w' if self.store else 'r'


def register_accesses(img, regmap):
    """{function: [RegAccess]} for the loads and stores of device registers
    (constant addresses outside the image's sections), and {function:
    [Access]} for those whose address is not a constant."""
    found, unknown = defaultdict(list), defaultdict(list)
    for func, insns in img.functions().items():
        for a in function_accesses(insns):
            if a.addr is None:
                unknown[func].append(a)
                continue
            if not isinstance(a.addr, int) or img.section_at(a.addr):
                continue          # the stack, or the image's own data
            names = []
            for k in range(a.width):
                hit = regmap.lookup(a.addr + k) if regmap else None
                if hit and hit[0] not in names:
                    names.append(hit[0])
            if not names:
                names = [hx(a.addr)]     # in no module of the header
            first = regmap.lookup(a.addr) if regmap else None
            ra = RegAccess()
            ra.covered = names
            ra.name = names[0] if len(names) == 1 or not regmap else \
                f'{names[0]}..{names[-1].split(".", 1)[-1]}'
            ra.off = first[1] if first and len(names) == 1 else 0
            ra.width, ra.store, ra.addr, ra.insn = (a.width, a.store, a.addr,
                                                    a.insn)
            found[func].append(ra)
    return found, unknown


def access_text(kinds):
    """'writes 32 bits, reads 8 bits at +3 (2x)' for a Counter of
    (offset, bytes, 'r'|'w')."""
    parts = []
    for (off, width, d), n in sorted(kinds.items(),
                                     key=lambda kv: (kv[0][2], kv[0][:2])):
        parts.append(f'{"writes" if d == "w" else "reads"} {width * 8} bits'
                     + (f' at +{off}' if off else '') +
                     (f' ({n}x)' if n > 1 else ''))
    return ', '.join(parts)


def register_summary(found):
    """{register: Counter((offset, bytes, 'r'|'w'))} over all functions."""
    regs = defaultdict(Counter)
    for accs in found.values():
        for ra in accs:
            regs[ra.name][(ra.off, ra.width, ra.kind())] += 1
    return regs


def access_clusters(accs_a, accs_b, regmap):
    """Groups the accesses of one function in two images by overlapping
    bytes: [(name, Counter for a, Counter for b)], each Counter of
    (offset from the group's first byte, bytes, 'r'|'w')."""
    ivs = sorted([(ra.addr, ra.addr + ra.width, 0, ra) for ra in accs_a] +
                 [(ra.addr, ra.addr + ra.width, 1, ra) for ra in accs_b],
                 key=lambda t: (t[0], -t[1]))
    groups = []
    for lo, hi, side, ra in ivs:
        if groups and lo < groups[-1][1]:
            groups[-1][1] = max(groups[-1][1], hi)
            groups[-1][2].append((side, ra))
        else:
            groups.append([lo, hi, [(side, ra)]])
    out = []
    for lo, hi, items in groups:
        names = []
        for _, ra in sorted(items, key=lambda t: t[1].addr):
            for n in ra.covered:
                if n not in names:
                    names.append(n)
        name = names[0] if len(names) == 1 else \
            f'{names[0]}..{names[-1].split(".", 1)[-1]}'
        base = lo
        if len(names) == 1 and regmap:
            hit = regmap.lookup(lo)
            base = lo - (hit[1] if hit else 0)
        c = (Counter(), Counter())
        for side, ra in items:
            c[side][(ra.addr - base, ra.width, ra.kind())] += 1
        out.append((name, c[0], c[1]))
    return out


RULE_TOKEN = re.compile(r'^([rw]?)(\d+)(?:\+(\d+))?$')


def load_rules(path):
    """[(pattern, [(direction or None, bits, offset or None)], level,
    reference)] from a rules file (see mpc5744p_access_rules.tsv)."""
    rules = []
    with open(path) as f:
        for n, line in enumerate(f, 1):
            line = line.rstrip('\n')
            if not line.strip() or line.lstrip().startswith('#'):
                continue
            parts = line.split('\t')
            if len(parts) != 4 or parts[2] not in ('error', 'warning',
                                                   'note'):
                sys.exit(f'error: {path}:{n}: expected REGISTER, ALLOWED, '
                         'error|warning|note and REFERENCE separated by '
                         'tabs')
            toks = []
            for t in parts[1].split():
                m = RULE_TOKEN.match(t)
                if not m:
                    sys.exit(f'error: {path}:{n}: bad access {t!r}')
                toks.append((m.group(1) or None, int(m.group(2)),
                             int(m.group(3)) if m.group(3) else None))
            # fnmatch reads [...] as a character class; the names use it
            # for array indices.
            pat = re.sub(r'[][]', lambda c: f'[{c.group(0)}]', parts[0])
            rules.append((pat, toks, parts[2], parts[3], parts[0]))
    return rules


def check_rules(img, found, rules, r):
    """Reports the accesses of an image that a rule does not allow."""
    bad = defaultdict(lambda: (Counter(), set()))
    checked = 0
    for func, accs in found.items():
        for ra in accs:
            for n in ra.covered:
                for idx, (pat, toks, _, _, _) in enumerate(rules):
                    if not fnmatch.fnmatchcase(n, pat):
                        continue
                    checked += 1
                    ok = len(ra.covered) == 1 and any(
                        (d is None or d == ra.kind()) and bits == ra.width * 8
                        and (o is None or o == ra.off) for d, bits, o in toks)
                    if not ok:
                        kinds, funcs = bad[(n, idx)]
                        kinds[(ra.off if len(ra.covered) == 1 else 0,
                               ra.width, ra.kind())] += 1
                        funcs.add(func)
                    break
    for (n, idx), (kinds, funcs) in sorted(bad.items()):
        _, _, level, ref, _ = rules[idx]
        {'error': r.error, 'warning': r.warning, 'note': r.note}[level](
            'rules', f'{img.label}: {n}: {access_text(kinds)} in '
                     f'{", ".join(sorted(funcs))}; {ref}')
    if checked and not bad:
        r.ok('rules', f'{img.label}: the {checked} access(es) that rules '
                      'cover are allowed')


def cmd_registers(args, tools):
    r = Report(args.quiet)
    regmap = RegisterMap(args.header, tools) if args.header else None
    rules = load_rules(args.rules) if args.rules else []
    imgs = [Image(p, tools, label) for p, label in
            zip(args.elfs, args.labels)]
    data = []
    for img in imgs:
        found, unknown = register_accesses(img, regmap)
        data.append((img, found, unknown))
        regs = register_summary(found)
        covered = {n for accs in found.values() for ra in accs
                   for n in ra.covered}
        modules = sorted({re.split(r'[.+]', n)[0] for n in covered})
        r.heading(f'{img.label}: {len(covered)} registers in {len(modules)} '
                  f'modules')
        if args.list:
            for reg in sorted(regs):
                print(f'  {reg:32} {access_text(regs[reg])}')
        else:
            for mod in modules:
                names = sorted(n for n in covered
                               if re.split(r'[.+]', n)[0] == mod)
                text = ', '.join(n.split('.', 1)[-1] for n in names)
                print(f'  {mod:12} {len(names):3}  {text[:96]}' +
                      ('...' if len(text) > 96 else ''))
        if args.rules:
            check_rules(img, found, rules, r)
        nunk = sum(len(a) for a in unknown.values())
        if nunk:
            funcs = sorted(unknown, key=lambda f: -len(unknown[f]))
            r.note('unresolved', f'{img.label}: {nunk} load(s)/store(s) '
                                 'through addresses that are not constants '
                                 f'(pointers), in {", ".join(funcs[:8])}'
                                 + (', ...' if len(funcs) > 8 else ''))
    if len(data) == 2:
        (a, fa, ua), (b, fb, ub) = data
        A, B = a.label, b.label
        everywhere = [{n for accs in found.values() for ra in accs
                       for n in ra.covered} for found in (fa, fb)]
        r.section('register accesses by function')
        for func in sorted(set(fa) | set(fb)):
            if args.function and func not in args.function:
                continue
            if func not in a.functions() or func not in b.functions():
                # Inlined in the other image, or only one image has it.
                side = 0 if func in a.functions() else 1
                only, other = (A, B) if side == 0 else (B, A)
                regs = sorted({n for ra in (fa, fb)[side].get(func, [])
                               for n in ra.covered})
                missing = [n for n in regs if n not in everywhere[1 - side]]
                if missing:
                    r.error('registers', f'{func} (only in {only}) accesses '
                                         f'{", ".join(missing)}, which '
                                         f'{other} never accesses')
                if len(missing) < len(regs):
                    r.note('registers', f'{func} (only in {only}) accesses '
                                        f'{", ".join(n for n in regs if n not in missing)}'
                                        f', which {other} accesses elsewhere')
                continue
            bad = n = 0
            for name, ka, kb in access_clusters(fa.get(func, []),
                                                fb.get(func, []), regmap):
                n += 1
                if ka == kb:
                    continue
                bad += 1
                if not ka or not kb:
                    r.error('registers', f'{func}: {name}: {A if ka else B} '
                                         f'{access_text(ka or kb)}; '
                                         f'{B if ka else A} does not access '
                                         'it')
                elif set(ka) != set(kb):
                    r.warning('registers', f'{func}: {name}: {A} '
                                           f'{access_text(ka)}; {B} '
                                           f'{access_text(kb)}')
                else:
                    r.note('registers', f'{func}: {name}: {A} '
                                        f'{access_text(ka)}; {B} '
                                        f'{access_text(kb)}')
            if n and not bad:
                total = len(fa.get(func, []))
                r.ok('registers', f'{func}: {total} access(es) to {n} '
                                  'register(s) match')
    if args.json:
        out = {'example': args.name or os.path.splitext(
                   os.path.basename(args.elfs[0]))[0],
               'images': {}, 'counts': dict(r.counts)}
        for img, found, unknown in data:
            regs = defaultdict(set)
            for accs in found.values():
                for ra in accs:
                    for n in ra.covered:
                        regs[n].add(ra.kind())
            out['images'][img.label] = {
                'registers': {n: ''.join(sorted(k)) for n, k in regs.items()},
                'unresolved': sum(len(x) for x in unknown.values())}
        with open(args.json, 'w') as f:
            json.dump(out, f, indent=1, sort_keys=True)
    return r.summary(args.werror)


def cmd_coverage(args, tools):
    """Sums up the registers JSON files of many examples."""
    r = Report(args.quiet)
    runs = []
    for path in args.json:
        with open(path) as f:
            runs.append(json.load(f))
    labels = sorted({lab for run in runs for lab in run['images']})
    by_reg = defaultdict(lambda: defaultdict(set))   # reg -> label -> examples
    for run in runs:
        for lab, img in run['images'].items():
            for reg in img['registers']:
                by_reg[reg][lab].add(run['example'])
    modules = defaultdict(set)
    for reg in by_reg:
        modules['(no module)' if reg.startswith('0x') else
                re.split(r'[.+]', reg)[0]].add(reg)
    r.heading(f'{len(runs)} examples: {len(by_reg)} registers in '
              f'{len(modules)} modules (addresses outside every module of '
              'the header under "(no module)")')
    print(f'  {"module":14} {"registers":>9}  {"examples":>8}  registers')
    for mod in sorted(modules, key=lambda m: (-len(modules[m]), m)):
        regs = sorted(modules[mod])
        exs = set().union(*(e for reg in regs for e in by_reg[reg].values()))
        text = ', '.join(n.split('.', 1)[-1] for n in regs)
        print(f'  {mod:14} {len(regs):>9}  {len(exs):>8}  {text[:70]}' +
              ('...' if len(text) > 70 else ''))
    for lab in labels:
        only = sorted(reg for reg, seen in by_reg.items()
                      if set(seen) == {lab})
        if only and len(labels) > 1:
            r.warning('coverage', f'only {lab} images access '
                                  f'{len(only)} register(s): '
                                  f'{", ".join(only[:12])}' +
                      (', ...' if len(only) > 12 else ''))
    r.heading('examples')
    print(f'  {"example":36} {"registers":>9}  {"errors":>6}  '
          f'{"warnings":>8}')
    for run in sorted(runs, key=lambda x: x['example'].lower()):
        n = max(len(img['registers']) for img in run['images'].values())
        c = run['counts']
        print(f'  {run["example"]:36} {n:>9}  {c.get("error", 0):>6}  '
              f'{c.get("warning", 0):>8}')
    return r.summary(args.werror)


# ---------------------------------------------------------------------------

def main():
    p = argparse.ArgumentParser(
        description=__doc__.split('\n\n')[0],
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog='See the module docstring (head of this file) for details.')
    p.add_argument('--llvm-bin', help='directory of llvm-readobj, '
                   'llvm-objdump and llvm-objcopy')
    p.add_argument('--mcpu', help='core for llvm-objdump, e.g. e200z4 '
                   '(default: only the instructions every core has)')
    p.add_argument('--mattr', help='features for llvm-objdump, e.g. +spe')
    p.add_argument('-q', '--quiet', action='store_true',
                   help='do not print passed checks')
    p.add_argument('--werror', action='store_true',
                   help='exit 1 on warnings too')
    sub = p.add_subparsers(dest='cmd', required=True)

    boot = argparse.ArgumentParser(add_help=False)
    boot.add_argument('--boot-header', metavar='SYM|SECTION|ADDR',
                      help='boot header location (default: .rchw, __rchw, '
                           '.boot_header, ...)')
    boot.add_argument('--boot-profile', choices=('mpc55xx', 'bootid', 'none'),
                      default='mpc55xx',
                      help='boot header layout (default: mpc55xx)')
    boot.add_argument('--reset-vector-offset', type=lambda x: int(x, 0),
                      default=4, help='reset vector offset in the boot '
                                      'header (default: 4)')

    s = sub.add_parser('smoke', parents=[boot],
                       help='pre-flash checks of one image')
    s.add_argument('elf')
    s.add_argument('--map', help='GNU ld or ld.lld map file')
    s.add_argument('--hex', action='append',
                   help='Intel HEX or S-record file to check (repeatable; '
                        'default: made with llvm-objcopy)')
    s.add_argument('--hex-format', choices=('ihex', 'srec'), default='ihex',
                   help='format to make without --hex (default: ihex)')
    s.add_argument('--write-hex', metavar='FILE',
                   help='keep the hex made without --hex')
    s.add_argument('--flash', action='append', metavar='[NAME=]START:SIZE',
                   type=lambda t: parse_region(t, 'flash'),
                   help='flash region (repeatable; default: from the map)')
    s.add_argument('--ram', action='append', metavar='[NAME=]START:SIZE',
                   type=lambda t: parse_region(t, 'ram'),
                   help='RAM region (repeatable; default: from the map)')

    s = sub.add_parser('startup', parents=[boot],
                       help='compare the startup of a GCC and an LLVM image')
    s.add_argument('gcc_elf')
    s.add_argument('gcc_map')
    s.add_argument('llvm_elf')
    s.add_argument('llvm_map')
    s.add_argument('--section', action='append',
                   help='also compare this output section')
    s.add_argument('--object', action='append',
                   help='also compare the output sections this object '
                        'contributes to (e.g. startup.o)')
    s.add_argument('--labels', default='gcc,llvm',
                   type=lambda t: t.split(','), help='names of the two images')
    s.add_argument('--show-diff', action='store_true',
                   help='print a diff of differing startup functions')

    s = sub.add_parser('opcodes', help='compare the instructions of two '
                                       'images')
    s.add_argument('a_elf')
    s.add_argument('b_elf')
    s.add_argument('--labels', default='gcc,llvm',
                   type=lambda t: t.split(','), help='names of the two images')
    s.add_argument('--function', action='append',
                   help='only this function, with a diff')
    s.add_argument('--top', type=int, default=40,
                   help='mnemonics to list (default: 40)')

    s = sub.add_parser('registers', help='list or compare the peripheral '
                                         'register accesses of images')
    s.add_argument('elfs', nargs='+', metavar='ELF',
                   help='one image to list, or a GCC and an LLVM image to '
                        'compare')
    s.add_argument('--header', help='device header with the module '
                                    'instances, e.g. MPC5744P.h')
    s.add_argument('--labels', default='gcc,llvm',
                   type=lambda t: t.split(','), help='names of the images')
    s.add_argument('--function', action='append',
                   help='only this function')
    s.add_argument('--list', action='store_true',
                   help='list every register with its accesses')
    s.add_argument('--json', metavar='FILE',
                   help='write the registers each image accesses')
    s.add_argument('--name', help='example name in --json (default: the '
                                  'first image file name)')
    s.add_argument('--rules', metavar='FILE',
                   help='access-size rules to check each access against, '
                        'e.g. mpc5744p_access_rules.tsv')

    s = sub.add_parser('coverage', help='sum up the registers --json files '
                                        'of many examples')
    s.add_argument('json', nargs='+', metavar='JSON')

    args = p.parse_args()
    tools = Tools(args.llvm_bin, args.mcpu, args.mattr)
    if args.cmd == 'registers':
        if len(args.elfs) > 2:
            p.error('registers takes one or two images')
        if len(args.elfs) == 1 and args.labels == ['gcc', 'llvm']:
            args.labels = [os.path.basename(args.elfs[0])]
    return {'smoke': cmd_smoke, 'startup': cmd_startup,
            'opcodes': cmd_opcodes,
            'registers': cmd_registers,
            'coverage': cmd_coverage}[args.cmd](args, tools)


if __name__ == '__main__':
    sys.exit(main())
