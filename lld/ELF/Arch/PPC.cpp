//===- PPC.cpp ------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "InputFiles.h"
#include "OutputSections.h"
#include "RelocScan.h"
#include "Symbols.h"
#include "SyntheticSections.h"
#include "Target.h"
#include "Thunks.h"
#include "llvm/ADT/StringSwitch.h"

using namespace llvm;
using namespace llvm::support::endian;
using namespace llvm::ELF;
using namespace lld;
using namespace lld::elf;

// Undefine the macro predefined by GCC powerpc32.
#undef PPC

namespace {
class PPC final : public TargetInfo {
public:
  PPC(Ctx &);
  void initTargetSpecificSections() override;
  RelExpr getRelExpr(RelType type, const Symbol &s,
                     const uint8_t *loc) const override;
  RelType getDynRel(RelType type) const override;
  int64_t getImplicitAddend(const uint8_t *buf, RelType type) const override;
  void writeGotHeader(uint8_t *buf) const override;
  void writePltHeader(uint8_t *buf) const override {
    llvm_unreachable("should call writePPC32GlinkSection() instead");
  }
  void writePlt(uint8_t *buf, const Symbol &sym,
                uint64_t pltEntryAddr) const override {
    llvm_unreachable("should call writePPC32GlinkSection() instead");
  }
  void writeIplt(uint8_t *buf, const Symbol &sym,
                 uint64_t pltEntryAddr) const override;
  void writeGotPlt(uint8_t *buf, const Symbol &s) const override;
  template <class ELFT, class RelTy>
  void scanSectionImpl(InputSectionBase &, Relocs<RelTy>, unsigned shard);
  void scanSection(InputSectionBase &, unsigned shard) override;
  bool needsThunk(RelExpr expr, RelType relocType, const InputFile *file,
                  uint64_t branchAddr, const Symbol &s,
                  int64_t a) const override;
  uint32_t getThunkSectionSpacing() const override;
  bool inBranchRange(RelType type, uint64_t src, uint64_t dst) const override;
  void relocate(uint8_t *loc, const Relocation &rel,
                uint64_t val) const override;
private:
  void relaxTlsGdToIe(uint8_t *loc, const Relocation &rel, uint64_t val) const;
  void relaxTlsGdToLe(uint8_t *loc, const Relocation &rel, uint64_t val) const;
  void relaxTlsLdToLe(uint8_t *loc, const Relocation &rel, uint64_t val) const;
  void relaxTlsIeToLe(uint8_t *loc, const Relocation &rel, uint64_t val) const;
};

// Used to compute outSecOff of .got2 in each object file. This is needed to
// synthesize PLT entries for PPC32 Secure PLT ABI.
struct Got2Section : SyntheticSection {
  Got2Section(Ctx &ctx)
      : SyntheticSection(ctx, ".got2", SHT_PROGBITS, SHF_ALLOC | SHF_WRITE, 4) {
  }
  bool isNeeded() const override;
  size_t getSize() const override { return 0; }
  void writeTo(uint8_t *buf) override {}
  void finalizeContents() override;
};
} // namespace

static uint16_t lo(uint32_t v) { return v; }
static uint16_t ha(uint32_t v) { return (v + 0x8000) >> 16; }

// Relocation fields of the VLE instructions (VLE Programming Interface Manual
// (VLEPIM), Rev. 1, Table 2-2). Bit numbers are big-endian: bit 0 is the msb
// of the instruction word.

// split16a: the 5 msbs in bits 11-15 (the rA field) and the other 11 bits in
// bits 21-31, as in e_lis and e_or2i.
static void writeSplit16a(Ctx &ctx, uint8_t *loc, uint16_t v) {
  uint32_t insn = read32(ctx, loc) & ~0x001F07FFu;
  write32(ctx, loc, insn | (uint32_t(v >> 11) << 16) | (v & 0x7FF));
}

// split16d: the 5 msbs in bits 6-10 (the rD field) and the other 11 bits in
// bits 21-31, as in e_add2is and e_cmp16i.
static void writeSplit16d(Ctx &ctx, uint8_t *loc, uint16_t v) {
  uint32_t insn = read32(ctx, loc) & ~0x03E007FFu;
  write32(ctx, loc, insn | (uint32_t(v >> 11) << 21) | (v & 0x7FF));
}

// split20: the 4 msbs in bits 17-20, the next 5 bits in bits 11-15 and the
// other 11 bits in bits 21-31. Bits 0-5 are the e_li opcode 011100 and bit 16
// is 0; only rD (bits 6-10) is kept.
static void writeSplit20(Ctx &ctx, uint8_t *loc, uint32_t v) {
  uint32_t insn = read32(ctx, loc) & 0x03E00000u;
  write32(ctx, loc,
          insn | (0x1Cu << 26) | (((v >> 16) & 0xF) << 11) |
              (((v >> 11) & 0x1F) << 16) | (v & 0x7FF));
}

