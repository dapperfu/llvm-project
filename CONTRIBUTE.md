# Contributing to the e200 / VLE fork

This file is about the e200/VLE work in this fork. For LLVM itself, see
[CONTRIBUTING.md](CONTRIBUTING.md) and send your patches upstream.

## Who is behind this

One person. The current developer is a stay-at-home dad and controls engineer,
working on this in spare hours, and the entire hardware lab is a single
[DEVKIT-MPC5744P](https://www.nxp.com/design/design-center/development-boards-and-designs/DEVKIT-MPC5744P),
a board that costs about $100.

That sets the limits of what has been tested:

- Only the MPC5744P (e200z4251n3, VLE only, scalar EFPU2) has run on silicon.
- Every other core in the README table (e200z1, z3, z4, z6, z7) was written
  from its manual and is checked by lit tests and against the NXP GNU tools,
  but has never executed on a real part.
- There is no licence here for Diab, Green Hills or any other commercial
  compiler, so nothing has been compared against them.
- The only code bases built with it are the DEVKIT examples and small tests.
  No production-sized ECU project has gone through it.

So the most useful thing you can give is not a patch. It is the hardware,
compilers and code that one person with one board does not have.

## The biggest contribution: build your existing code with it

If you have an e200 code base that builds today with GCC, Diab or Green Hills,
try building it with this toolchain and say what happened. That is worth more
than anything else on this page.

Things worth reporting, roughly in order of how much they help:

1. **It does not compile, assemble or link.** A missing option, pragma,
   attribute, intrinsic, assembler directive or mnemonic, a linker script
   construct lld rejects, a relocation it does not know.
2. **It builds but behaves differently.** Wrong results, a hang, an exception
   on the target. A reduced test case is ideal; the function and the
   disassembly from both compilers is still very useful.
3. **It links against objects or libraries from your other compiler and
   breaks.** Calling convention, struct layout, small data (`r2`/`r13`),
   SPE register saves, `.PPC.EMB.apuinfo`: any ABI mismatch.
4. **It works.** Say so, with the core, the options and roughly how much code.
   A working report for a core other than the MPC5744P is news.
5. **Code size and speed** next to your current compiler, with the options
   used on both sides.

Nobody expects you to share proprietary source. A reduced snippet, a
disassembly of one function, or just the error message and the command line is
enough to start from.

## Test on your own boards

If you have an e200 board, run something on it. Start-up code, an interrupt,
some floating point and a few SPE operations already cover a lot.

Parts other than the MPC5744P matter most, because that is where the manuals
in [`reference/`](reference/) have only been read, never exercised:

- MPC55xx and MPC56xx parts with e200z1, z3, z4 or z6 cores
- MPC57xx parts with e200z4 or z7 cores, especially anything with SPE or SPE2
- Parts that run Book E code rather than VLE, or mix the two
- Multi-core parts

A wrong encoding, a wrong operand range or a feature attributed to the wrong
core will pass every test in this repository if the manual was misread, since
the tests were written from the same reading. Only silicon, or a second
compiler built by someone else, catches that. If an instruction traps, decodes
differently in your debugger or produces the wrong result on your part, please
report it with the part number and the instruction bytes.

## How to report

Open an issue on this repository with:

- the MCU and core (`MPC5674F`, e200z7), and the board if it is a common one
- the full command line, including `-mcpu=`, `-mvle` and the float options
- the version: `clang --version`, or the commit the package was built from
- what you expected and what you got; `llvm-objdump -d` output next to your
  other compiler's disassembly is the fastest way to a fix
- which compiler you compared with, and its version

## Patches

Patches are welcome, with a few rules that come from how the fork is made:

- The e200 code is written clean-room from the public manuals in
  `reference/`. Do not port code from GCC, binutils or a vendor compiler, and
  do not paste their sources into an issue. Comparing against their *output*
  is fine and encouraged.
- Cite the manual and the section, table or page a change rests on, in the
  commit message and in the test. The short names are in the reference table
  of [`plans/ppc-vle-e200.md`](plans/ppc-vle-e200.md).
- Follow the LLVM coding standards and commit style, one logical change per
  commit, with a lit test. The patches are kept as a stack on top of upstream
  `main` and should read as upstream patches do.
- If an AI tool helped write the patch, say so with an `Assisted-by:` trailer,
  as the [LLVM AI tool policy](https://llvm.org/docs/AIToolPolicy.html) asks.

A missing manual is also a contribution. If you know of a public reference
manual for an e200 core or MPC5xxx part that is not in `reference/`, point to
it.

## What not to expect

This is a spare-time project. Reports get read, but there is no support
contract and no schedule. The toolchain has no tool qualification and is meant
for test benches and development, not for production ECU software.
