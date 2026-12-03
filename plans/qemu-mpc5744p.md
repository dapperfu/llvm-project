# QEMU emulator for the DEVKIT-MPC5744P (e200z4, VLE and Book E): implementation plan

QEMU checkout: `/projects/qemu` (same directory as `/tun/projects/qemu`),
`origin` = `github.com/dapperfu/qemu`, `master` @ fbb87b0d35 (QEMU 11.1.92).
Work branch (to create in Q0): `e200-vle-mpc5744p`.

Companion plan: `plans/ppc-vle-e200.md` (LLVM VLE/e200 toolchain). The
emulator runs what that toolchain builds, and the LLVM tools are its test
oracle.

## Goal

1. A QEMU machine `devkit-mpc5744p` that boots the unmodified flash image of
   an NXP DEVKIT-MPC5744P program (boot header, startup, interrupts,
   peripherals) and runs all 20 examples in
   `/tun/projects/DEVKIT-Makefile/Examples/MPC5744P`, built with LLVM or NXP
   GCC, with the behaviour the real board shows (UART text, LEDs, timers,
   CAN frames, ...).
2. The PowerPC VLE instruction set in QEMU's TCG translator, mixed freely with
   16- and 32-bit instructions, plus the e200z4 additions (`e_lmv*`/`e_stmv*`,
   `dnh`, `wait`, EFPU2).
3. Plain Book E (fixed-length 32-bit) code on the same machine, and Book E and
   VLE code mixed per page, through a second CPU model, `e200z446n3`, whose
   manual (`e200Z4.pdf`) documents both (D2).
4. A runner that lets LLVM tests (compiler-rt builtins, the test-suite, the
   DEVKIT board check) execute e200 code without the board.

## Ground rules

- **Fork only, never upstream.** QEMU's `docs/devel/code-provenance.rst`
  declines any contribution that includes or derives from AI-generated
  content, and the checkout's `AGENTS.md` allows agents only research,
  debugging and "local experiments not intended to be upstreamed". All of this
  work stays on the `e200-vle-mpc5744p` branch of the fork and is never posted
  to qemu-devel or offered as an upstream patch. Every new file says so in its
  header comment.
- **Clean room, as for the LLVM work.** Every instruction encoding, register
  layout, reset value and behaviour cites a document in `reference/` (manual
  plus section, table or figure, for example `MPC5744PRM 15.8.5.5` or
  `VLEPEM Table B-3`). Not read and not used: the `ppc-e200-vle` LLVM branch,
  any out-of-tree QEMU VLE patch, and GNU binutils/GDB/GCC sources
  (`ppc-opc.c` and the like).