// The small data areas of the EABI. A load or store reaches a small data
// item at a signed 16-bit offset from a base register: r13 holds _SDA_BASE_
// for .sdata and .sbss, r2 holds _SDA2_BASE_ for .sdata2 and .sbss2 (named
// .PPC.EMB.sdata2 and .PPC.EMB.sbss2 in the Power Architecture 32-bit ABI
// Supplement 1.0 Embedded, 4.8), and r0, read as 0, reaches .PPC.EMB.sdata0
// and .PPC.EMB.sbss0 (PowerPC EABI, "Special Sections").
static unsigned getSmallDataRegister(StringRef name) {
  return StringSwitch<unsigned>(name)
      .Cases({".sdata", ".sbss"}, 13)
      .Cases({".sdata2", ".sbss2", ".PPC.EMB.sdata2", ".PPC.EMB.sbss2"}, 2)
      .Cases({".PPC.EMB.sdata0", ".PPC.EMB.sbss0"}, 0)
      .Default(~0u);
}

// Return the first output section of the small data area that register reg
// (13 or 2) addresses. Its base lies 32 KB into it.
OutputSection *elf::getPPC32SmallDataSection(Ctx &ctx, unsigned reg) {
  for (OutputSection *osec : ctx.outputSections)
    if (getSmallDataRegister(osec->name) == reg)
      return osec;
  return nullptr;
}

static uint32_t readFromHalf16(Ctx &ctx, const uint8_t *loc) {
  return read32(ctx, ctx.arg.isLE ? loc : loc - 2);
}

static void writeFromHalf16(Ctx &ctx, uint8_t *loc, uint32_t insn) {
  write32(ctx, ctx.arg.isLE ? loc : loc - 2, insn);
}

void elf::writePPC32GlinkSection(Ctx &ctx, uint8_t *buf, size_t numEntries) {
  // Create canonical PLT entries for non-PIE code. Compilers don't generate
  // non-GOT-non-PLT relocations referencing external functions for -fpie/-fPIE.
  uint32_t glink = ctx.in.plt->getVA(); // VA of .glink
  if (!ctx.arg.isPic) {
    for (const Symbol *sym :
         cast<PPC32GlinkSection>(*ctx.in.plt).canonical_plts) {
      writePPC32PltCallStub(ctx, buf, glink, sym->getGotPltVA(ctx), nullptr, 0);
      buf += 16;
      glink += 16;
    }
  }

  // On PPC Secure PLT ABI, bl foo@plt jumps to a call stub, which loads an
  // absolute address from a specific .plt slot (usually called .got.plt on
  // other targets) and jumps there.
  //
  // a) With immediate binding (BIND_NOW), the .plt entry is resolved at load
  // time. The .glink section is not used.
  // b) With lazy binding, the .plt entry points to a `b PLTresolve`
  // instruction in .glink, filled in by PPC::writeGotPlt().

  // Write N `b PLTresolve` first.
  for (size_t i = 0; i != numEntries; ++i)
    write32(ctx, buf + 4 * i, 0x48000000 | 4 * (numEntries - i));
  buf += 4 * numEntries;

  // Then write PLTresolve(), which has two forms: PIC and non-PIC. PLTresolve()
  // computes the PLT index (by computing the distance from the landing b to
  // itself) and calls _dl_runtime_resolve() (in glibc).
  uint32_t got = ctx.in.got->getVA();
  const uint8_t *end = buf + 64;
  if (ctx.arg.isPic) {
    uint32_t afterBcl = 4 * ctx.in.plt->getNumEntries() + 12;
    uint32_t gotBcl = got + 4 - (glink + afterBcl);
    write32(ctx, buf + 0,
            0x3d6b0000 | ha(afterBcl)); // addis r11,r11,1f-glink@ha
    write32(ctx, buf + 4, 0x7c0802a6);  // mflr r0
    write32(ctx, buf + 8, 0x429f0005);  // bcl 20,30,.+4
    write32(ctx, buf + 12,
            0x396b0000 | lo(afterBcl)); // 1: addi r11,r11,1b-glink@l
    write32(ctx, buf + 16, 0x7d8802a6); // mflr r12
    write32(ctx, buf + 20, 0x7c0803a6); // mtlr r0
    write32(ctx, buf + 24, 0x7d6c5850); // sub r11,r11,r12
    write32(ctx, buf + 28, 0x3d8c0000 | ha(gotBcl)); // addis 12,12,GOT+4-1b@ha
    if (ha(gotBcl) == ha(gotBcl + 4)) {
      write32(ctx, buf + 32,
              0x800c0000 | lo(gotBcl)); // lwz r0,r12,GOT+4-1b@l(r12)
      write32(ctx, buf + 36,
              0x818c0000 | lo(gotBcl + 4)); // lwz r12,r12,GOT+8-1b@l(r12)
    } else {
      write32(ctx, buf + 32,
              0x840c0000 | lo(gotBcl));       // lwzu r0,r12,GOT+4-1b@l(r12)
      write32(ctx, buf + 36, 0x818c0000 | 4); // lwz r12,r12,4(r12)
    }
    write32(ctx, buf + 40, 0x7c0903a6); // mtctr 0
    write32(ctx, buf + 44, 0x7c0b5a14); // add r0,11,11
    write32(ctx, buf + 48, 0x7d605a14); // add r11,0,11
    write32(ctx, buf + 52, 0x4e800420); // bctr
    buf += 56;
  } else {
    write32(ctx, buf + 0, 0x3d800000 | ha(got + 4)); // lis     r12,GOT+4@ha
    write32(ctx, buf + 4, 0x3d6b0000 | ha(-glink)); // addis   r11,r11,-glink@ha
    if (ha(got + 4) == ha(got + 8))
      write32(ctx, buf + 8, 0x800c0000 | lo(got + 4)); // lwz r0,GOT+4@l(r12)
    else
      write32(ctx, buf + 8, 0x840c0000 | lo(got + 4)); // lwzu r0,GOT+4@l(r12)
    write32(ctx, buf + 12, 0x396b0000 | lo(-glink)); // addi    r11,r11,-glink@l
    write32(ctx, buf + 16, 0x7c0903a6);              // mtctr   r0
    write32(ctx, buf + 20, 0x7c0b5a14);              // add     r0,r11,r11
    if (ha(got + 4) == ha(got + 8))
      write32(ctx, buf + 24, 0x818c0000 | lo(got + 8)); // lwz r12,GOT+8@l(r12)
    else
      write32(ctx, buf + 24, 0x818c0000 | 4); // lwz r12,4(r12)
    write32(ctx, buf + 28, 0x7d605a14);       // add     r11,r0,r11
    write32(ctx, buf + 32, 0x4e800420);       // bctr
    buf += 36;
  }

  // Pad with nop. They should not be executed.
  for (; buf < end; buf += 4)
    write32(ctx, buf, 0x60000000);
}

