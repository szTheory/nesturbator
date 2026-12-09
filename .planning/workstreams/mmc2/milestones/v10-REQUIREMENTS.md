# Requirements: nesturbator

**Milestone:** v10 — Bounded MMC2 mapper 9
**Defined:** 2026-11-09
**Core Value:** Games behave as they do on the console, identically across platforms, from a small MIT-licensed C library that any host can embed.

## v1 Requirements

Requirements for the bounded MMC2 scope in the `mmc2` workstream. Phase discussion must lock the exact accepted cartridge profile and MMC2-specific latch address/order rules from the indexed hardware reference before planning implementation.

### Mapper 9 profile and banking

- [x] **MMC2-01**: The core accepts the declared mapper 9 cartridge profile and rejects unsupported mapper 9 header, size, RAM, or submapper variants before changing the active cartridge.
- [x] **MMC2-02**: The supported board's CPU-visible PRG bank selection, fixed PRG region, and mirroring behavior match the documented profile; an owned marker fixture observes each selected region directly.
- [x] **MMC2-03**: Real PPU pattern reads drive the two independent MMC2 CHR latches and select the corresponding 4 KiB windows according to the adopted T2 MMC2 trigger ranges and read/update order; owned markers cover both trigger and non-trigger addresses.

### State and deliverable parity

- [x] **MMC2-04**: Native save/load preserves every mutable MMC2 register and both latch positions, rebuilds derived mappings, and produces deterministic continuation for an owned fixture; incompatible prior state formats are rejected.
- [x] **MMC2-05**: The same generated mapper 9 fixture runs through the library, headless runner, and libretro adapter with matching video and audio outputs for the exercised sequence, including continuation after state restore.
- [x] **MMC2-06**: README and public-header comments identify the supported mapper 9 profile and state compatibility behavior without claiming Punch-Out!! or broader game compatibility.

## Future Requirements

- MMC4/mapper 10 and other MMC2 board variants.
- Commercial-title compatibility, including Punch-Out!!, or broad mapper 9 game coverage.
- Additional mapper families or unrelated PPU timing work.
- LibFuturo installed-consumer, NES host, and gameplay acceptance; those remain consumer-owned.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Punch-Out!! or any commercial-ROM gameplay claim | The owner selected owned fixtures and bounded mapper behavior; mapper support alone does not qualify a title. |
| Claiming MMC2 unblocks LibFuturo Phase 9 or Playstead | The v9 provider release and LibFuturo consumer gates remain separate and blocked. |
| A new performance diagnostic, candidate, or optimization route | D-39 ended terminally; any distinct performance route needs a source-backed cost case and separate exact owner authorization. |
| MMC4/mapper 10, unsupported mapper 9 variants, or broad cartridge compatibility | Keep acceptance within the one source-backed MMC2 profile selected for this milestone. |
| New dependency, maintained CI lane, public API/ABI change, or unrelated subsystem work | Existing CMake/CTest, mapper hooks, state paths, and clients provide the required seams; add scope only for a demonstrated need. |

## Evidence and verification policy

Use generated, owned fixtures with distinct PRG/CHR markers and independent expected values; do not add commercial ROM bytes. Verify trigger reads and subsequent reads through actual PPU access paths, including `$2007` where applicable. Run the project-prescribed automated checks through the existing CMake workflow, and evaluate any low-cost CI timing improvements without weakening coverage or adding a lane without recurring value. No human UAT is required for the deterministic mapper contract.

The evidence boundary and hardware source tier are recorded in [the milestone research](../../../research/milestone-v10-mmc2/SUMMARY.md), [the indexed cartridge reference](../../../preparation/NES-HARDWARE-PPU-CARTRIDGE.md), [the verification policy](../../../VERIFICATION-POLICY.md), and the blocked provider handoff at [current provider handoff context](../../../../docs/coordination/milestone-context-2026-11-03.md). MMC2 remains independent of the v9 provider package/profile/scenario gate.

## Traceability

Each v1 requirement maps to exactly one v10 phase. The roadmap is prepared for review; mapping does not claim implementation or acceptance.

| Requirement | Phase | Status |
|-------------|-------|--------|
| MMC2-01 | Phase 29 | Complete |
| MMC2-02 | Phase 29 | Complete |
| MMC2-03 | Phase 29 | Complete |
| MMC2-04 | Phase 29 | Complete |
| MMC2-05 | Phase 29 | Complete |
| MMC2-06 | Phase 29 | Complete |

**Coverage:**
- v1 requirements: 6 total
- Mapped to phases: 6
- Unmapped: 0

---
*Requirements defined: 2026-11-09*
*Last updated: 2026-11-09 after the owner-selected MMC2 scope and research review.*