- QEMU's own code may be read and reused, including the e200 family that
  upstream removed in 984432c505 ("target/ppc: Remove the unusable e200
  CPUs", Oct 2025).
- Oracles, used as tools and never copied: the LLVM branch's `llvm-mc`,
  `llvm-objdump` and `clang` (`build-e200`), the NXP GNU binaries under
  `S32DS/build_tools/powerpc-eabivle-4_9/bin` (GCC images for the board
  check only), and the real DEVKIT-MPC5744P board (`make flash`).
- Test images are built with the LLVM toolchain only (`plans/ppc-vle-e200.md`
  M6, no GCC dependency). GCC-built DEVKIT images are a comparison input, not
  a test dependency.
- New QEMU files carry an SPDX licence line matching their directory
  (`target/ppc`: LGPL-2.1-or-later; `hw/`: GPL-2.0-or-later) and follow
  `docs/devel/style.rst`.
- A device model that does not implement a register or bit says so at run
  time with `qemu_log_mask(LOG_UNIMP, ...)`; a guest access the manual forbids
  is `LOG_GUEST_ERROR` plus the hardware's response (D7).

## Reference map

Text extracts: `pdftotext -layout reference/X.pdf` into the scratchpad.
`reference/` exists in both checkouts (untracked).

| What | Where |
| --- | --- |
| MPC5744P memory map | MPC5744PRM Table 5-1 (overview), Table 5-4 (flash blocks, boot locations) |
| Core e200z4251n3 overview | MPC5744PRM 14.2-14.4 (VLE only, EFPU2, LSP, MPU, DMEM, caches) |
| Core SPRs | MPC5744PRM Table 7-2 (7.2.2) |
| Core interrupts, IVPR, offsets 0x00-0xB0 | MPC5744PRM 15.8.4, 15.8.5.1-15.8.5.13 |
| INTC software/hardware vector mode | MPC5744PRM 7.4.6.3, chapter 21 |
| Core MPU, `mpure`/`mpuwe`/`mpusync`, MAS0-3 | MPC5744PRM 15.9.1-15.9.10 |
| DMEM, end-to-end ECC | MPC5744PRM 15.10, 15.11 |
| Boot: RCHW, boot sector search | MPC5744PRM 56.4.5 (SSCM), Table 5-4 |
| Clocking, modes, reset | MPC5744PRM ch. 13, 25 (PLLDIG), 27 (MC_CGM), 28 (XOSC), 29 (IRCOSC), 54 (MC_RGM), 59 (MC_ME) |
| Peripherals | MPC5744PRM ch. 16-72 (table in "Peripheral coverage") |
| Register access-size rules | `plans/tools/mpc5744p_access_rules.tsv` (MPC5744PRM 16.2.x, 17.2, 18.5, 19.3.1, 20.2, 24.2, 30.2, 31.4, 42.3, 43.3) |
| e200z446n3 (Book E + VLE, MMU) | `e200Z4.pdf` (e200z4RM Rev. 0): 2.4.6 ESR[VLEMI]/ESR[MIF], ch. 10 MMU (10.6.7 TLB entry 0 at reset), MAS2[VLE], ch. 6 EFPU2/SPE, 3.11-3.15 e200 instructions |
| VLE instruction set | VLEPEM (ch. 3, App. A formats, Table B-3 by opcode), VLEPIM 2.2 (ELF flags), Power ISA 2.07B Book VLE |
| Book E MMU 2.06, MAS registers | EREFRM.pdf, PowerISA_V2.07B.pdf Book III-E |
| SPE / embedded FP | SPEPEM.pdf, e200z4RM ch. 6 |

## The hardware, from the manuals

- **Core.** The MPC5744P main core is an e200z4251n3; a second e200z424 core
  runs in lockstep as a checker and cannot execute code of its own
  (MPC5744PRM 14.4.11). The e200z4251n3 implements VLE only: "The base
  PowerISA 2.06 fixed-length 32-bit instruction set is not directly
  supported" (14.2). It has EFPU2 (single-precision float in GPRs, 14.4.4),
  the LSP SIMD APU (14.4.5), a 24-entry MPU (14.4.6, 15.9), 64 KB DMEM at
  0x50800000, 8 KB I-cache and 4 KB D-cache, and a performance monitor. SPE
  vector and double-precision instructions raise an illegal-instruction
  exception whatever MSR[SPV] says (15.8.2, MSR[SPV]).
- **No timebase.** Table 7-2 lists no TBL/TBU/DEC/DECAR/TCR/TSR, and 15.8.5
  has no decrementer, FIT or watchdog interrupt. Time comes from STM, PIT
  and SWT.
- **Interrupts.** No IVORs: each interrupt has a fixed offset after
  IVPR[0:23] (critical 0x00, machine check 0x10, DSI 0x20, ISI 0x30, external
  0x40, alignment 0x50, program 0x60, performance monitor 0x70, system call
  0x80, debug 0x90, EFP data 0xA0, EFP round 0xB0; 15.8.5.x). In INTC
  hardware vector mode the external-input vector is
  `IVPR[0:15] || (IVPR[16:29] | p_voffset[0:13]) || 0b00` (15.8.5.5) and the
  vector table must be 64 KB aligned (7.4.6.3.1). The DEVKIT examples use
  software vector mode: the handler reads `INTC_IACKR` (0xFC040020) and
  writes `INTC_EOIR` (0xFC040030) (`intc_sw_handlers.S`).
- **Memory map** (Table 5-1, 5-4). UTEST 0x00400000 (16 KB), data flash
  0x00800000 (96 KB), code flash 0x00F98000-0x011FFFFF (2 × 16 KB,
  6 × 64 KB, 8 × 256 KB), mirrors at 0x08A00000/0x09000000, SRAM 0x40000000
  (384 KB), DMEM 0x50800000 (64 KB), PBRIDGE_1 peripherals 0xF8000000-0xFBFFFFFF,
  PBRIDGE_0 peripherals 0xFC000000-0xFFFFBFFF, SSCM 0xFFFF8000, BAM
  0xFFFFC000.
- **Boot** (56.4.5). The SSCM searches eight boot locations, lowest first:
  0x00F98000, 0x00F9C000, 0x00FA0000, 0x00FB0000, 0x01000000, 0x01040000,
  0x01080000, 0x010C0000 (Table 5-4). A sector boots if its first halfword
  (RCHW) has BOOT_ID (bits 8-15) = 0x5A; bit 7 is the VLE flag, which a
  VLE-only device needs set. Execution starts at the address stored at
  offset 4. No valid sector means static mode (serial boot through the BAM).
  The DEVKIT linker script puts RCHW 0x015A0000 at 0x00FA0000 and the reset
  vector `_start` at 0x00FA0004 (`57xx_flash.ld`, `flashrchw.c`).
- **What the DEVKIT startup does** (`MPC5744P/Startup_Code/startup.S`):
  unlocks and disables SWT_0 (keys 0xC520/0xD928 at 0xFC050010, then
  `SWT_CR` = 0xFF00010A), flushes and enables the BTB (`BUCSR` = 0x201),
  zeroes GPRs and SPRs, initialises the SRAM and DMEM ECC with `e_stmw`
  loops, copies `.data`/`.sdata`, sets MSR[ME], invalidates and enables both
  L1 caches by polling `L1CSR0`/`L1CSR1` until the invalidate bit clears,
  clears `.bss`, sets r1/r2/r13 and calls `main`.
- **Board wiring** (from the examples). USB virtual COM port = LINFlexD_1 on
  PD9 (TX) / PD12 (RX): "LIN1 RX/TX (PD9/PD12) is hardwired to USB"
  (TSENS example). LINFlexD_0 on PB2/PB3 goes to the motherboard LIN PHY. RGB
  LED on PC11 (red), PC12, PC13, active low; SW1 on PF12, SW2 on PF13. XOSC
  is 40 MHz ("40 MHz XOSC selected as input of PLL0", `mode_entry.c`); the
  IRCOSC is 16 MHz. The SPI examples need jumpers from DSPI_1 to DSPI_2.

## Where QEMU stands (fbb87b0d35)

- No e200 CPU: removed by 984432c505; only the alias `e200` -> `e200z6`
  remains in `cpu-models.c` and points nowhere. `init_excp_e200` survives as
  `init_excp_e500`.
- No VLE anywhere. Leftovers: `ESR_VLEMI`/`ESR_MIF` (`cpu.h`), `MAS2_VLE`
  and `MAS4_VLED` (`cpu.h`, `mmu_helper.c`), and the note "XXX: beware: this
  is false if VLE is supported" on `env->nip = nip & ~3` in
  `tcg-excp_helper.c` (rfi).
- Translator: `ppc_tr_translate_insn` (`translate.c`) always fetches 32 bits,
  then tries `decode_insn32` (decodetree, `insn32.decode`), the legacy opcode
  tables (`decode_legacy`) and, for ISA 3.1 prefixes, `decode_insn64`. TB
  flags are `env->hflags` (`ppc_get_tb_cpu_state`, `helper_regs.c`); hflags
  bits 7, 11, 12, 21, 22 and 24 are unused.
- Reusable: Book E exception delivery (`powerpc_excp_booke`), the Book E
  2.06 MMU (`mmu-booke.c`, `POWERPC_MMU_BOOKE206`), Book E timers
  (`hw/ppc/ppc_booke.c`), SPE and embedded float (`translate/spe-impl.c.inc`),
  FlexCAN (`hw/net/can/flexcan.c`) with the `can-bus` backend, i.MX ENET
  (`hw/net/imx_fec.c`), the Clock framework (`hw/core/clock.c`), `ptimer`,
  `create_unimplemented_device`, and `ppc_cpu_do_transaction_failed`.
- Precedents: RISC-V's two decoders (`insn16.decode` with `--insnwidth=16`,
  `insn32.decode`) for mixed-length code; RX and LoongArch disassemblers
  generated from the translator's decodetree file (`target/rx/disas.c`);
  ARM's `CPUTLBEntryFull.extra.arm` page attributes
  (`include/hw/core/cpu.h`); ARM PMSA's sub-page MPU regions via
  `lg_page_size < TARGET_PAGE_BITS` (`target/arm/ptw.c`); MCU machines with
  qtests (`hw/arm/stm32l4x5_soc.c`, `tests/qtest/stm32l4x5_*`); the small
  PPE42 test machine (`hw/ppc/ppe42_machine.c`,
  `tests/functional/ppc/test_ppe42.py`).