PPC::PPC(Ctx &ctx) : TargetInfo(ctx) {
  copyRel = R_PPC_COPY;
  gotRel = R_PPC_GLOB_DAT;
  pltRel = R_PPC_JMP_SLOT;
  relativeRel = R_PPC_RELATIVE;
  iRelativeRel = R_PPC_IRELATIVE;
  symbolicRel = R_PPC_ADDR32;
  gotHeaderEntriesNum = 3;
  gotPltHeaderEntriesNum = 0;
  pltHeaderSize = 0;
  pltEntrySize = 4;
  ipltEntrySize = ctx.arg.isPic ? 32 : 16;

  needsThunks = true;

  tlsModuleIndexRel = R_PPC_DTPMOD32;
  tlsOffsetRel = R_PPC_DTPREL32;
  tlsGotRel = R_PPC_TPREL32;

  defaultMaxPageSize = 65536;
  defaultImageBase = 0x10000000;

  write32(ctx, trapInstr.data(), 0x7fe00008);
}

void PPC::initTargetSpecificSections() {
  ctx.in.ppc32Got2 = std::make_unique<Got2Section>(ctx);
  ctx.inputSections.push_back(ctx.in.ppc32Got2.get());
}

void PPC::writeIplt(uint8_t *buf, const Symbol &sym,
                    uint64_t pltEntryAddr) const {
  // In -pie or -shared mode we can't rely on r30 for indirect calls, nor for
  // direct calls with a different TOC base to the resolver.
  writePPC32PltCallStub(ctx, buf, pltEntryAddr, sym.getGotPltVA(ctx), sym.file,
                        std::nullopt);
}

void PPC::writeGotHeader(uint8_t *buf) const {
  // _GLOBAL_OFFSET_TABLE_[0] = _DYNAMIC
  // glibc stores _dl_runtime_resolve in _GLOBAL_OFFSET_TABLE_[1],
  // link_map in _GLOBAL_OFFSET_TABLE_[2].
  write32(ctx, buf, ctx.in.dynamic->getVA());
}

void PPC::writeGotPlt(uint8_t *buf, const Symbol &s) const {
  // Address of the symbol resolver stub in .glink .
  write32(ctx, buf,
          ctx.in.plt->getVA() + ctx.in.plt->headerSize + 4 * s.getPltIdx(ctx));
}

bool PPC::needsThunk(RelExpr expr, RelType type, const InputFile *file,
                     uint64_t branchAddr, const Symbol &s, int64_t a) const {
  if (type != R_PPC_LOCAL24PC && type != R_PPC_REL24 && type != R_PPC_PLTREL24)
    return false;
  if (s.isInPlt(ctx))
    return true;
  if (s.isUndefWeak())
    return false;
  return !PPC::inBranchRange(type, branchAddr, s.getVA(ctx, a));
}

uint32_t PPC::getThunkSectionSpacing() const { return 0x2000000; }

bool PPC::inBranchRange(RelType type, uint64_t src, uint64_t dst) const {
  uint64_t offset = dst - src;
  if (type == R_PPC_LOCAL24PC || type == R_PPC_REL24 || type == R_PPC_PLTREL24)
    return isInt<26>(offset);
  llvm_unreachable("unsupported relocation type used in branch");
}

// Only needed to support relocations used by relocateNonAlloc and
// preprocessRelocs.
RelExpr PPC::getRelExpr(RelType type, const Symbol &s,
                        const uint8_t *loc) const {
  switch (type) {
  case R_PPC_NONE:
    return R_NONE;
  case R_PPC_ADDR32:
    return R_ABS;
  case R_PPC_DTPREL32:
    return R_DTPREL;
  case R_PPC_REL32:
    return R_PC;
  default:
    Err(ctx) << getErrorLoc(ctx, loc) << "unknown relocation (" << type.v
             << ") against symbol " << &s;
    return R_NONE;
  }
}

RelType PPC::getDynRel(RelType type) const {
  if (type == R_PPC_ADDR32)
    return type;
  return R_PPC_NONE;
}

