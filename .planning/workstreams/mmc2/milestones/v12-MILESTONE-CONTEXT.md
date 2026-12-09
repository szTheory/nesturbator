# v12 Milestone Context: Version-bound NTSC provider handoff

**Opened:** 2026-11-19  
**Workstream:** `mmc2`  
**Direction:** RM-017 remains the committed product outcome. v12 completes only the Nesturbator-owned provider slice; LibFuturo consumer, NES-host, and gameplay acceptance remain downstream-owned.

## Goal

Publish one coherent patch release of the existing NTSC/DABG provider contract, correct the bounded MMC2 underclaim in libretro metadata, and generate a publisher receipt bound to the newly published package. The release should be expected to resolve as v0.1.15 from current v0.1.14 main, with the repository's release tooling remaining authoritative for the actual version.

## Current evidence

- Public Nesturbator main and v0.1.14 tag point to `bf9aacb3244ea40b2c2afb62651ef063c7452c1f`.
- The release machine profile says ABI 1, behavior revision 10, state format 4, NTSC-only qualification, and uses the pinned DABG scenario.
- The provider and gameplay prose still identify v0.1.12 / revision 9 / state format 3, so they do not describe the current release accurately.
- `libretro/nesturbator_libretro.info` omits the newly supported bounded MMC2 mapper 9/submapper 0 profile.
- The DABG route is already source-mapped, licensed under Zlib, admitted by the ROM manifest, and checks boot-to-gameplay progress, responsive movement, native-pixel change, and non-silent PCM.
- LibFuturo main is `fa1908a9831354cb325f9480be0559d7c5dca687`. Its current evidence does not include a relocated installed NES consumer, NES host, or gameplay acceptance.

## Selected scope

1. Correct the provider/gameplay prose to match the machine profile and exact candidate release; keep all claims NTSC-only and bounded to the existing DABG evidence.
2. Update `.info` to describe the supported mapper set, including MMC2 mapper 9/submapper 0, with no broad mapper or title claim. Add a focused automated consistency check so the omission cannot silently return.
3. Run the reviewed source-bound local acceptance and standard delivery gates on a clean worktree from revalidated live main. Publish the resulting patch release through the normal reviewed PR, main CI, and release route.
4. Use a fresh, separately reviewed and bounded post-publication receipt route with a new attempt identity. Bind the receipt to the exact release source, package archives/checksums/attestations, current profile and guide, DABG ROM/source/rights/notice, and required candidate/main/release evidence. The prior Plan 62/63 attempt remains terminal and is not reusable.
5. Record that the provider receipt is Nesturbator-owned evidence only. Do not claim LibFuturo installed-consumer, host, or gameplay acceptance.

## Boundaries and stops

- No emulation behavior, ABI, native-state format, public API, dependency, or performance change is selected.
- Do not run Phase 29 or reuse any terminal Phase 28 D-39, campaign, Plan 62/63, or other stopped attempt.
- Use a clean isolated phase worktree pinned to freshly revalidated live Nesturbator main. Preserve the dirty Phase 28 checkout and all candidate worktrees.
- The standard local workflow is bounded by the project 30-minute ceiling and stricter configured per-test/resource caps. Diagnose a failure before any retry; do not repeat a spent one-shot receipt attempt.
- No LibFuturo checkout writes, tests, hosted work, or Playstead claims are in scope.

## Alternatives considered

- **RM-015 scene accuracy:** defer unless bounded native/source evidence confirms a core fault with an independent oracle.
- **Scoped maintenance:** smaller fallback if no current Nesturbator-owned consumer gap remains after the provider release.
- **LibFuturo installed consumer/host/gameplay:** remain in that project's ownership and planning; the current Nesturbator release only supplies its prerequisite provider evidence.

## Seed disposition

Apply [SEED-261009-zs2](../../../seeds/SEED-261009-zs2-single-game-playability-check.md) to the existing DABG scenario. Preserve its observable predicates—meaningful start, game-state progress, input-caused movement, visible native-pixel response, and non-silent audio. This is evidence for a licensed provider scenario, not an end-to-end LibFuturo or Playstead claim. No seed file is changed.

## Next phase

Continue phase numbering at Phase 31. Required phase discussion precedes planning. The exact plan must state its candidate identity, worktree path, changed-file scope, local workflow cap, PR/release gates, and a new one-shot receipt identity before execution approval.