- Disassembly of ppc goes through Capstone, which has no VLE.

## Architecture decisions

### D1. One softmmu target, fork branch

Only `ppc-softmmu` (32-bit). Build dir `/projects/qemu/build-e200`:
`../configure --target-list=ppc-softmmu --enable-debug-tcg` for development,
a second release build for test runs. Existing ppc tests (`make check-tcg`,
`check-functional-ppc`, the ppc qtests) must keep passing on the branch,
since the VLE work touches shared translator code.

### D2. Two e200z4 CPU models

| | `e200z4251n3` (the DEVKIT core) | `e200z446n3` |
| --- | --- | --- |
| Source | MPC5744PRM ch. 14, 15, Table 7-2 | e200z4RM Rev. 0 |
| Instruction set | VLE only | Book E and VLE, chosen per page by MAS2[VLE] |
| Memory | MPU, 24 regions, no translation | MMU, 16-entry TLB1 (Book E 2.06 MAS) |
| Vectors | IVPR + fixed offsets, INTC hardware vectoring | IVPR + IVOR0-15, 32-35 |
| Timers | none in the core | TB, DEC, FIT, watchdog |
| FP / SIMD | EFPU2, LSP (D10) | SPE 1.1, EFPU2 |
| Local memory | 64 KB DMEM | none |

`e200z4251n3` is the default for `devkit-mpc5744p`. `-cpu e200z446n3` runs
the same SoC with the core that executes plain Book E code; no such chip is
on the DEVKIT, and the machine says so in its help text. Both models live in
a new e200 family in `cpu_init.c`, starting from the removed
`init_proc_e200` (SPR registration, HID0/HID1, L1CSR0/1, BUCSR, cache line
size 32) and adding each core's SPR list from its manual. Unknown PVR/SVR
values come from the board (Open items).

### D3. VLE in the translator

- **Length.** A VLE instruction is 32 bits when OPCD bits 0:3 are 1, 3, 5
  or 7, and 16 bits otherwise: in VLEPEM Table B-3 every 16-bit opcode starts
  with hex 0, 2, 4, 6 or 8-E and every 32-bit one with 1, 3, 5 or 7.
- **Decoders.** `target/ppc/vle16.decode` (`--insnwidth=16`) and
  `target/ppc/vle32.decode`, with semantics in `translate/vle-impl.c.inc`.
  Formats and fields follow VLEPEM Appendix A (Table A-1); immediates follow
  VLEPEM Table 3-2 (SCI8, OIM5, SD4, LI20, ...). Where a VLE instruction
  re-encodes a Book E one, its `trans_` function calls the existing gen
  code, so semantics are shared.
- **Shared opcodes.** 32-bit instructions with primary opcode 31 or 4 keep
  their Book E encoding and meaning in VLE (VLEPEM 2.2, 2.6). They go to the
  existing `decode_insn32`/`decode_legacy`, gated by an allow-list built
  from VLEPEM Table 3-1 plus each core's additions (e200z4RM 3.11-3.15:
  `lbarx`/`lharx`/`stbcx.`/`sthcx.`, `dnh`, `e_lmv*`). Other Book E primary
  opcodes cannot reach the Book E decoders in VLE mode.
- **Fetch loop.** `ppc_tr_translate_insn` reads a halfword with
  `translator_lduw_end`, reads the second halfword for a 32-bit instruction,
  and advances `pc_next` by 2 or 4. `ctx->cia` stays the instruction address,
  so SRR0 and the existing exception helpers keep working.