int64_t PPC::getImplicitAddend(const uint8_t *buf, RelType type) const {
  switch (type) {
  case R_PPC_NONE:
  case R_PPC_GLOB_DAT:
  case R_PPC_JMP_SLOT:
    return 0;
  case R_PPC_ADDR32:
  case R_PPC_REL32:
  case R_PPC_RELATIVE:
  case R_PPC_IRELATIVE:
  case R_PPC_DTPMOD32:
  case R_PPC_DTPREL32:
  case R_PPC_TPREL32:
    return SignExtend64<32>(read32(ctx, buf));
  default:
    InternalErr(ctx, buf) << "cannot read addend for relocation " << type;
    return 0;
  }
}

template <class ELFT, class RelTy>
void PPC::scanSectionImpl(InputSectionBase &sec, Relocs<RelTy> rels,
                          unsigned shard) {
  RelocScan rs(ctx, &sec, shard);
  sec.relocations.reserve(rels.size());
  for (auto it = rels.begin(); it != rels.end(); ++it) {
    const RelTy &rel = *it;
    uint32_t symIdx = rel.getSymbol(false);
    Symbol &sym = sec.getFile<ELFT>()->getSymbol(symIdx);
    uint64_t offset = rel.r_offset;
    RelType type = rel.getType(false);
    if (sym.isUndefined() && symIdx != 0 &&
        rs.maybeReportUndefined(cast<Undefined>(sym), offset))
      continue;
    int64_t addend = rs.getAddend<ELFT>(rel, type);
    RelExpr expr;
    // Relocation types that only need a RelExpr set `expr` and break out of
    // the switch to reach rs.process(). Types that need special handling
    // (fast-path helpers, TLS) call a handler and use `continue`.
    switch (type) {
    case R_PPC_NONE:
      continue;
    // Absolute relocations:
    case R_PPC_ADDR16_HA:
    case R_PPC_ADDR16_HI:
    case R_PPC_ADDR16_LO:
    case R_PPC_ADDR24:
    case R_PPC_ADDR32:
      expr = R_ABS;
      break;

    // PC-relative relocations:
    case R_PPC_REL14:
    case R_PPC_REL32:
    case R_PPC_REL16_LO:
    case R_PPC_REL16_HI:
    case R_PPC_REL16_HA:
      rs.processR_PC(type, offset, addend, sym);
      continue;

    // VLE relocations (VLEPIM Rev. 1, Table 2-4, and R_PPC_VLE_ADDR20 from the
    // Power Architecture 32-bit ABI Supplement 1.0 Embedded, 4.13.5). There is
    // no VLE PLT or thunk, so branches resolve directly.
    case R_PPC_VLE_LO16A:
    case R_PPC_VLE_LO16D:
    case R_PPC_VLE_HI16A:
    case R_PPC_VLE_HI16D:
    case R_PPC_VLE_HA16A:
    case R_PPC_VLE_HA16D:
    case R_PPC_VLE_ADDR20:
      expr = R_ABS;
      break;
    case R_PPC_VLE_REL8:
    case R_PPC_VLE_REL15:
    case R_PPC_VLE_REL24:
      rs.processR_PC(type, offset, addend, sym);
      continue;

    // Small data relocations (PowerPC EABI Table 4-2, VLEPIM Rev. 1, Table
    // 2-4). relocate() subtracts the base of the symbol's area.
    case R_PPC_EMB_SDA21:
    case R_PPC_VLE_SDA21:
    case R_PPC_VLE_SDA21_LO:
    case R_PPC_VLE_SDAREL_LO16A:
    case R_PPC_VLE_SDAREL_LO16D:
    case R_PPC_VLE_SDAREL_HI16A:
    case R_PPC_VLE_SDAREL_HI16D:
    case R_PPC_VLE_SDAREL_HA16A:
    case R_PPC_VLE_SDAREL_HA16D:
      if (ctx.arg.isPic) {
        Err(ctx) << getErrorLoc(ctx, sec.content().data() + offset)
                 << "relocation " << type
                 << " cannot be used for position-independent output";
        continue;
      }
      expr = R_ABS;
      break;

    // GOT-generating relocation:
    case R_PPC_GOT16:
      expr = R_GOT_OFF;
      break;

    // PLT-generating relocations:
    case R_PPC_LOCAL24PC:
    case R_PPC_REL24:
      rs.processR_PLT_PC(type, offset, addend, sym);
      continue;
    case R_PPC_PLTREL24:
      ctx.in.got->hasGotOffRel.store(true, std::memory_order_relaxed);
      if (LLVM_UNLIKELY(sym.isGnuIFunc())) {
        rs.process(RE_PPC32_PLTREL, type, offset, sym, addend);
      } else if (sym.isPreemptible) {
        sym.setFlags(NEEDS_PLT);
        sec.addReloc({RE_PPC32_PLTREL, type, offset, addend, &sym});
      } else {
        // The 0x8000 bit of r_addend selects call stub type; mask it for direct
        // calls.
        addend &= ~0x8000;
        rs.processAux(R_PC, type, offset, sym, addend);
      }
      continue;

    // TLS relocations:

    // TLS LE:
    case R_PPC_TPREL16:
    case R_PPC_TPREL16_HA:
    case R_PPC_TPREL16_LO:
    case R_PPC_TPREL16_HI:
      if (rs.checkTlsLe(offset, sym, type))
        continue;
      expr = R_TPREL;
      break;

    // TLS IE:
    case R_PPC_GOT_TPREL16:
      rs.handleTlsIe(R_GOT_OFF, type, offset, addend, sym);
      continue;
    case R_PPC_TLS:
      if (!ctx.arg.shared && !sym.isPreemptible)
        sec.addReloc({R_TPREL, type, offset, addend, &sym});
      continue;

    // TLS GD:
    case R_PPC_GOT_TLSGD16:
      rs.handleTlsGd(R_TLSGD_GOT, R_GOT_OFF, R_TPREL, type, offset, addend,
                     sym);
      continue;
    case R_PPC_TLSGD:
    case R_PPC_TLSLD:
      if (!ctx.arg.shared) {
        sec.addReloc({sym.isPreemptible ? R_GOT_OFF : R_TPREL, type, offset,
                      addend, &sym});
        ++it; // Skip REL24
      }
      continue;

    // TLS LD:
    case R_PPC_GOT_TLSLD16:
      rs.handleTlsLd(R_TLSLD_GOT, type, offset, addend, sym);
      continue;
    case R_PPC_DTPREL16:
    case R_PPC_DTPREL16_HA:
    case R_PPC_DTPREL16_HI:
    case R_PPC_DTPREL16_LO:
    case R_PPC_DTPREL32:
      sec.addReloc({R_DTPREL, type, offset, addend, &sym});
      continue;

    default:
      Err(ctx) << getErrorLoc(ctx, sec.content().data() + offset)
               << "unknown relocation (" << type.v << ") against symbol "
               << &sym;
      continue;
    }
    rs.process(expr, type, offset, sym, addend);
  }
}

