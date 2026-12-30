# Nesturbator next-milestone context refresh

Updated: 2026-11-03. This is technical input for the new-milestone discussion already in progress. It is not approved scope, a new GSD invocation, or permission to change another project's plan. Where this note conflicts with older coordination snapshots, the current Nesturbator state and v8 closeout take precedence.

The existing `milestone-response.md` is dated 2026-11-01 and describes the earlier v7-complete/v8-approved opening. Its v8-in-progress status, PAL scope rationale, and “next step” instructions are historical; use this refresh with the archived v8 closeout and current roadmap for today's decision. That older response is left intact.

## Strategic Playstead direction

The owner has clarified that getting the first emulator working reliably end to end through libfuturo is strategically important for Playstead. The likely first-route candidates are Nesturbator (NES) and Muhtari (Atari 7800); prioritize whichever can meet the real Playstead acceptance bar first. Playstead currently supports libretro as a working bridge and should move qualified routes through a strangler migration toward libfuturo as soon as they are ready. This is a priority, not a completed cutover or a selection of Nesturbator over Muhtari.

That makes route qualification a serious next-scope candidate alongside conditional RM-015. Nesturbator has a useful head start: an older installed NTSC consumer already exercises software A/V and battery save/restart. It merits a bounded current-source requalification comparison first, but that does not prove it is the fastest route. Muhtari has more current libfuturo native-host work, while its selected host slice is silent. Compare the remaining gates against the same Playstead acceptance bar before choosing. Keep Nesturbator's milestone limited to upstream source/package work it can own; libfuturo host/runtime and Playstead adoption remain in their project workflows.

## Current Nesturbator state

**2026-12-30, v34 closeout.** v0.1.56 adds mappers 37, 47, 69 (standard board), 71, 118 and 119, and shows the palette colour with rendering off. ABI stays 1; state format is 17 and behaviour revision 32, so format 16 states are refused. Battery saves are unchanged. LibFuturo at c4bf4345 ships v0.1.55 and owns any move. No provider gap. A known NTSC defect, where each frame call ends slightly later in the picture, is first for the next milestone, not yet opened; its fix will change NTSC picture and audio hashes.

**2026-12-28, v33 closeout.** The PAL cutscene stall is explained in the README: it depends on the press frame and power-on state, which no console test has settled. No runtime, package, API or state-format change; v0.1.55 remains current. LibFuturo at c0e98f79 still lists it first for NES qualification and owns that work. No provider gap. The preferred next Nesturbator scope, not yet approved, is preparing the core for RetroArch's downloader.

**2026-12-27, v33 opening.** Nesturbator is investigating the PAL cutscene timing difference. The released NTSC provider remains v0.1.55 with ABI 1 and state format 16. LibFuturo still lists it first for NES qualification. Its Node checks matched the supplied mapper 23 and 33 references and rejected formats 13 and 3. Browser 0.1.38 and native 0.1.12 remain pinned. LibFuturo owns application battery continuity, host qualification and pin selection. Reopen provider work on a reproducible contract failure.

**2026-12-25, v32 opening.** Nesturbator selected the European PAL Castlevania III cutscene comparison. LibFuturo's Electron roadmap lists v0.1.55 as its first NES upgrade candidate. Its Node comparison matched the supplied mapper 23 and 33 references and rejected older state formats 13 and 3. Browser and native pins remain 0.1.38 and 0.1.12. LibFuturo owns application battery continuity, player qualification and pin changes. A reproducible provider failure would reopen the contract review.