- **Branches and returns.** Link = `cia + 2` or `cia + 4`. Branches through
  LR/CTR and every return from interrupt (`se_rfi`, `se_rfci`, `se_rfdi`,
  `se_rfmci`, and `rfi` and its siblings on a VLE core) keep address bit 30,
  masking `~1` rather than `~3` (VLEPEM 2.2.2.1); this fixes the "XXX" in
  `tcg-excp_helper.c`. Entering a non-VLE page at an odd halfword raises ISI
  with ESR[MIF] (e200z4RM 2.4.6.2).
- **Exceptions from VLE code** set ESR[VLEMI] for the interrupt types in
  e200z4RM Table 2-6 (2.4.6.1). A VLE page marked little-endian raises ISI
  (VLEPEM 2.2.2.1; e200z4RM interrupt table, ISI row). A 32-bit VLE
  instruction whose second half misses the ITLB raises an instruction TLB
  error with ESR[MIF] and SRR0 at the first half (e200z4RM 2.4.6.2).
- **Which mode a TB is in.**
  - VLE-only core: a new `HFLAGS_VLE` bit (one of the free hflags bits) set
    from the CPU class, so it is part of the TB flags.
  - MMU core: the fetch page's MAS2[VLE] is stored in `CPUTLBEntryFull`
    (a new `extra.ppc.vle`, next to `extra.arm`) when the TLB is filled, and
    the translator reads it with `probe_access_full(..., MMU_INST_FETCH,
    ...)` at the start of each TB. A PowerPC TB is keyed by virtual PC,
    physical page and flags (no `CF_PCREL`), so the only stale case is the
    same mapping changing its VLE bit; `tlbwe`, `tlbivax`, `tlbilx` and
    MMUCSR0 flash-invalidate call `tb_flush` when they can change the VLE bit
    of an executable mapping. Bare-metal code writes the TLB rarely; if an
    RTOS makes this costly, move to a VLE-map generation number in
    `cs_base`.
- **Disassembler.** `target/ppc/vle-disas.c` generated from the same
  `.decode` files with printing `trans_` functions (RX/LoongArch pattern),
  selected for VLE code so `-d in_asm` and the monitor's `x/i` show VLE
  mnemonics. Its output must match `llvm-objdump` (Testing T1).

### D4. Exceptions and interrupt inputs

- A new exception model `POWERPC_EXCP_E200` with two vector schemes: IVORs
  for `e200z446n3`, and IVPR plus a fixed offset for `e200z4251n3`
  (15.8.5.x). Both use the Book E save/restore pairs (SRR, CSRR, DSRR,
  MCSRR) and the MSR effects in each interrupt's table in 15.8.5.
- CPU inputs: external input from INTC_0, critical input, machine check
  (FCCU and bus errors), reset. For hardware vector mode the INTC registers
  a callback on the CPU that returns `p_voffset` and acknowledges the
  request when the core takes the external interrupt; the autovector input
  selects 0x40 instead.
- Bus errors: `ppc_cpu_do_transaction_failed` gets an e200 case that raises
  machine check with the MCSR bits of chapter 15. This is how a forbidden
  access width (D7) or an access to a protected register (REG_PROT, ch. 71)
  reaches the core.
- `wait` halts the CPU until an interrupt; `dnh`/`e_dnh`/`se_dnh` stop at
  the gdbstub when a debugger is attached and otherwise follow DBCR0[EDM]
  (e200z4RM 3.11.1).

### D5. MPU of the e200z4251n3

`POWERPC_MMU_E200_MPU`: 24 entries (6 instruction, 12 data, 6 shared),
MAS0-MAS3 as in 15.9.9-15.9.10, MPU0CSR0 enable and per-access-type bypass
(15.9.8), MMUCFG/MPU0CFG read-only values (15.9.6, 15.9.7). `mpure`,
`mpuwe` and `mpusync` are opcode-31 X-forms with bit 6 set and the
`tlbre`/`tlbwe`/`tlbsync` extended opcodes (15.9.3-15.9.5), so the decode
of those three checks bit 6. Addresses are not translated. A region that
does not cover the whole 4 KB page gets a TLB entry smaller than the page,
so every access to that page is checked (ARM PMSA precedent). Violations
raise ISI/DSI with the ESR bits of 15.8.5.3/15.8.5.4.

### D6. SoC, board and boot

- `hw/ppc/mpc5744p_soc.c` (`TYPE_MPC5744P_SOC`) owns the CPU, memories and
  peripherals; `hw/ppc/devkit_mpc5744p.c` is the board: 40 MHz XOSC,
  `serial0` = LINFlexD_1 (USB virtual COM port), `serial1` = LINFlexD_0, LED
  and button GPIOs, a `can-bus` for the three FlexCANs, SPI jumper wiring.
- Memory regions follow Table 5-1/5-4. Code flash, data flash and UTEST are
  ROM devices (`romd`) behind the C55FMC model, so normal reads are fast and
  program/erase goes through the controller. Mirrors are aliases. SRAM and
  DMEM are RAM. Every peripheral slot in Table 5-1 without a model is a
  named `create_unimplemented_device`.