void PPC::scanSection(InputSectionBase &sec, unsigned shard) {
  if (ctx.arg.isLE)
    elf::scanSection1<PPC, ELF32LE>(*this, sec, shard);
  else
    elf::scanSection1<PPC, ELF32BE>(*this, sec, shard);
}

static std::pair<RelType, uint64_t> fromDTPREL(RelType type, uint64_t val) {
  uint64_t dtpBiasedVal = val - 0x8000;
  switch (type) {
  case R_PPC_DTPREL16:
    return {R_PPC64_ADDR16, dtpBiasedVal};
  case R_PPC_DTPREL16_HA:
    return {R_PPC_ADDR16_HA, dtpBiasedVal};
  case R_PPC_DTPREL16_HI:
    return {R_PPC_ADDR16_HI, dtpBiasedVal};
  case R_PPC_DTPREL16_LO:
    return {R_PPC_ADDR16_LO, dtpBiasedVal};
  case R_PPC_DTPREL32:
    return {R_PPC_ADDR32, dtpBiasedVal};
  default:
    return {type, val};
  }
}

// For a small data relocation against sym, return the base register of its
// small data area (Y in VLEPIM Table 2-3) and the area's base, or report an
// error: "otherwise, the link fails" (PowerPC EABI, R_PPC_EMB_SDA21).
static std::optional<std::pair<unsigned, uint64_t>>
getSmallDataBase(Ctx &ctx, uint8_t *loc, const Relocation &rel) {
  const OutputSection *osec = nullptr;
  if (auto *d = dyn_cast<Defined>(rel.sym); d && d->section)
    osec = d->section->getOutputSection();
  unsigned reg = osec ? getSmallDataRegister(osec->name) : ~0u;
  if (reg == ~0u) {
    Err(ctx) << getErrorLoc(ctx, loc) << "relocation " << rel.type
             << " against " << rel.sym
             << ", which is not in a small data section";
    return std::nullopt;
  }
  if (reg == 0)
    return std::pair(0u, uint64_t(0));
  return std::pair(reg, getPPC32SmallDataSection(ctx, reg)->addr + 0x8000);
}