**2026-12-25, v31 closeout.** [PR #204](https://github.com/szTheory/nesturbator/pull/204) limited lightweight direct main CI to the verified planning pointer and this coordination note. The timing comparison awaits the next eligible push. The released provider remains v0.1.55. LibFuturo's current roadmap still lists that version first for Electron qualification. The Node results cover the supplied mapper references and old-format refusals. Application battery continuity, host qualification and pin selection remain with LibFuturo. A reproducible provider gap would reopen Nesturbator work.

**2026-12-25, v31 opening.** LibFuturo lists v0.1.55 first for Electron qualification. Its Node runner matched the mapper 23 and 33 references and rejected formats 13 and 3. The browser and native pins remain 0.1.38 and 0.1.12. LibFuturo owns the MMC1 battery continuity check in application storage, host qualification and pin selection. Nesturbator selected CI work for planning and coordination updates. Revisit the provider contract if a reproducible gap appears.

**2026-12-25, v30 closeout.** The cartridge investigation found no supported loader defect. The [v0.1.55 provider](../provider-evidence/v28/67-RELEASE-EVIDENCE.md) remains current. LibFuturo reports that the Emscripten runner under Node matched the supplied mapper 23 and 33 NTSC references. Application storage continuity, host qualification and pin selection remain with LibFuturo.

**2026-12-24, v30 opening.** LibFuturo’s Electron intake lists Nesturbator v0.1.55 first for qualification. Browser 0.1.38 and native 0.1.12 remain pinned. The [release](../provider-evidence/v28/67-RELEASE-EVIDENCE.md) retains ABI 1 and uses format 16. The [public contract](../../include/nesturbator.h) distinguishes battery RAM from snapshots. Check battery continuity on a supported battery cartridge separately from rejection of older snapshots. The public [mapper 23](https://github.com/szTheory/nesturbator/blob/v0.1.55/tests/roms/m23.nes) and [mapper 33](https://github.com/szTheory/nesturbator/blob/v0.1.55/tests/roms/m33.nes) fixtures exercise board admission. LibFuturo owns the pin and browser results. The v30 investigation proposes no contract change.

**2026-12-24, v29 closeout.** The 27 legacy mapper 16 headers cannot select a safe board and save profile. Nesturbator deferred admission. The released provider remains v0.1.55. LibFuturo’s Electron wrapper retains the browser 0.1.38 and native 0.1.12 pins. The browser save and native MMC1 evidence cover their current configurations. A future serial save would require separate consumer qualification and a pin decision by LibFuturo.

**2026-12-24, v29 opening.** The current LibFuturo roadmap and CMake probe still select Nesturbator 0.1.38 for the browser and 0.1.12 for native builds. The browser v2.6 audit covers its shipped save path. Native evidence covers generated NROM and an MMC1 save fixture. Neither qualifies mapper 16 serial persistence. Nesturbator will assess the board and save contract independently. LibFuturo owns any pin change and new consumer checks.

**2026-12-24.** [v0.1.55](https://github.com/szTheory/nesturbator/releases/tag/v0.1.55) adds mappers 23 and 33, reports the declared submapper and uses ABI 1, behaviour revision 31 and state format 16. The [release evidence](../provider-evidence/v28/67-RELEASE-EVIDENCE.md) covers all three deliverables. LibFuturo's current roadmap retains its browser and native pins to preserve latency and save evidence. Its maintainers own the timing of any upgrade and the associated requalification. The older pin recommendations below describe their historical context.

**Later state (2026-12-10).** v14 shipped as immutable `v0.1.22` at source
`bc93e10`, with ABI 1, behaviour revision 17 and state format 7, 20 verified
assets and a release-bound provider receipt. The v8 snapshot below is
historical; a current libfuturo pin refresh should target v0.1.22 rather than
the older pinned package.

Milestone v8, “PAL region support,” was archived on 2026-11-03. The audit reports 7/7 requirements satisfied, 4/4 phase verifications passed, 7/7 requirement paths wired, and 5/5 end-to-end flows complete. The project records a current-source local workflow with 722 tests passed and the library, runner, and libretro packages produced; this is recorded evidence, not a fresh run in this handoff. No next milestone is committed. The then-current state was v8 complete with no next milestone committed. See the [product roadmap](../../.planning/PRODUCT-ROADMAP.md), [v8 audit](../../.planning/milestones/v8-MILESTONE-AUDIT.md), and [v8 closeout](../../.planning/milestones/v8-CLOSEOUT.md).

The checkout's public header reports library version 0.1.11, ABI 1, behavior revision 17, and native state format 6. Project records identify v0.1.12 as the latest published package; that release predates v8. V8 made no package release or milestone tag. Treat the current source, version macros, and published package as separate identities; do not infer that a release contains v8.

Remaining v8 evidence limits are disclosed, non-blocking audit debt: WR-01 baseline metadata points to an earlier capture even though current-candidate campaign evidence was separately verified; direct 2A07 hardware proof, later held no-op-cycle effects, PAL reset-edge behavior, 2C07 color calibration, and physical host pacing are unverified. The older interrupted CI/AccuracyCoin campaign remains stopped with unknown outcome. The audit does not call for a requirement-closure phase. Do not restart that campaign or claim hardware/host qualification.

## Route comparison: Nesturbator and Muhtari

The existing libfuturo `nesturbator-ntsc-v1` profile is an exact older NTSC pin. Its reported installed-consumer journey covers cartridge load, logical input, frame advancement, software A/V, and battery-backed media, including relocation and save/restart. It does not establish current v8 source/package behavior, machine snapshots, PAL, browser, physical-device, or hardware qualification. The downstream load/refusal and allocation corpus is finite evidence for that selected pin, not exhaustive parser safety and not evidence of an upstream defect by itself.

The inspected libfuturo profile identifies its pinned Nesturbator as library 0.1.12, ABI 1, behavior revision 9, with older state format 3. Nesturbator's current source is behavior 17/state format 6. That is a material version gap. A future Nesturbator candidate route needs a current-source/package identity and requalification of load/refusal postconditions, input/frame/A/V, and battery-media identity and continuation. Snapshots need separate qualification only if the consumer adds them. Battery-backed game media and opaque machine snapshots are different compatibility surfaces. Keep the existing libfuturo profile truthful as NTSC until any PAL profile is explicitly adapted and qualified.

| Candidate | Existing libfuturo evidence | Main remaining route question |
|---|---|---|
| Nesturbator NES | Installed exact-pin NTSC journey covers load, logical input, frame advance, software A/V and battery-media save/restart. | Can the selected current source/package be identified and requalified with the same NTSC journey soon, including truthful load refusal and save continuation? V8 is not in the latest published package; snapshots and PAL are separate unless needed. |
| Muhtari Atari 7800 | The current libfuturo native-host work uses Muhtari; its earlier installed profile also has save/restart evidence. | The selected host slice is silent and does not prove Playstead integration. Muhtari's own Playstead bridge remains a separate RetroArch/libretro path whose Phase 12 actual-host input proof is stopped at 0/4, with hosted allowances spent. Can a new libfuturo route be completed sooner than Nesturbator's exact-pin refresh? |

Nesturbator is the reasonable first route to assess because its existing installed libfuturo consumer already has the closer A/V-and-save shape. Muhtari remains competitive because libfuturo is using it in current native-host work, but its separate halted libretro host attempt is not evidence for this route and its hosted allowances remain spent. Neither existing proof is a reliable Playstead route. Compare both against the same end-to-end bar: an exact installed core/profile, launch and lifecycle, assigned input, truthful video/audio and pacing, durable progress and safe recovery, offline play, and a supported Playstead user journey. No route has been selected yet.

## Conditional core-accuracy option

The current Nesturbator roadmap keeps RM-015 conditional on bounded native/source triage. Candidate observations include Jurassic Park's OCEAN wobble, Marble Madness' text box, Crystalis' moving seam, and reported Mega Man 3 seams. They are investigation leads, not diagnoses. Before promotion, separate core output from adapter conversion, host presentation, setup/input, and original game behavior. Require a repeatable current-source reproduction plus an independent, relevant oracle. A screenshot, same-emulator replay, or another emulator's output alone does not establish the expected result.

If a core fault is confirmed, prefer one narrow correction and an owned regression fixture that distinguishes the known-wrong model from the corrected one. Keep commercial content, private captures, and saves out of Git; use original/owned fixtures for CI. Preserve clean-room restrictions and do not inspect GPL/LGPL emulator implementations. If the symptom is host-only, expected original behavior, or remains unlocalized after bounded triage, record that and skip RM-015.

Given the new route priority, compare a Nesturbator libfuturo version-requalification slice with RM-015 on the user's expected Playstead value and remaining evidence. Do not automatically choose the route just because the current checkout is Nesturbator. If neither Nesturbator route work nor RM-015 has its required evidence, scoped maintenance remains the smaller fallback. Dendy needs its own timing evidence and demand. MMC2/Punch-Out!! and measured performance remain Mid-horizon proposals; selected expansion audio, MMC5, FDS, and peripherals remain Long-horizon proposals.

## Boundaries for the active discussion

Preserve the integer-only deterministic core, MIT and clean-room rules, and the three deliverables: C library, headless runner, and libretro adapter. Keep the older interrupted campaign stopped; do not infer new hosted, hardware, device, push, or release evidence. Preserve all pre-existing local changes and files in the current worktree. This note supplies context only; the owner chooses scope through the existing milestone discussion.

## Owner follow-up direction (2026-11-03; discussion input, not approved scope)

- The owner's near-term product goal is to play NES games through libfuturo. Nesturbator is the preferred core to focus on because it is the emulator the owner most wants to use; Muhtari may proceed in parallel but should not dominate Nesturbator's priority. Playstead remains a later consumer route, and Steam Deck/ES-DE/RetroArch already provides a useful daily-play path.
- LibFuturo compatibility now outranks PAL work. PAL matters for European games and is present in Nesturbator's v8 source, but future PAL-through-libfuturo work should follow the consumer's actual needs. Broad mapper coverage remains a long-term compatibility goal; long-tail mappers should not displace the current integration goal without concrete demand.
- Keep the accuracy bar high. Integration work must not relax deterministic behavior, regression coverage, or honest claims to make a route appear ready.
- LibFuturo is changing rapidly. Treat the inspected checkout, old v1.2 plan and old Nesturbator pin as a dated seam snapshot, not as the target API or the next-milestone contract. Nesturbator should prepare useful current-source/package evidence and align to LibFuturo's near-term direction once that direction is confirmed. The LibFuturo owner can adjust its upcoming milestone based on the Nesturbator result.
- At each meaningful milestone boundary, release the verified change so LibFuturo can integrate it and the owner can benefit from it. Release readiness includes green required checks, related PR triage, clean project-owned worktrees with unrelated work preserved, exact package/source identity, verified artifacts/checksums, and recorded evidence. This cadence does not restart any stopped campaign.
- The current Nesturbator phase branch still identifies itself as version 0.1.11, while the recorded published release is v0.1.12 at `2338608…`; reconcile that release lineage before claiming a new package identity. The exact next package version is not yet known.
- A useful next milestone candidate is a current, released Nesturbator package plus the smallest public-consumer qualification that helps LibFuturo integrate now and requalify as its contract evolves. It should not claim Playstead acceptance. Current-source LibFuturo requalification, NTSC/PAL profile, exact host/audio work, and any Nesturbator API change remain open design questions until the live consumer direction and owner-selected scope are clear.
- RM-015 remains conditional on bounded triage confirming a repeatable player-visible core fault with an independent oracle. Otherwise skip a standalone scene-accuracy milestone. Scoped maintenance remains the smaller fallback. These alternatives are not promoted by this discussion alone.

## Fresh LibFuturo review (owner-supplied, 2026-11-03; still discussion input)

The owner supplied a current-session review from LibFuturo after the initial local inspection. It reports that the approved LibFuturo v1.2 native host is Muhtari/Atari 7800, Phase 8 audio is unplanned, and there is no approved path yet to play an NES game through LibFuturo. Its shortest proposed route is: identify and release current Nesturbator source; requalify the NTSC profile through LibFuturo's installed consumer; add NES support to LibFuturo's native host; then run one game from boot to an observable gameplay scene. Nesturbator owns package/profile/scenario evidence; LibFuturo owns its installed consumer, NES host, and actual gameplay acceptance. This is the supplied review's recommendation, not approved scope.

The proposed game scenario should use a redistributable title already admitted by `tests/roms/manifest.txt`. Nesteroids is a reasonable candidate because it is already pinned as MIT-licensed NROM content. The dormant [single-game playability seed](../../.planning/seeds/SEED-261009-zs2-single-game-playability-check.md) requires a meaningful boot, responsive scripted input, visible game-state/scene progress, and non-silent audio; a title screen or frame hash alone is insufficient. The exact input recipe and observable transition still need verification before becoming acceptance criteria. Follow [asset policy](../../ASSET_POLICY.md) and [automation direction](../../.planning/playtesting/AUTOMATION.md); do not add commercial ROMs or private captures.

The supplied review confirms that the old LibFuturo adapter's NTSC loader/palette, 799-sample capacity and undeclared cadence are unsafe assumptions for current PAL content. Do not carry those into the proposed contract. First-route NTSC qualification is a provisional narrowing; PAL-through-LibFuturo should be separately profiled if the consumer needs it. The review also supports keeping the public Nesturbator API unchanged unless current LibFuturo integration exposes a concrete missing capability.

The route still has independent gates: the exact current package has not been released or requalified by LibFuturo; LibFuturo's native host has no approved NES profile yet; and no boot-to-gameplay NES session exists through that host. A successful Nesturbator milestone can supply the released package and game scenario, but must not claim the LibFuturo-owned host or user journey until its own acceptance runs. The owner may adjust LibFuturo's next milestone after the Nesturbator package and scenario are defined.

## Scope approval and future check-in method (2026-11-03)

The owner approved v9 direction as **LibFuturo NES gameplay handoff**: reconcile and release the exact current Nesturbator package; publish a truthful initial NTSC consumer profile; and provide one reproducible, licensed NROM boot-to-gameplay scenario with meaningful scripted input, visible progress, and non-silent audio. Nesteroids is the candidate, not a locked title, until its exact input route and gameplay transition are verified. Nesturbator owns its package, profile, and scenario. LibFuturo owns its installed consumer, NES native host, and actual gameplay acceptance. No Nesturbator API change is preselected; require a demonstrated consumer gap.

At future new-milestone and closeout reviews, inspect LibFuturo's current roadmap, public provider contract, and acceptance evidence using a current checkout or a fresh owner-supplied report. Separate verified capability, planned work, and consumer-owned gaps; compare them against the latest Nesturbator release/profile. If a high-value Nesturbator gap blocks migration, promote a bounded upstream slice. If the route is already useful or only LibFuturo work remains, prioritize general emulator capabilities and weave relevant provider checks into mapper, accuracy, region, or release work. Record what changed, what is complete, and what remains open so the next review builds on this history instead of rediscovering it. This method is added to [AGENTS.md](../../AGENTS.md) and the [product roadmap](../../.planning/PRODUCT-ROADMAP.md).

## Current provider and consumer recheck (2026-11-09)

The current LibFuturo checkout keeps workstream Phase 9 blocked. Its gate still needs an eligible published Nesturbator package/source/build identity, a version-bound NTSC profile, a licensed scenario with permitted-use and notice terms, passing exact-candidate and resulting-main CI, and LibFuturo's relocated installed-consumer proof. Nesturbator owns the package, profile, scenario, and provider release evidence. LibFuturo owns the installed consumer, NES host, and gameplay acceptance.

Nesturbator PR [#64](https://github.com/szTheory/nesturbator/pull/64) remains open. Required [run 41931113009](https://github.com/szTheory/nesturbator/actions/runs/41931113009) failed the unchanged +1% comparator at +4.50% for Nesteroids, +4.59% for the runner, and +4.93% for M4_P256K_C256K. [Nightly run 41931113053](https://github.com/szTheory/nesturbator/actions/runs/41931113053) passed but does not replace required CI. [v0.1.12](https://github.com/szTheory/nesturbator/releases/tag/v0.1.12) remains the latest published release and does not meet the current LibFuturo package gate. A provider release supplies Nesturbator-owned evidence only; it does not by itself pass LibFuturo Phase 9 or establish Playstead acceptance.

The owner prioritized the v9 provider release and authorized the one bounded D-39 route recorded in Phase 28. That route is now terminal: the sole optimized `-g` diagnostic stopped before its first measurement because the copied runner lacked execute permission, so no profile or source-cost model exists. Plan 28-18 is halted; do not repair or retry it, begin a candidate, run candidate CI, or publish. D-37/D-38 remain preserved; capture-3 is spent, capture-4 is untouched and candidate-only, and the D-21 APU table remains retired. Any distinct performance route needs a source-backed cost case and separate exact owner authorization naming its root, actions, and limits.

The owner continues to prioritize the LibFuturo handoff when a permitted release route becomes available. Because the D-39 route is terminal and no separate performance authorization exists, the selected bounded MMC2 (mapper 9) scope proceeds as v10 independent emulator work: owned fixtures, state-continuation checks, and runner/libretro parity, with no Punch-Out!! compatibility claim. It does not unblock or satisfy the separate NES-through-LibFuturo route. The current discussion/recheck and product roadmap supersede the open ordering questions in the earlier 2026-11-03 material.

## v10 closeout and current provider route (2026-11-19)

Phase 29's bounded MMC2 implementation is verified complete in the `mmc2` workstream. All six requirements passed; goal-backward verification scored 12/12; the integration review found eight wired handoffs and six complete cold/restored flows. One source-bound `cmake --workflow --preset ci` run passed all 728 tests and generated the library, runner, and libretro archives. The audit retains WR-01 (stale future-work notes in `docs/runner.md` and `src/mapper_mmc2.c`) plus five inherited unverified-prohibition flags with human review recommended. The adopted latch rows remain secondary-reference evidence, not silicon or commercial-title proof. See the [v10 handoff](../../.planning/workstreams/mmc2/V10-HANDOFF.md).

The latest public Nesturbator package is [v0.1.13](https://github.com/szTheory/nesturbator/releases/tag/v0.1.13). The current LibFuturo product roadmap, dated 2026-11-19, still says its NES route is blocked on a publisher-owned release-bound receipt; the v0.1.13 profile is recorded as candidate-only without that receipt. The receipt binds the published source/build/package identity to the versioned profile and licensed scenario and its use/notice terms. It is not itself a license, nor an AccuracyCoin test. MMC2's 728-test CI is separate evidence and does not satisfy the v9 provider gate, LibFuturo's installed consumer, its NES host, or Playstead acceptance. Nesturbator PRs [#64](https://github.com/szTheory/nesturbator/pull/64), [#65](https://github.com/szTheory/nesturbator/pull/65), and [#68](https://github.com/szTheory/nesturbator/pull/68) remain open on that separate provider route.

The transfer audit found that the MMC2 implementation, tests, and public documentation are already present on the local Phase 28 branch, so no transfer into that branch is needed. Current GitHub `main` is a separate, older release baseline and lacks MMC2; a disposable cherry-pick exposed conflicts across 11 files, including compatibility metadata, public headers, runner tests, and saved-state hashes. A current-main port therefore needs its own reviewed milestone and must preserve the protected AccuracyCoin baseline. Do not merge the Phase 29 branch wholesale or import its recovery/attempt scaffolding. The primary Phase 28 checkout and several candidate worktrees contain unrelated dirty planning/evidence work; it remains untouched. The repository's clean-worktree release gate still applies. Milestone tags remain disabled; no v10 package release is claimed.

## v11 opening consumer check (2026-11-19)

The public [LibFuturo main](https://github.com/szTheory/libfuturo) was observed at
`fa1908a9831354cb325f9480be0559d7c5dca687` (2026-11-01). Its README describes
`synthetic-v1` source-tree proof. The public
[Nesturbator seam map](https://github.com/szTheory/libfuturo/blob/main/docs/nesturbator-seams.md)
uses an older Nesturbator revision-9/state-format-3 pin and records a
create/destroy probe; it does not establish a current installed consumer, NES
host, game session or gameplay acceptance. A fresh owner-supplied report dated
2026-11-19 separately says the v0.1.13 provider profile remains candidate-only
because the publisher-owned release-bound receipt is missing.

Ownership remains split: Nesturbator owns provider package/profile/scenario
and publisher release evidence; LibFuturo owns its installed consumer, NES host
and gameplay acceptance. The v11 MMC2 port is useful independent emulator work
and does not satisfy the receipt or unblock LibFuturo Phase 9. No higher-value
Nesturbator-owned migration gap was found in the current public consumer
evidence, so later consumer checks should be woven into relevant mapper,
accuracy, region or package milestones unless a concrete provider gap appears.

## v12 closeout and v13 opening context (2026-12-07)

Nesturbator published immutable [v0.1.20](https://github.com/szTheory/nesturbator/releases/tag/v0.1.20)
at source `939bfbed1c72586fa101959794b60039f31754e8`. The release contains the
provider receipt at
`https://github.com/szTheory/nesturbator/releases/download/v0.1.20/provider-ntsc-release.json`
(SHA-256 `1cc746f36378156af9a089072b8bf90c4846c04b8f77ac19dea926f0bedd8a66`)
and the macOS arm64 library at
`https://github.com/szTheory/nesturbator/releases/download/v0.1.20/nesturbator-0.1.20-library-macos-arm64.zip`
(SHA-256 `a9d148778738d3946b03d9bfbfa3942ec456df709e4ce5c0607d87216994194f`).
The receipt binds the exact release/source and package identities, NTSC profile,
licensed DABG scenario, permitted-use and notice records, and successful
candidate, resulting-main and release CI run/attempt identities.

The retained local full-workflow evidence identifies earlier candidates rather
than PR #79's receipt candidate. Exact hosted candidate/main/release gates
passed. The owner accepted that remaining DELIVERY-01 provenance gap for
historical milestone closeout; the raw phase verification remains
`human_needed`, and no local run on PR #79 is claimed. The publisher result is
still usable and no second release is needed. The optional Nightly same-port
session-controls failure remains terminal and outside required Release CI.

The current LibFuturo macOS-player Phase 12 roadmap/addendum now identifies
v0.1.20 as the receipt-bearing package candidate. Its
`NesturbatorReleasePackage.cmake` still pins v0.1.15. Pending Plan 12-04 owns
the pin refresh and relocated installed-consumer proof; Plan 12-05 owns native
player and installer qualification. The older Phase 11 consumer proof remains
bound to v0.1.15. No shared checkout or vendored Nesturbator source is
required. Nesturbator did not modify LibFuturo. Formal host/gameplay/Playstead
acceptance remains consumer-owned.

The v12 consumer review found no high-value Nesturbator-owned migration gap and
recommended general emulator work with provider checks woven into relevant
milestones. The owner approved v13 to complete RM-016's five NTSC DMA behaviors
on current source after the exact v0.1.20 campaign showed all five still fail.
The old Phase 24 candidate is on open PR #63 and its passing results do not
transfer to current source. The exact release artifact is run
[47748491756](https://github.com/szTheory/nesturbator/actions/runs/47748491756),
bound to `939bfbed1c72586fa101959794b60039f31754e8`; it reports 119 PASS / 27
FAIL across 146 scored rows. v13 will preserve protected passes, rederive the
fix and current saved-state format, and inspect required CI timings without
reducing coverage unless a safe measured improvement exists. OAM alignment is
the next proposed accuracy cluster. RM-015 remains conditional on source/native
triage establishing a core fault; scoped maintenance remains smaller. Mid/Long
triggers did not change. No LibFuturo contact or repository change was needed.
v12's CI timing review found the longest required platform and session-control
jobs already run in parallel and no safe coverage-preserving cut; no CI lane,
cache or dependency change was selected. Existing D-39, capture-3, capture-4
and interrupted campaign stops remain unchanged.

## v17 integration status

Nesturbator v17 shipped in immutable [v0.1.29](https://github.com/szTheory/nesturbator/releases/tag/v0.1.29).
The provider package exposes ABI 1, behaviour revision 23 and state
format 11 for NTSC. The separate release receipt binds the qualified
source, provider profile and archives. The embedded profile retains
its prepublication fields.

LibFuturo's current experimental NES route uses receipt-bound Nesturbator
v0.1.20. Upgrading that route requires a downstream pin change and an
installed-consumer run against the new release. That run should verify the
consumer's snapshot refusal and battery-save continuation separately. The
older exact-pin macOS evidence covers its own build and scope. The newer
Nesturbator release supplies the upstream package and evidence for a
consumer qualification.

The proposed next Nesturbator scope is bounded PAL support on current
mainline. The existing NTSC campaign now passes every scored row, and the
archived PAL branch supplies a starting point for evaluating the port.
Host capability queries remain a candidate when an adopter identifies a
concrete contract gap. The separately reported visual seams still need a
repeatable native-vs-host comparison before they justify a core change.

## v18 milestone opening

The current LibFuturo checkout is qualifying Cogmaster SMS. Its experimental
NES route still pins receipt-bound Nesturbator v0.1.20, and the relocated
consumer and player evidence applies to that exact NTSC package. Nesturbator
v0.1.29 is the released NTSC baseline for the bounded PAL milestone.

Keep the NTSC provider package and receipt checks in PAL qualification.
LibFuturo owns any newer pin, installed-consumer checks, and host or player
qualification for an additional region. The current consumer contract raises
no Nesturbator migration requirement for v18.


## v18 release qualification

The current LibFuturo checkout is qualifying SMS/Game Gear and Genesis for
its macOS player. Its experimental NES package is still the receipt-bound
Nesturbator v0.1.20 NTSC profile. Evidence for that installed package stays
with that exact pin. LibFuturo owns package-pin updates, PAL profile selection,
relocated consumer checks, and playback and persistence acceptance. Its
separate PAL workstream does not demonstrate a Nesturbator PAL consumer.

Nesturbator's bounded PAL route and strict ordinary-loader NTSC route share
the release package. PAL acceptance uses owned timing, DMA, picture, sound
and snapshot fixtures. Qualify NTSC against the v0.1.29 campaign and provider
contract. Retain this provider check inside emulator and release work. The
current LibFuturo plan identifies no concrete Nesturbator interface gap.

## v18 published package

[v0.1.30](https://github.com/szTheory/nesturbator/releases/tag/v0.1.30) publishes bounded PAL support and the separately qualified NTSC provider route. It uses ABI 1, behavior revision 25, and native snapshot format 12. Format 11 or earlier snapshots receive the format error. Battery-backed game RAM remains a separate interface. The signed provider receipt binds NTSC package assets and the checked source.

LibFuturo's current experimental NES route still pins v0.1.20. Its installed-consumer evidence covers that package. Any new version pin, PAL profile or player acceptance remains a downstream decision and test obligation. No standalone migration milestone is committed.

## v19 milestone opening

The current LibFuturo checkout is qualifying SMS/Game Gear and Genesis in its
macOS player. Its experimental NES route still pins receipt-bound Nesturbator
v0.1.20, and its installed-consumer evidence applies to that exact NTSC
package. Its PAL profile work qualifies Muhtari. LibFuturo owns any Nesturbator
pin refresh, PAL profile selection, relocated consumer proof and player or
persistence acceptance.

Nesturbator v19 investigates one NTSC scene using immutable v0.1.30. The current
LibFuturo roadmap, package pin and consumer evidence identify no Nesturbator
provider gap that warrants a migration milestone. The provider checks remain
part of relevant emulator and release work.

## v19 closeout

The local comparison used v0.1.30 on one NTSC scene. The released runner,
adapter and isolated frontend core screenshots agreed. Nestopia differed on
one top-edge row, and the earlier display report was not attributed.

The current LibFuturo macOS roadmap has advanced the Cogmaster and Genewhip
proofs into player acceptance. Its experimental NES package contract and
installed-consumer evidence remain pinned to v0.1.20. The v0.1.30 provider
receipt remains available for any downstream requalification. LibFuturo
owns the pin, PAL profile and installed-player decision. The scene
investigation identified no new provider requirement.

## v20 milestone opening

The current LibFuturo macOS roadmap is qualifying the Sega player. Its
experimental NES route still uses receipt-bound Nesturbator v0.1.20, with
relocated consumer and installed-player evidence for generated NROM on that
pin. The v0.1.30 release supplies bounded PAL and signed NTSC provider evidence.
LibFuturo owns any newer package pin, PAL profile, installed-consumer,
gameplay or persistence qualification.

Nesturbator v20 will refresh public guidance for the existing v0.1.30 release.
The current downstream contract raises no new provider requirement.

## v20 closeout

[PR #128](https://github.com/szTheory/nesturbator/pull/128) published the
README download, region and save compatibility guide for the existing
[v0.1.30 release](https://github.com/szTheory/nesturbator/releases/tag/v0.1.30).
Its required PR checks and resulting main CI passed.

The current LibFuturo roadmap is qualifying Sega player routes. Its
experimental NES contract and installed-consumer evidence still bind
receipt-backed v0.1.20 and generated NROM. The v0.1.30 NTSC receipt and bounded
PAL package are available for any downstream requalification. LibFuturo
owns its package pin, profile selection and installed-player evidence.
The review found no concrete new Nesturbator provider requirement.


## v21 milestone opening

The current LibFuturo checkout is qualifying native Sega input and Game Gear
reset. Its experimental NES route still pins receipt-bound Nesturbator v0.1.20.
Relocated-consumer and installed-player evidence covers generated NROM on
that pin. Nesturbator v0.1.30 provides bounded PAL and signed NTSC provider
evidence. LibFuturo owns any package refresh, profile selection and installed
consumer, gameplay or persistence qualification.

Nesturbator v21 will assess the feasibility of the NTSC Sunsoft 5B board
used by the Japanese Famicom release of Gimmick!. The milestone delivers
an evidence-backed recommendation about a future implementation. The
current LibFuturo contract raises no new provider requirement for this work.

## v21 closeout

Phase 49 established feasibility for one NTSC FC-GMK Sunsoft 5B profile. It
recommends explicit board selection for a future implementation, with
original fixtures for banking, IRQ timing, integer expansion audio, reset
and snapshot continuation. The published Nesturbator package is v0.1.30.
The roadmap treats an implementation as a separate scope.

LibFuturo's current macOS work is qualifying Sega player routes. Its
experimental NES contract still pins receipt-backed Nesturbator v0.1.20,
and its relocated-consumer and installed-player evidence covers generated
NROM on that pin. LibFuturo owns any package refresh, profile selection,
consumer and gameplay or persistence qualification. This feasibility review
found no new Nesturbator provider requirement.

## v22 milestone opening

Nesturbator v22 implements one explicitly selected NTSC FC-GMK Sunsoft 5B
profile using the completed Phase 49 evidence. Scope includes banking, IRQ,
integer audio, native snapshot continuation and qualification across the
library, runner and libretro. v0.1.30 supplies the released NTSC and PAL
regression baseline.

LibFuturo's macOS Core Wave 2 roadmap includes an opt-in co-build check for
its existing experimental NES profile. Its provider configuration still pins
receipt-backed Nesturbator v0.1.20, and its relocated-consumer and installed
player evidence applies to generated NROM on that pin. The co-build roadmap
asks whether the ordinary SDK and the exact NES package can be assembled
together. LibFuturo owns the assembly check, any future package-pin change,
and player qualification. If the assembly still conflicts, LibFuturo keeps
the previously qualified NES build available. The current evidence identifies
no Nesturbator provider change for that check.

The v22 candidate exposes the FC-GMK profile through an explicit library
board selection, the runner's `--board fc-gmk` flag, and libretro's
**Cartridge board** option. Native snapshot format 13 binds the board and
rejects older native snapshots. The provider's default NTSC load still
uses the ordinary path. These changes address FC-GMK and its compatibility
policy. LibFuturo's current work adds pinned Atari 2600 and ColecoVision
providers, and its experimental NES package and generated-NROM evidence
remain pinned to v0.1.20. Any decision to adopt the new NES package and
qualify its installed player or saved progress remains with LibFuturo.

## v23 milestone opening

Nesturbator v23 is a follow-up to the FC-GMK board: fuzzing, clearer runner
messages, review notes and a faster pre-push check. It changes no public API
or frame and audio output. LibFuturo's current work adds Atari 2600 and
ColecoVision providers and still pins v0.1.20 for NES. No Nesturbator
provider requirement surfaced. The pin and player qualification remain
LibFuturo's.

## v23 closeout

Nesturbator v23 is complete. v0.1.32 refuses an impossible FC-GMK save state
and v0.1.33 explains FC-GMK refusals in the runner and libretro core; FC-GMK
fuzzing and a quicker pre-push check landed with them. There is no public API
or frame and audio output change. LibFuturo's current milestone plans a later
refresh of its v0.1.20 NES pin. That refresh, its battery-save check and player
qualification remain LibFuturo's. No Nesturbator provider gap is known. The
next Nesturbator scope is not yet approved.

## v24 milestone opening

Nesturbator v24 tightens its accuracy gate, corrects the libretro picture
aspect ratio, adds a refusal message and controller button names, and adds an
owner-run library sweep. It plans no public API change and no frame or audio
output change. LibFuturo's current milestone plans to move its experimental
NES release package to v0.1.33 and to hold its source pin at v0.1.12; those
remain LibFuturo's decisions. No Nesturbator provider gap is known.

## v24 closeout

Nesturbator v24 is complete in v0.1.36. It adds no public API or frame or audio
output change. The libretro core reports the console picture shape and NES
button names and gives a reason for a refused game; the runner gains
`--audio-window`; `scripts/sweep.cmake` measures a game library. LibFuturo has
moved its experimental NES release package to v0.1.35 and keeps its source
route on v0.1.12. Any further move remains LibFuturo's. No Nesturbator provider
gap is known. The next Nesturbator scope is not yet approved.

## v25, v26 and the v27 opening

v25 "European games play right" shipped in v0.1.40–v0.1.42: Auto selects PAL
from a European content name in both hosts, mapper 9/0 loads under PAL, the PAL
border is drawn in the core, and the sweep reports region, source and cause.
v26 "Castlevania III plays" shipped in v0.1.52: mapper 5 is an owned board,
both Castlevania III releases boot to play (Europe at PAL), save state format
14 and behaviour revision 29, and the sweep attributes each title to its
mapper. Neither milestone changed the public API or ABI.

v27 "The latch boards play" adds iNES mappers 11, 66, 79 and 87 (one-byte
latch boards, no IRQ, expansion audio, battery or CHR RAM), makes the sweep
read each image's declared mapper and name every refusal cause, and moves save
state format 14 to 15 and behaviour revision 29 to 30. It changes no public
API or ABI. Consumers that persist save states must expect format 15 to refuse
older states, as with every prior board milestone.

LibFuturo at `c28d1ba8` shipped browser-host v2.5 and selected browser-host
v2.6, the low-latency audio and input redesign. Its intake table records
Nesturbator v0.1.46 as the latest published release and defers a bump because
v2.6 changes no core audio or input API. No Nesturbator provider gap is known.
Its pin refresh, wasm32 consumer check and player qualification remain
LibFuturo's.

## v34 opening

v34 (2026-12-28) adds the standard mapper 69 board, mappers 37, 47, 118, 119
and 71, and the palette colour shown while rendering is off. The save-state
format moves once, so states from v0.1.55 will be refused. Battery saves stay
compatible.

LibFuturo at `dc8647c5` lists v0.1.55 as its first NES upgrade candidate. No
Nesturbator provider gap is known. Its pin refresh, consumer checks and player
qualification remain LibFuturo's.