- Boot. At reset the machine does what the SSCM does: scan the eight boot
  locations for BOOT_ID 0x5A, check the VLE flag against the core (warn when
  a VLE-only core gets a non-VLE sector), and start at the word at offset 4;
  no valid sector means static mode, which is reported and halts (BAM serial
  boot is not emulated). Images load with `-kernel x.elf`, `-device
  loader,...`, or a raw flash image with `-drive if=pflash`. On
  `e200z446n3`, where e200z4RM 10.6.7 gives only a 4 KB TLB entry 0 at
  reset, the boot also writes TLB1 entries for flash, SRAM, DMEM and the two
  peripheral windows, VLE as the RCHW says; with `-kernel`, each executable
  ELF segment's `PF_PPC_VLE` (VLEPIM 2.2.2) decides instead. This is an
  emulator convenience and is documented as such.
- Reset values come from the module chapters; SWT_0 runs from reset, as the
  startup expects.
- `test-device=on` (off by default) adds an emulator-only exit/console
  device in a reserved slot of Table 5-1: a write of an exit code ends QEMU
  with that status. It exists for LLVM test runners (Testing T6).

### D7. Peripheral fidelity

- **R (register file).** A data-driven device: table of registers with
  offset, width, reset value, writable mask, write-1-to-clear mask and
  allowed access sizes, generated from the RM register tables. Writes to
  bits with side effects that are not modelled log `LOG_UNIMP`. Used for
  configuration-only modules.
- **S (status-complete).** R plus the handshakes that software polls: mode
  transitions complete at once, PLL and oscillators report locked/stable,
  cache invalidate bits self-clear.
- **F (functional).** Real behaviour with timers, interrupts, DMA requests,
  chardevs, GPIO lines or `can-bus`.
- Access sizes follow `plans/tools/mpc5744p_access_rules.tsv` (and the
  per-register rules of 52.3.4.7 for LINFlexD BDRL/BDRM): a forbidden width
  is a transfer error (D4), as on the chip; `-global
  mpc5744p-soc.strict-access=off` turns it into a log line.
- Clocks use the Clock framework: IRCOSC 16 MHz and XOSC 40 MHz feed PLLDIG,
  MC_CGM selects and divides, and PIT, STM, SWT, LINFlexD and ADC read their
  input clock, so timer rates follow the program's PLL setup.
- Test runs use `-icount shift=<n>,sleep=off` so timer-driven output is
  deterministic.

### D8. Debugging and tracing

- gdbstub: core registers, SPEFSCR, and the upper GPR halves on
  `e200z446n3`. Breakpoints and single-step use QEMU's own mechanism, so
  they work in VLE code without patching memory.