void PPC::relocate(uint8_t *loc, const Relocation &rel, uint64_t val) const {
  RelType newType;
  std::tie(newType, val) = fromDTPREL(rel.type, val);
  switch (newType) {
  case R_PPC_ADDR16:
    checkIntUInt(ctx, loc, val, 16, rel);
    write16(ctx, loc, val);
    break;
  case R_PPC_GOT16:
  case R_PPC_TPREL16:
    checkInt(ctx, loc, val, 16, rel);
    write16(ctx, loc, val);
    break;
  case R_PPC_GOT_TLSGD16:
    if (rel.expr == R_TPREL)
      relaxTlsGdToLe(loc, rel, val);
    else if (rel.expr == R_GOT_OFF)
      relaxTlsGdToIe(loc, rel, val);
    else {
      checkInt(ctx, loc, val, 16, rel);
      write16(ctx, loc, val);
    }
    break;
  case R_PPC_GOT_TLSLD16:
    if (rel.expr == R_TPREL)
      relaxTlsLdToLe(loc, rel, val);
    else {
      checkInt(ctx, loc, val, 16, rel);
      write16(ctx, loc, val);
    }
    break;
  case R_PPC_GOT_TPREL16:
    if (rel.expr == R_TPREL)
      relaxTlsIeToLe(loc, rel, val);
    else {
      checkInt(ctx, loc, val, 16, rel);
      write16(ctx, loc, val);
    }
    break;
  case R_PPC_ADDR16_HA:
  case R_PPC_DTPREL16_HA:
  case R_PPC_GOT_TLSGD16_HA:
  case R_PPC_GOT_TLSLD16_HA:
  case R_PPC_GOT_TPREL16_HA:
  case R_PPC_REL16_HA:
  case R_PPC_TPREL16_HA:
    write16(ctx, loc, ha(val));
    break;
  case R_PPC_ADDR16_HI:
  case R_PPC_DTPREL16_HI:
  case R_PPC_GOT_TLSGD16_HI:
  case R_PPC_GOT_TLSLD16_HI:
  case R_PPC_GOT_TPREL16_HI:
  case R_PPC_REL16_HI:
  case R_PPC_TPREL16_HI:
    write16(ctx, loc, val >> 16);
    break;
  case R_PPC_ADDR16_LO:
  case R_PPC_DTPREL16_LO:
  case R_PPC_GOT_TLSGD16_LO:
  case R_PPC_GOT_TLSLD16_LO:
  case R_PPC_GOT_TPREL16_LO:
  case R_PPC_REL16_LO:
  case R_PPC_TPREL16_LO:
    write16(ctx, loc, val);
    break;
  case R_PPC_ADDR32:
  case R_PPC_REL32:
    write32(ctx, loc, val);
    break;
  case R_PPC_REL14: {
    uint32_t mask = 0x0000FFFC;
    checkInt(ctx, loc, val, 16, rel);
    checkAlignment(ctx, loc, val, 4, rel);
    write32(ctx, loc, (read32(ctx, loc) & ~mask) | (val & mask));
    break;
  }
  case R_PPC_ADDR24:
  case R_PPC_REL24:
  case R_PPC_LOCAL24PC:
  case R_PPC_PLTREL24: {
    uint32_t mask = 0x03FFFFFC;
    checkInt(ctx, loc, val, 26, rel);
    checkAlignment(ctx, loc, val, 4, rel);
    write32(ctx, loc, (read32(ctx, loc) & ~mask) | (val & mask));
    break;
  }
  // VLE branches: (S + A - P) >> 1 in a bdh8, bdh15 or bdh24 field. The
  // displacement is a halfword multiple and fits the field (VLEPIM Rev. 1,
  // 2.2.3). VLEPIM asks the upper 7 bits of a 24-bit displacement to be
  // equal, but the 24-bit BD24 field holds 25 bits of displacement, as e_b's
  // +-16 MB range says (VLE Programming Environments Manual, Table 2-2).
  case R_PPC_VLE_REL8:
    checkInt(ctx, loc, val, 9, rel);
    checkAlignment(ctx, loc, val, 2, rel);
    write16(ctx, loc, (read16(ctx, loc) & ~0x00FFu) | ((val >> 1) & 0xFF));
    break;
  case R_PPC_VLE_REL15:
    checkInt(ctx, loc, val, 16, rel);
    checkAlignment(ctx, loc, val, 2, rel);
    write32(ctx, loc, (read32(ctx, loc) & ~0x0000FFFEu) | (val & 0xFFFE));
    break;
  case R_PPC_VLE_REL24:
    checkInt(ctx, loc, val, 25, rel);
    checkAlignment(ctx, loc, val, 2, rel);
    write32(ctx, loc, (read32(ctx, loc) & ~0x01FFFFFEu) | (val & 0x01FFFFFE));
    break;
  case R_PPC_VLE_LO16A:
    writeSplit16a(ctx, loc, lo(val));
    break;
  case R_PPC_VLE_LO16D:
    writeSplit16d(ctx, loc, lo(val));
    break;
  case R_PPC_VLE_HI16A:
    writeSplit16a(ctx, loc, val >> 16);
    break;
  case R_PPC_VLE_HI16D:
    writeSplit16d(ctx, loc, val >> 16);
    break;
  case R_PPC_VLE_HA16A:
    writeSplit16a(ctx, loc, ha(val));
    break;
  case R_PPC_VLE_HA16D:
    writeSplit16d(ctx, loc, ha(val));
    break;
  case R_PPC_VLE_ADDR20:
    checkInt(ctx, loc, val, 20, rel);
    writeSplit20(ctx, loc, val);
    break;
  // Y || (X + A), with X + A the offset from the area's base and Y its base
  // register, in the low21 field (bits 11-31: rA and the D field). For the
  // VLE forms with Y = 0, the instruction becomes e_li rD, X + A (split20),
  // since e_add16i would read r0 (VLEPIM Rev. 1, Table 2-5).
  case R_PPC_EMB_SDA21:
  case R_PPC_VLE_SDA21:
  case R_PPC_VLE_SDA21_LO: {
    auto area = getSmallDataBase(ctx, loc, rel);
    if (!area)
      break;
    uint64_t offset = val - area->second;
    if (rel.type != R_PPC_VLE_SDA21_LO)
      checkInt(ctx, loc, offset, 16, rel);
    if (rel.type == R_PPC_EMB_SDA21 || area->first != 0)
      write32(ctx, loc,
              (read32(ctx, loc) & ~0x1FFFFFu) | (area->first << 16) |
                  lo(offset));
    else
      writeSplit20(ctx, loc, SignExtend32<16>(lo(offset)));
    break;
  }
  // #lo, #hi and #ha of X + A in a split16a or split16d field.
  case R_PPC_VLE_SDAREL_LO16A:
  case R_PPC_VLE_SDAREL_LO16D:
  case R_PPC_VLE_SDAREL_HI16A:
  case R_PPC_VLE_SDAREL_HI16D:
  case R_PPC_VLE_SDAREL_HA16A:
  case R_PPC_VLE_SDAREL_HA16D: {
    auto area = getSmallDataBase(ctx, loc, rel);
    if (!area)
      break;
    uint32_t offset = val - area->second;
    uint16_t field = (rel.type == R_PPC_VLE_SDAREL_LO16A ||
                      rel.type == R_PPC_VLE_SDAREL_LO16D)
                         ? lo(offset)
                     : (rel.type == R_PPC_VLE_SDAREL_HI16A ||
                        rel.type == R_PPC_VLE_SDAREL_HI16D)
                         ? offset >> 16
                         : ha(offset);
    if (rel.type == R_PPC_VLE_SDAREL_LO16A ||
        rel.type == R_PPC_VLE_SDAREL_HI16A ||
        rel.type == R_PPC_VLE_SDAREL_HA16A)
      writeSplit16a(ctx, loc, field);
    else
      writeSplit16d(ctx, loc, field);
    break;
  }
  case R_PPC_TLSGD:
    if (rel.expr == R_TPREL)
      relaxTlsGdToLe(loc, rel, val);
    else if (rel.expr == R_GOT_OFF)
      relaxTlsGdToIe(loc, rel, val);
    break;
  case R_PPC_TLSLD:
    if (rel.expr == R_TPREL)
      relaxTlsLdToLe(loc, rel, val);
    break;
  case R_PPC_TLS:
    if (rel.expr == R_TPREL)
      relaxTlsIeToLe(loc, rel, val);
    break;
  default:
    llvm_unreachable("unknown relocation");
  }
}

