# LLVM for PowerPC e200 / VLE

This is a fork of [LLVM](https://github.com/llvm/llvm-project) that adds a
bare-metal toolchain for the NXP (Freescale) e200 cores: the PowerPC
Variable-Length Encoding (VLE), the SPE and SPE2 signal-processing units, the
embedded floating-point units and the PowerPC EABI. It builds clang, lld, the
LLVM binutils and the compiler-rt builtins, and nothing from GCC is needed to
assemble or link a program.

## Why this exists

The e200 cores are in a lot of automotive controllers (MPC55xx, MPC56xx,
MPC57xx), and software-in-the-loop and hardware-in-the-loop test rigs for
those controllers need a compiler that targets them. The freely available one
is NXP's `powerpc-eabivle` GCC, which is GCC 4.9 with binutils 2.28 and a
large patch set on top. It has not moved in years: no current C or C++
standard, and no upstream to send fixes to.

Mainline is not an alternative. VLE code generation was never accepted into
FSF GCC, and VLE support has not been accepted into mainline LLVM either, so
the only way to have it is to carry it out of tree. This fork does that, as a
linear stack of patches on top of upstream `main` that is rebased as upstream
moves.

## An AI-written fork

Every e200/VLE change in this repository was written by an AI assistant
(Claude, by Anthropic) under human direction. There is no hand-written
e200 code here. Each commit says so with an `Assisted-by:` trailer, as the
[LLVM AI tool policy](https://llvm.org/docs/AIToolPolicy.html) asks.

Because of that, the work is done clean-room from public documents:

- The manuals in [`reference/`](reference/) are the source for every
  encoding, operand range, relocation and per-core feature. Code comments,
  tests and commit messages cite the manual and the section or table they
  rest on.
- The NXP GNU tools are used as an oracle to compare output against, never
  as a source, and no committed test depends on them.
- The changes follow the LLVM coding standards and come with lit tests, the
  same as upstream patches would.

This is not an NXP or LLVM Foundation project, and the toolchain has had no
tool qualification (ISO 26262 or otherwise). It is meant for test benches
and development, not for building production ECU software.

## What is supported

| `-mcpu=` | Encodings | SPE and floating point | Notes |
| --- | --- | --- | --- |
| `e200z1` | Book E, VLE | none (soft float) | |
| `e200z3` | Book E, VLE | SPE, single-precision EFPU | |
| `e200z4` | Book E, VLE | SPE 1.1, EFPU2 | e200z446n3 |
| `e200z4251n3` | VLE only | scalar EFPU2, no SPE | MPC5744P; `-mcpu` implies `-mvle` |
| `e200z6` | Book E | SPE, single-precision EFPU | the e200z6 manual does not describe VLE |
| `e200z7` | Book E, VLE | SPE2, EFPU2 | e200z760n3; the e200z759n3 has SPE 1.1 only |

- Target triple `powerpc-unknown-eabi`; `-mvle` selects VLE code.
- Assembler, disassembler and code generation for VLE, including the 16-bit
  `se_` forms.
- VLE relocations, `SHF_PPC_VLE` sections and `.PPC.EMB.apuinfo` in lld.
- SPE and SPE2 intrinsics through `<spe.h>`.
- compiler-rt builtins for each core as multilib variants, picked from
  `-mcpu`, `-mvle` and the float ABI.

No C library is included. Put the headers and libraries of the one you use
(newlib, EWL, ...) in the matching directory under `lib/clang-runtimes`.

The plan, the status of each piece and the list of reference manuals are in
[`plans/ppc-vle-e200.md`](plans/ppc-vle-e200.md).

## Getting the toolchain

The `e200/VLE Debian package` workflow under Actions builds
`powerpc-vle-llvm.deb` when the toolchain changes. The package is statically
linked, installs to `/opt/e200-toolchain` and has no dependencies. To build it
locally (CMake 3.31 or newer, Ninja):

```bash
make deb
```

```bash
sudo dpkg -i powerpc-vle-llvm.deb
```

Then, for an MPC5744P:

```bash
/opt/e200-toolchain/bin/powerpc-unknown-eabi-clang -mcpu=e200z4251n3 -Os -c main.c
```

Every tool in `/opt/e200-toolchain/bin` has the `powerpc-unknown-eabi-` prefix
(`powerpc-unknown-eabi-ld.lld`, `powerpc-unknown-eabi-llvm-objdump`, ...), so
the directory can be added to `PATH` without hiding the LLVM tools of the
system.

For a development build, configure LLVM as usual with
`-DLLVM_ENABLE_PROJECTS="clang;lld" -DLLVM_TARGETS_TO_BUILD=PowerPC` and run
[`plans/tools/build_e200_runtimes.sh`](plans/tools/build_e200_runtimes.sh)
for the builtins.

## Layout

- `llvm/`, `clang/`, `lld/`, `compiler-rt/`: upstream LLVM plus the e200
  changes.
- `reference/`: the manuals the implementation is written from.
- `plans/`: the implementation plan, status notes and the scripts that
  generate tables and check images.
- `Makefile`: the Debian packaging.

`reference/`, `plans/` and the packaging are specific to this fork.

## Contributing

The fork has one developer and one board, a DEVKIT-MPC5744P, so the other
cores have never run on silicon. The most useful help is testing: build your
existing GCC, Diab or Green Hills code base with it, or run it on your own
e200 board, and report what happens. See [CONTRIBUTE.md](CONTRIBUTE.md).

## Upstream LLVM

Everything that is not about e200 is unchanged LLVM. See the
[Getting Started with LLVM](https://llvm.org/docs/GettingStarted.html) guide
for building it and [llvm.org](https://llvm.org/) for the project itself.
LLVM is under the
[Apache License v2.0 with LLVM Exceptions](LICENSE.TXT), and so is this fork.