- A TCG plugin `mpc5744p-mmio` (in the fork's `contrib/plugins`) logs every
  load and store to the peripheral windows as `pc, address, size, value, r/w`
  and checks each against `mpc5744p_access_rules.tsv`. The DEVKIT board
  check uses it (Testing T6).
- Trace events (`hw/ppc/trace-events`, `hw/*/trace-events`) for every
  device, for `-trace mpc5744p_*`.

### D9. Generated tables

Register tables (D7) and the MMIO checker read machine-readable files kept
next to the existing ones in `plans/tools/` and copied into the fork by a
generator script, so one source feeds both the LLVM board check and the
emulator. Each row cites its RM table.

### D10. LSP

No document in `reference/` gives LSP encodings or semantics. Until one
does, LSP instructions raise the illegal-instruction program interrupt with
a `LOG_UNIMP` line naming the opcode. The DEVKIT examples do not use LSP
(the board check's `opcodes` histogram shows it); Open items has the
options.

## Milestones

Each milestone ends with its exit test passing and the plan's Status table
updated. Q-numbers avoid confusion with the LLVM plan's M-numbers.

### Q0: Plan and fork branch

1. This plan.
2. Create `e200-vle-mpc5744p` in `/projects/qemu` from `master`, add a
   `README.e200` pointer to this plan and the fork-only rule, set up
   `build-e200`, and confirm the existing ppc tests pass on it.

Exit: `qemu-system-ppc -M none` builds and the stock ppc tests pass.

### Q1: e200 CPU models running Book E code

1. Re-add the e200 family (D2) with `e200z446n3`: SPRs from e200z4RM ch. 2,
   MSR mask, `POWERPC_MMU_BOOKE206` with a 16-entry TLB1 and reset TLB
   entry 0 (10.6.7), IVOR exception model (D4), Book E timers via
   `ppc_booke_timers_init`, SPE 1.1 and EFPU2 flags.
2. `e200z4251n3` class with its SPRs (Table 7-2), fixed-offset vectors
   (15.8.5), no timebase; VLE not yet, so it is not usable until Q3.
3. EFPU2 additions over QEMU's e500 SPE/EFP (e200z4RM ch. 6): the
   instructions e500 lacks, default-results behaviour, SPEFSCR bits; EFP data
   and round interrupts at IVOR33/34 (z446n3) or 0xA0/0xB0 (z4251n3).
4. A minimal machine to run Book E test programs before the SoC exists
   (RAM, the test device, a trivial UART), dropped after Q2.

Exit: Book E programs built by clang `-mcpu=e200z4` without VLE run on
`e200z446n3`: ALU, loads/stores, `isel`, `lmw`/`stmw`, `sc`, program and
alignment interrupts, DEC interrupt, efs* arithmetic.

### Q2: SoC skeleton and boot

1. `mpc5744p_soc` and `devkit-mpc5744p` (D6): memories, aliases,
   unimplemented-device slots for all of Table 5-1.
2. SSCM boot search (56.4.5) and image loading (ELF, raw flash; S19/HEX via
   `objcopy -O binary` in the runner).
3. LINFlexD in UART buffer mode, polled (enough for `TransmitData`).
4. The test device.
5. SWT_0 functional (unlock keys, disable, timeout reset), since every
   startup touches it first.

Exit: an LLVM-built Book E image boots from its RCHW on `-cpu e200z446n3`
and prints over `serial0`.

### Q3: VLE

1. `vle16.decode`/`vle32.decode` covering every instruction in VLEPEM
   Table B-3, plus e200z4RM 3.11-3.15 (`e_dnh`/`se_dnh`, `e_lmv*`/`e_stmv*`,
   the byte/halfword reservations).
2. Fetch loop, shared opcode 4/31 path with the allow-list, branch/return
   masking, ESR[VLEMI], ISI cases (D3).
3. VLE mode per page for `e200z446n3` (`extra.ppc.vle`, `tb_flush` on VLE
   changes) and fixed VLE for `e200z4251n3`.
4. The VLE disassembler.
5. Remaining e200z4 core items: `wait`, `dnh`, L1CSR0/1 and BUCSR
   self-clearing bits, HID0, DMEM.

Exit: Testing T1 and T2 pass; the DEVKIT `startup.S` reaches `main` in
`Hello_World` on `e200z4251n3` (with the Q5 modules stubbed as R).

### Q4: e200z4251n3 core completion

1. The MPU (D5).
2. Fixed-offset interrupt delivery with INTC hardware vectoring hook (D4).
3. Debug resources: DBCR0-8, IAC1-8, DAC1-4, DVC → QEMU breakpoints and
   watchpoints, debug interrupt, DBSR (chapter 15 and Table 7-2).
4. Performance monitor counters for the events QEMU can count
   (instructions, cycles under icount, interrupts); others read zero and log.
5. Machine check sources: bus error (D4), ECC errors reported by MEMU/EIM
   (Q9).

Exit: MPU and interrupt tests (T3 list) pass in QEMU.

### Q5: Clocks, modes, reset, platform

Modules (fidelity): MC_ME (S: mode transitions with the key sequence,
`GS.S_MTRANS`, peripheral run configurations, STOP/HALT as CPU halt until a
wakeup), MC_CGM (S, Clock outputs), PLLDIG (S, Clock outputs), XOSC and
IRCOSC (S), MC_RGM (F: functional and destructive resets through
`qemu_system_reset_request`, reset status), MC_PCU/PMC (R), SSCM (R plus
boot status), PFLASH (R), PRAMC (R), PCM (R), PBRIDGE_0/1 (R; access
control enforced later if needed), XBAR (R), XBIC_0/1 (R), SMPU_0 (R first,
F if an example depends on a violation), CMU_0-4 (R).

Exit: `Hello_World` and `Hello_World_PLL` reach their main loop with the
red LED on, and after `system160mhz()` the modelled system clock is 160 MHz
(trace event or QOM property).

### Q6: Interrupts, timers, GPIO

1. INTC_0 (F, ch. 21): software and hardware vector modes, priorities, PSR,
   CPR, IACKR/EOIR with the priority stack, software interrupts (SSCIR).
2. PIT_0 (F, ch. 44), STM_0 (F, ch. 42), SWT_0 interrupt-then-reset mode.
3. SIUL2 (F, ch. 16): MSCR/IMCR muxing, GPDO/GPDI/PGPDO/PGPDI/MPGPDO, MIDR1/2,
   external interrupts (EIRQ) to INTC, GPIO lines to the board's LEDs and
   buttons (QOM properties so tests can read the LEDs and press SW1/SW2).
4. REG_PROT (F, ch. 71) for SIUL2: soft and hard locks, protected writes
   become transfer errors.
5. WKPU (F, ch. 72): wakeup and NMI to the core.

Exit: `Hello_World_PLL_Interrupt`, `LP_STOP_MPC5744P`,
`SIUL_RegisterProtection_MPC5744P` behave as their descriptions say.

### Q7: Communication and DMA

1. LINFlexD_0/1 (F, ch. 52): UART buffer and FIFO modes, DMA requests,
   interrupts, the BDRL/BDRM access rules of Tables 52-3/52-4; LIN master and
   slave mode with a LIN-frame chardev protocol so two QEMU instances (or a
   test script) form a LIN bus.
2. eDMA DMA_0 (F, ch. 22): 32 channels, TCDs, minor/major loops, linking,
   scatter-gather, interrupts; DMAMUX_0/1 (F, ch. 23) routing peripheral
   requests.
3. DSPI_0-3 (F, ch. 49): master/slave, PUSHR/POPR FIFOs, DMA, SSI bus; the
   board wires DSPI_1 to DSPI_2 like the example's jumpers
   (`spi-jumpers=on` default for the SPI examples).
4. FlexCAN CAN_0-2 (F, ch. 45) from `hw/net/can/flexcan.c`: big-endian
   registers, the MPC5744P message-buffer count and RAM layout, MB lock rules
   (45.4.6.3), on one `can-bus` that a host SocketCAN can join.

Exit: `LINFlexD_UART`, `LINFlexD_LIN_Master`/`Slave` (two instances),
`eDMA`, `SPI`, `SPI_DMA`, `FlexCAN`, `XBIC_DMA` (XBIC as R) run.

### Q8: Analog, motor control, timers

1. ADC_0-3 (F, ch. 35-36): normal/injected chains, CDR with VALID
   clear-on-read (36.4.19), ISR/IMR, thresholds; input voltages are QOM
   properties (the DEVKIT potentiometer, Vbg).
2. TSENS (ch. 37): temperature property → ADC channel values through the
   chapter's formula and the UTEST calibration words; a default UTEST image
   with documented placeholder constants.
3. eTimer_0-2 (F, ch. 39): count, compare, capture, interrupts; capture
   inputs from SIUL2 pins or another timer's output.
4. FlexPWM_0/1 (ch. 40), SGEN_0 (ch. 38), CTU_0/1 (ch. 41): registers,
   counters, reload and interrupts; outputs as GPIO edges where an example
   observes them.

Exit: `ADC`, `TSENS`, `eTimer`, `eTimer_Freq_Measurement`, `SGEN_FlexPWM`
run.

### Q9: Safety and flash

1. FCCU (F, ch. 69/3): state machine (CONFIG, NORMAL, ALARM, FAULT), keys,
   fault injection, NCF status, error-out to the red LED path the example
   uses.
2. MEMU (F, ch. 68), EIM (F, ch. 24): error reporting tables, ECC error
   injection producing machine checks or MEMU records.
3. C55FMC (F, ch. 32): program and erase interlocks, block locks, UTEST
   writes, ECC; the flash ROM device changes on program/erase.
4. STCU2 (R), CRC_0 (F, ch. 67), DCF records (ch. 9): defaults only.

Exit: `FCCU` and `FLASH_ECC_Error_Injection` run, including their
exception handlers.

### Q10: Tooling and LLVM integration

1. `plans/tools/e200_qemu_run.sh`: runs an ELF on `devkit-mpc5744p` with
   the test device, icount and `serial0` on stdout; exit code = test result.
2. compiler-rt builtins tests with `COMPILER_RT_EMULATOR` set to the runner;
   LLVM test-suite `SingleSource` with `TEST_SUITE_RUN_UNDER`.
3. `e200_devkit_check.sh` gains a `qemu` stage (Testing T6).
4. Board signature suite (Testing T3) runs on QEMU and on the DEVKIT.
5. `docs/system/ppc/devkit-mpc5744p.rst` in the fork: options, wiring,
   limits.

Exit: all 20 examples pass T5 with both toolchains; T3 matches the board.

### Q11 (later)

Other e200 cores and boards the LLVM plan covers (e200z0/z1/z3/z6/z7,
MPC5748G multicore), ENET_0 from `imx_fec.c`, FlexRay, SENT, SIPI/LFAST,
LSP once documented, BAM serial boot.

## Peripheral coverage

| Module | Base | RM ch. | Fidelity | Q | Examples that need it |
| --- | --- | --- | --- | --- | --- |
| SWT_0 | 0xFC050000 | 43 | F | Q2 | all (startup) |
| LINFlexD_1 / LINFlexD_0 | 0xFFE90000 / 0xFBE84000 | 52 | F | Q2, Q7 | 12 (UART), LIN pair |
| MC_ME | 0xFFFB8000 | 59 | S | Q5 | 19 (all but Hello_World) |
| MC_CGM, IRCOSC, XOSC, PLLDIG | 0xFFFB0000 (+0x000, +0x080, +0x100, +0x700) | 25, 27-29 | S | Q5 | all |
| MC_RGM, MC_PCU/PMC | 0xFFFA8000, 0xFFFA0000/0xFFFA0400 | 54, 57-58 | F, R | Q5 | all (reset status) |
| PFLASH, PRAMC, PCM | 0xFC030000, 0xFC020000, 0xFC028000 | 31, 30, 7.3 | R | Q5 | Hello_World* |
| PBRIDGE_0/1, XBAR_0, SMPU_0 | 0xFC000000/0xF8000000, 0xFC004000, 0xFC010000 | 19, 17, 20 | R | Q5 | eDMA, SPI* |
| XBIC_0/1 | 0xFC018000, 0xFC034000 | 18 | R | Q5 | XBIC_DMA |
| INTC_0 | 0xFC040000 | 21 | F | Q6 | all |
| PIT_0 | 0xFFF84000 | 44 | F | Q6 | PLL_Interrupt, LP_STOP, TSENS, eTimer_Freq |
| STM_0 | 0xFC068000 | 42 | F | Q6 | (RTOS ticks) |
| SIUL2 (+REG_PROT) | 0xFFFC0000 | 16, 71 | F | Q6 | all |
| WKPU | 0xFFF98000 | 72 | F | Q6 | LP_STOP |
| DMA_0, DMAMUX_0/1 | 0xFC0A0000, 0xFFF6C000/0xFBF6C000 | 22, 23 | F | Q7 | eDMA, SPI_DMA, XBIC_DMA, Hello_World* |
| DSPI_0-3 | 0xFFE70000, 0xFFE74000, 0xFBE70000, 0xFBE74000 | 49 | F | Q7 | SPI, SPI_DMA |
| CAN_0-2 | 0xFFEC0000, 0xFFEC4000, 0xFFEC8000 | 45 | F | Q7 | FlexCAN |
| ADC_0-3, TSENS | 0xFBE00000, 0xFFE04000, 0xFBE08000, 0xFFE0C000 | 35-37 | F | Q8 | ADC, TSENS |
| ETIMER_0-2 | 0xFBC20000, 0xFFC24000, 0xFBC28000 | 39 | F | Q8 | eTimer, eTimer_Freq |
| FlexPWM_0/1, SGEN_0, CTU_0/1 | 0xFBC00000/0xFFC04000, 0xFBC40000, 0xFBC10000/0xFFC14000 | 40, 38, 41 | F (partial) | Q8 | SGEN_FlexPWM |
| FCCU, MEMU, EIM | 0xFBF58000, 0xFFF50000, 0xFC07C000 | 69, 68, 24 | F | Q9 | FCCU, FLASH_ECC |
| C55FMC | 0xFFFE0000 | 32 | F | Q9 | FLASH_ECC |
| CRC_0, STCU2 | 0xFFF64000, 0xFFF44000 | 67, 70 | F, R | Q9 | - |
| SSCM, BAM | 0xFFFF8000, 0xFFFFC000 | 56, 55 | R, boot logic | Q2 | boot |
| ENET_0, FLEXRAY_0, SRX_0/1, SIPI_0, LFAST_0 | Table 5-1 | 53, 50, 51, 47, 48 | unimplemented | Q11 | - |

## Testing

- **T1 Decode agreement.** Assemble every VLE line of the LLVM MC tests
  (`llvm/test/MC/PowerPC/*vle*`, `*e200*`) and a generated sweep of all
  VLEPEM Table B-3 forms with random operands using `build-e200/bin/llvm-mc`;
  disassemble with QEMU's VLE disassembler and `llvm-objdump`; any
  difference is settled against VLEPEM and the loser fixed (an LLVM bug goes
  to `plans/ppc-vle-e200.md`).
- **T2 VLE ≡ Book E.** On `e200z446n3`, a generator emits pairs of a VLE
  instruction and the Book E instruction (or sequence) VLEPEM says it equals
  (`e_add16i` ↔ `addi`, `se_slw` ↔ `slw`, SCI8 forms ↔ the immediate
  expanded, `e_cmph` ↔ its sequence, ...), runs both with random inputs in
  one image (one VLE page, one Book E page), and compares GPRs, CR, XER, LR
  and CTR. This checks VLE decode against QEMU's mature Book E semantics.
- **T3 Board signatures.** Programs that run instruction sequences,
  interrupts and MPU cases and print a signature over LINFlexD_1, run on the
  DEVKIT (`make flash`) and on QEMU; the signatures must match. Cases: VLE
  ALU/CR corner cases, EFPU2 default results and SPEFSCR flags, `e_lmv*`,
  alignment/program/system-call interrupts with SRR0/SRR1/ESR, MPU
  violations, and a probe that prints PVR, SVR, PIR, MMUCFG, MPU0CFG, L1CFG0,
  DMEMCFG0 and SIUL2_MIDR1/2 (fills Open items).
- **T4 qtests.** One `tests/qtest/mpc5744p-<dev>-test.c` per F device:
  reset values from the RM tables, key sequences, interrupt and DMA
  behaviour, access-size errors.
- **T5 Examples.** `tests/functional/ppc/test_devkit_mpc5744p.py` boots
  each DEVKIT example (LLVM and GCC builds from a local build directory given
  by an environment variable; no network assets) and checks UART text, LED
  state (QMP `qom-get`), CAN frames and LIN responses.
- **T6 GCC vs LLVM, dynamically.** The board check's `qemu` stage runs both
  images of each example under the `mpc5744p-mmio` plugin and compares UART
  output and the sequence of device-register accesses; every access is
  checked against `mpc5744p_access_rules.tsv`. This extends the static
  `registers` comparison of the LLVM plan to the accesses that actually run.
- **T7 No regressions.** `make check-tcg`, `make check-functional-ppc` and
  the ppc qtests pass on the branch after each milestone.

## Status

| Milestone | State |
| --- | --- |
| Q0 Plan and fork branch | plan written (2026-12-03); branch not created |
| Q1 CPU models, Book E | not started |
| Q2 SoC skeleton, boot | not started |
| Q3 VLE | not started |
| Q4 e200z4251n3 core | not started |
| Q5 Clocks, modes, platform | not started |
| Q6 Interrupts, timers, GPIO | not started |
| Q7 Communication, DMA | not started |
| Q8 Analog, motor control | not started |
| Q9 Safety, flash | not started |
| Q10 Tooling, LLVM integration | not started |

## Open items

- PVR, SVR and PIR reset values of the e200z4251n3 are not in MPC5744PRM;
  Table 7-2 gives only the SPR numbers. SIUL2_MIDR1/MIDR2 are in Table 7-3
  (7.4.1.2): MIDR1 = 0x5744_3413 (mask 1N15P) or 0x5744_3412 (1N65H) in
  the 144 LQFP package, 0x5744_4013/0x5744_4012 in the 257 MAPBGA; MIDR2 =
  0x3900_5000 for the MPC5744. The board's package and mask set, and the
  SPR values, come from the board (T3 probe); the model takes them as
  properties with the probe's values as defaults.
- The DEVKIT-MPC5744P user guide and schematic are not in `reference/`: the
  potentiometer's ADC channel, the CAN/LIN transceiver wiring and the
  OpenSDA details come from the examples' comments until they are added.
- LSP (D10): obtain a reference (NXP's LSP APU document), or decide on the
  SPE2 approach (black-box probing NXP `as -mlsp` for encodings) plus board
  signature tests for semantics.
- Differences between QEMU's e500 SPE and e200z446n3's SPE 1.1 are to be
  listed from SPEPEM and e200z4RM ch. 6 in Q1.
- `e_sc` and `se_rfgi` appear in Power ISA 2.07B Book VLE but in none of the
  e200 manuals (`plans/ppc-vle-e200.md` Open items); both models treat them
  as illegal.
- Not modelled: the lockstep checker core (its only visible effect is
  through FCCU fault injection, which Q9 models directly), Nexus/JTAG, cache
  contents and timing, BAM serial boot, DCF records beyond defaults.
- The commit rules for the fork: whether the `git/` rules of this
  repository's `CLAUDE.md` apply in `/projects/qemu` as well is the user's
  call before Q0 item 2.