void PPC::relaxTlsGdToIe(uint8_t *loc, const Relocation &rel,
                         uint64_t val) const {
  switch (rel.type) {
  case R_PPC_GOT_TLSGD16: {
    // addi rT, rA, x@got@tlsgd --> lwz rT, x@got@tprel(rA)
    uint32_t insn = readFromHalf16(ctx, loc);
    writeFromHalf16(ctx, loc, 0x80000000 | (insn & 0x03ff0000));
    relocateNoSym(loc, R_PPC_GOT_TPREL16, val);
    break;
  }
  case R_PPC_TLSGD:
    // bl __tls_get_addr(x@tldgd) --> add r3, r3, r2
    write32(ctx, loc, 0x7c631214);
    break;
  default:
    llvm_unreachable("unsupported relocation for TLS GD to IE relaxation");
  }
}

void PPC::relaxTlsGdToLe(uint8_t *loc, const Relocation &rel,
                         uint64_t val) const {
  switch (rel.type) {
  case R_PPC_GOT_TLSGD16:
    // addi r3, r31, x@got@tlsgd --> addis r3, r2, x@tprel@ha
    writeFromHalf16(ctx, loc, 0x3c620000 | ha(val));
    break;
  case R_PPC_TLSGD:
    // bl __tls_get_addr(x@tldgd) --> add r3, r3, x@tprel@l
    write32(ctx, loc, 0x38630000 | lo(val));
    break;
  default:
    llvm_unreachable("unsupported relocation for TLS GD to LE relaxation");
  }
}

void PPC::relaxTlsLdToLe(uint8_t *loc, const Relocation &rel,
                         uint64_t val) const {
  switch (rel.type) {
  case R_PPC_GOT_TLSLD16:
    // addi r3, rA, x@got@tlsgd --> addis r3, r2, 0
    writeFromHalf16(ctx, loc, 0x3c620000);
    break;
  case R_PPC_TLSLD:
    // r3+x@dtprel computes r3+x-0x8000, while we want it to compute r3+x@tprel
    // = r3+x-0x7000, so add 4096 to r3.
    // bl __tls_get_addr(x@tlsld) --> addi r3, r3, 4096
    write32(ctx, loc, 0x38631000);
    break;
  default:
    llvm_unreachable("unsupported relocation for TLS LD to LE relaxation");
  }
}

void PPC::relaxTlsIeToLe(uint8_t *loc, const Relocation &rel,
                         uint64_t val) const {
  switch (rel.type) {
  case R_PPC_GOT_TPREL16: {
    // lwz rT, x@got@tprel(rA) --> addis rT, r2, x@tprel@ha
    uint32_t rt = readFromHalf16(ctx, loc) & 0x03e00000;
    writeFromHalf16(ctx, loc, 0x3c020000 | rt | ha(val));
    break;
  }
  case R_PPC_TLS: {
    uint32_t insn = read32(ctx, loc);
    if (insn >> 26 != 31)
      ErrAlways(ctx) << "unrecognized instruction for IE to LE R_PPC_TLS";
    // addi rT, rT, x@tls --> addi rT, rT, x@tprel@l
    unsigned secondaryOp = (read32(ctx, loc) & 0x000007fe) >> 1;
    uint32_t dFormOp = getPPCDFormOp(secondaryOp);
    if (dFormOp == 0) { // Expecting a DS-Form instruction.
      dFormOp = getPPCDSFormOp(secondaryOp);
      if (dFormOp == 0)
        ErrAlways(ctx) << "unrecognized instruction for IE to LE R_PPC_TLS";
    }
    write32(ctx, loc, (dFormOp | (insn & 0x03ff0000) | lo(val)));
    break;
  }
  default:
    llvm_unreachable("unsupported relocation for TLS IE to LE relaxation");
  }
}

namespace {
// The merged .PPC.EMB.apuinfo note (VLE Programming Interface Manual, Rev. 1,
// 2.2.1): one SHT_NOTE named "APUinfo" of type 2 whose descriptor is a list of
// words, each an APU or extension identifier in the upper halfword and its
// revision in the lower one.
class PPC32APUInfoSection final : public SyntheticSection {
public:
  PPC32APUInfoSection(Ctx &ctx)
      : SyntheticSection(ctx, ".PPC.EMB.apuinfo", SHT_NOTE, 0, 4) {}

  size_t getSize() const override { return 20 + 4 * apus.size(); }
  void writeTo(uint8_t *buf) override;

  // Identifiers in order of first appearance, with the highest revision.
  SmallVector<std::pair<uint16_t, uint16_t>, 0> apus;
};
} // namespace

static constexpr char apuInfoName[] = "APUinfo";
static constexpr uint32_t apuInfoType = 2;

void PPC32APUInfoSection::writeTo(uint8_t *buf) {
  write32(ctx, buf, sizeof(apuInfoName));
  write32(ctx, buf + 4, 4 * apus.size());
  write32(ctx, buf + 8, apuInfoType);
  memcpy(buf + 12, apuInfoName, sizeof(apuInfoName));
  buf += 20;
  for (auto [id, revision] : apus) {
    write32(ctx, buf, uint32_t(id) << 16 | revision);
    buf += 4;
  }
}

// Linkers merge the .PPC.EMB.apuinfo sections of the input files into one,
// keeping each identifier once with its highest revision, because a later
// revision is assumed to be compatible with an earlier one (VLEPIM Rev. 1,
// 2.2.1).
void elf::mergePPC32APUInfoSections(Ctx &ctx) {
  auto isAPUInfo = [](const InputSectionBase *s) {
    return s->type == SHT_NOTE && s->name == ".PPC.EMB.apuinfo";
  };
  size_t place =
      llvm::find_if(ctx.inputSections, isAPUInfo) - ctx.inputSections.begin();
  if (place == ctx.inputSections.size())
    return;

  ctx.in.ppc32APUInfo = std::make_unique<PPC32APUInfoSection>(ctx);
  auto &merged = static_cast<PPC32APUInfoSection &>(*ctx.in.ppc32APUInfo);
  llvm::erase_if(ctx.inputSections, [&](InputSectionBase *sec) {
    if (!isAPUInfo(sec))
      return false;
    ArrayRef<uint8_t> data = sec->content();
    while (!data.empty()) {
      if (data.size() < 20 || read32(ctx, data.data()) != sizeof(apuInfoName) ||
          read32(ctx, data.data() + 8) != apuInfoType ||
          memcmp(data.data() + 12, apuInfoName, sizeof(apuInfoName)) != 0) {
        Err(ctx) << sec << ": invalid .PPC.EMB.apuinfo note";
        break;
      }
      uint32_t descSize = read32(ctx, data.data() + 4);
      if (descSize % 4 != 0 || descSize > data.size() - 20) {
        Err(ctx) << sec << ": invalid .PPC.EMB.apuinfo note";
        break;
      }
      for (size_t i = 0; i != descSize; i += 4) {
        uint32_t word = read32(ctx, data.data() + 20 + i);
        uint16_t id = word >> 16, revision = word & 0xFFFF;
        auto *it = llvm::find_if(merged.apus,
                                 [&](auto &apu) { return apu.first == id; });
        if (it == merged.apus.end())
          merged.apus.emplace_back(id, revision);
        else
          it->second = std::max(it->second, revision);
      }
      data = data.drop_front(20 + descSize);
    }
    return true;
  });
  ctx.inputSections.insert(ctx.inputSections.begin() + place, &merged);
}

void elf::setPPCTargetInfo(Ctx &ctx) { ctx.target.reset(new PPC(ctx)); }

bool Got2Section::isNeeded() const {
  for (SectionCommand *cmd : getParent()->commands)
    if (auto *isd = dyn_cast<InputSectionDescription>(cmd))
      for (InputSection *isec : isd->sections)
        if (isec != this)
          return true;
  return false;
}

void Got2Section::finalizeContents() {
  // PPC32 may create multiple GOT sections for -fPIC/-fPIE, one per file in
  // .got2 . This function computes outSecOff of each .got2 to be used in
  // PPC32PltCallStub::writeTo(). The purpose of this empty synthetic section is
  // to collect input sections named ".got2".
  for (SectionCommand *cmd : getParent()->commands)
    if (auto *isd = dyn_cast<InputSectionDescription>(cmd)) {
      for (InputSection *isec : isd->sections) {
        // isec->file may be nullptr for MergeSyntheticSection.
        if (isec != this && isec->file)
          isec->file->ppc32Got2 = isec;
      }
    }
}
