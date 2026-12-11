---
title: "Cross-project emulator lessons"
summary: "Practices, footguns and ranked takeaways from sibling emulator and host projects, with the action each implies for nesturbator."
read_when: "Before choosing a milestone, designing a test/CI gate, changing the save-state or public API, or shipping a release."
updated: 2026-12-09
---

# Cross-project emulator lessons

A survey of the sibling emulator and host projects on the development machine, read for practices that transfer to nesturbator. It is a menu of evidence-backed ideas, not a decision record; a milestone or phase still chooses and scopes what it adopts. Sources are cited by project and repository-relative path; paths are relative to each project's root.

## Method and licence handling

- Three read-only surveys, 2026-12-09, covering nine emulator cores and two host projects.
- Permissively licensed projects were read in full (docs, tests, CI, source where useful). Projects without a licence were read as documentation and CI only, never source, and are described rather than named. GPL/LGPL emulator source was not opened. The private planning hub was not read. No code was copied.
- Evidence tiers follow the convention in this directory: a sibling project is T1 for what that project does and T3 for what the hardware does. Every claim below is about a project's own practice.

## What nesturbator already does well

Do not churn these; the survey mostly confirmed them.

- A pinned AccuracyCoin campaign with a report digest, protected PASS keys and per-row dispositions is stronger than most siblings' ad-hoc suites.
- Exact test inventory with no skipped or missing tests, and mutation-style controls in several suites.
- ABI 1, behaviour revision and state format are separate, documented axes.
- The release path already checks archive members, licences, attestations and a provider receipt.
- The instructions-per-frame gate is deterministic and integer-based, which is the right foundation for the improvements below.

## Ranked takeaways

### 1. Make the instruction gate self-proving, not just a ratio

A ratio alone passes vacuously if the workload stops early or the proxy drifts. GabbaBoy pairs its Ir ratio with a floor, a determinism tolerance, exact per-ROM digest and consumed-work pins, and two controls: a seeded regression that must fail and a no-op patch that must pass. Verdicts use exact fractions, not floats. Its attribution job is separate and manual.

Evidence: `gabbaboy:tests/scripts/verify-perf-gate.py`, `gabbaboy:tests/scripts/run-perf-gate.sh`, `gabbaboy:tests/baseline/perf-gate-v1.txt`, `gabbaboy:.github/workflows/perf-attribution.yml`.

Action for nesturbator: build the baseline core at the PR base in the same job; pin each workload's frame count and output digest; run each measurement twice and reject on drift; add a seeded regression (must fail) and a no-op twin (must pass); treat a short or vacuous workload as a failure.

### 2. Bind every accuracy claim to evidence that passed in the same run

Superfriendo's claim files cite inventory checks that passed in that same run, and a claim's rung must equal the highest cited check's rung. GabbaBoy enforces a bijection between model-divergence code tags and a machine-checked table, with mandatory reasons for unresolved rows. An unlicensed sibling GBA core labels every timing constant REF/SRC/IMPL/INF/UNK and refuses a number for an unsettled value. Lynxplosion-style inventory hashing makes every claim stale when the test list changes.

Evidence: `superfriendo:claims/RUNGS.md`, `superfriendo:checks/inventory.tsv`, `gabbaboy:docs/model-gates.md`, `gabbaboy:tests/scripts/verify-model-gates.py`.

Action: make the AccuracyCoin campaign report cite the core revision, ROM and fixture digests, and test-inventory hash; fail when the inventory changes without a fresh run. Keep an expected-failure row for every known mismatch rather than hiding it. Add one negative control per campaign group.

### 3. Treat the save-state format as build-bound, with a field inventory and closure properties

Glueyneo classifies every state field as Guest/Immutable/Rebuild/Host/Observation/Lifecycle, which makes "what must be serialized" auditable and forbids pointers. It separates four formats that are easy to conflate: native continuation state, frontend container, raw battery save, and durable save. GabbaBoy requires exact release/behaviour/format/profile/content identity, refuses cross-format loads before parsing, and pins golden state hashes and sizes per platform. Superfriendo documents, per accumulator, whether resume derives or stores it, with a cross-check.

Evidence: `glueyneo:docs/state-inventory.md`, `glueyneo:docs/native-state.md`, `gabbaboy:docs/state-format.md`, `superfriendo:docs/runner.md`.

Action: write a field inventory for state format 7; add refusal twins (wrong content, wrong size, wrong revision, future format), an idempotence check, and a reachable-saveable property (any accepted state, run N frames, must still save to an accepted state). State plainly in `docs/api.md` that the state format is not an ABI promise.

### 4. Publish a machine-readable capability and profile contract

Hosts currently reconstruct limits, cadence, input sampling, save extent and snapshot support from prose. LibFuturo must hardcode "reports 0/0 cadence" and assume 60 Hz in its player; Playstead builds a capability matrix per adapter. Siblings that publish explicit capability envelopes make unsupported paths typed refusals with untouched outputs.

Evidence: `libfuturo:docs/contract.md`, `libfuturo:docs/nesturbator-profile.md`, `playstead:playstead-mac/docs/SUPPORT-MATRIX.md`, `virtuasaturn:docs/api-contract.md`, `superfriendo:docs/capability-envelope.md`.

Action: add a versioned capability query (or a shipped profile document) declaring ABI, behaviour revision, state format, save format, exact NTSC cadence, frame work unit, input mask and sampling point, video/audio geometry and per-frame sample range, content limits, mapper support and capability flags. Give every unsupported path a typed refusal and a postcondition test.

### 5. Make persistence a first-class host operation

LibFuturo's top recorded gap is that battery import/export is a convention: the host must stage, load, confirm geometry and copy only on exact match. Playstead's entire save pipeline exists because a raw `.sav` is not self-describing; it promotes a capture only after three identical reads and writes staged-then-rename.

Evidence: `libfuturo:docs/research/upstream-2026-10-31/09-nesturbator-integration.md`, `playstead:.planning/phases/04-persistent-save-continuity/discussion-research/A-capture-trigger-and-loss-window.md`.

Action: expose length-checked save-RAM copy/import with exact-extent validation, a documented save-format id per board and media size, and a snapshot identity record covering content digest, mapper/submapper, region, state format and behaviour revision. Define when import is legal and that a rejected import leaves media unchanged.

### 6. Ship the runner as a supported integration surface

Playstead's continuation gate is blocked at exit 77 on exactly two missing capabilities: deterministic input replay and a repeatable visible-state oracle. LibFuturo's fresh-process snapshot proofs have the same shape.

Evidence: `playstead:playstead-mac/docs/CONTINUATION-PROTOCOL.md`, `libfuturo:docs/nesturbator-seams.md`.

Action: document the runner's process contract as a product API (arguments, save-file naming, flush semantics, signals, exit codes, capability query). Publish a conformance recipe: load a generated ROM, replay a pinned movie, hash frame/audio/state at named frames, and require byte-identical results from a fresh process and a relocated install.

### 7. Verify released bytes, not build-job outputs

Glueyneo's release is draft-first: a staging job downloads and hashes assets without executing, then read-only jobs rebuild the downloaded source with FetchContent disconnected and run installed consumers before publication. GabbaBoy distinguishes installed-prefix proof from downloaded-asset proof and rehearses at the exact tag. Superfriendo's Libretro lessons are concrete: inspect callbacks at the first `retro_run`, repeat input on every replay frame, and keep a hash-verified rollback copy before replacing an installed core.

Evidence: `glueyneo:.github/workflows/release.yml`, `glueyneo:docs/releasing.md`, `gabbaboy:docs/release.md`, `superfriendo:docs/lessons.md`.

Action: make the release workflow re-download and rebuild the published archive in a separate read-only job, run a relocated consumer against it, and add a Libretro smoke that asserts `retro_run` was reached plus a rollback-copy step.

### 8. Split refusal diagnostics and state mutation guarantees

LibFuturo maps every malformed, truncated or unsupported-board refusal to one status, and its player falls back to generic copy because it cannot tell the cases apart. VirtuaSaturn and tendies64 publish per-function validation order, refusal postconditions and "refusal preserves caller storage" rules.

Evidence: `libfuturo:docs/nesturbator-profile.md`, `virtuasaturn:docs/api-contract.md`, `tendies64:docs/spec/api.md`.

Action: keep the cartridge error code but add a documented sub-reason or diagnostic query distinguishing malformed header, truncated payload, unsupported mapper/board, unsupported NES 2.0 feature, and trainer/RAM edge cases. Document the postconditions hosts already rely on: a rejected load preserves the active session; a successful load resets input and frame history; JAM latches and clears only on a successful load; no allocations occur during frame execution; calls on one instance are serialized; no callbacks occur during advance.

### 9. Audit CI gates for discriminating power and budget headroom

The worst recorded failures were controls that could not fail (a vacuous loop, an unquoted `;` splitting a CMake argument, a generic failure regex), a budget passing at 96% and then cascading, a lane cap below the job budget so it could never fire, path filters leaving a required check pending, and duplicate push+PR runs cancelling a required context. Every sibling that fixed this added a critical-path log and calibrated caps at roughly 1.5x the slowest passing run.

Evidence: `gabbaboy:.planning/context/LESSONS.md`, an unlicensed sibling GBA core's `docs/verify.md`, `tendies64:docs/ci-reviews/LOG.md`, `superfriendo:docs/lessons.md`.

Action: prove each negative control fails for its intended reason; treat any test above about 75% of its budget as a pending failure; require job budget > internal lane cap; force LF and byte-mode on Windows checkers; keep an append-only CI timing log; and never cancel a same-SHA push run that branch protection reads.

### 10. Keep the check harness small and canonical

The same projects repeatedly paid for over-built harnesses: roughly forty required rows plus a long rights scan, a container timeout, a self-test that itself takes 20 s. The counter-pattern is one canonical command that local and CI both run, plain enough to work when the build is broken, with missing/skipped/timed-out rows treated as failures and reason codes.

Evidence: `superfriendo:docs/checks.md`, `superfriendo:scripts/check.sh`, an unpublished Dreamcast core's `docs/verification.md`, `virtuasaturn:scripts/check.sh`.

Action: before adding a CI lane or check, state the defect it catches and the cost it adds; prefer extending the existing canonical workflow over a new one; keep focused timings directional rather than proof of lane savings.

## Footgun catalogue

- A test that cannot fail is worse than no test: vacuous loop variables, generic failure regexes, controls that hit read-only files, and argument splitting that silently duplicates a command.
- A budget at 96% of its cap is a pending failure, not headroom.
- A lane cap below the job budget can never fire; a job budget below the lane cap cancels before the receipt is written.
- Windows: text-mode writes, CRLF checkouts, reopened temporary files, and raw-worktree-vs-blob comparisons break byte checks.
- CTest `--output-junit` paths are relative to `--test-dir`, not the caller.
- Duplicate push and pull-request workflows can cancel a required context even when the same-SHA run passed.
- A skipped job reports success on GitHub; path filters and job-level `if:` are required-check hazards.
- Bytewise comparison of C structs hashes padding and undefined bytes; compare defined fields only.
- Per-element path resolution or `strcmp` in hot loops can dominate a frame or a fuzz run; hoist it.
- Timers decremented per rendered frame instead of per guest clock make behaviour depend on host frame rate.
- A project without a chosen licence cannot be released or safely contributed to; decide early.
- A "pending" expected-failure row can become permanent; give it an owner and a reopening condition.
- A long-lived check harness outgrows its timeouts; recalibrate against the runner image instead of retrying.
- A successful load record does not prove the emulator ran; assert the first frame or run boundary.
- Callbacks may not be installed at `retro_load_game`; check at the first `retro_run`.

## Where this points next

These are proposals for roadmap selection, not approved scope. The strongest candidates for nesturbator, in rough order:

1. A capability/profile contract plus typed refusal sub-reasons and documented mutation postconditions (takeaways 4 and 8) — cheap, consumer-visible, and unblocks host integration.
2. Length-checked save-RAM import/export and a runner replay/conformance contract (takeaways 5 and 6) — directly unblocks Playstead-style continuation evidence.
3. A self-proving instruction gate plus a CI discriminating-power and budget audit (takeaways 1 and 9) — protects the accuracy work already shipped.
4. Release-by-downloaded-bytes and a Libretro run-reached smoke (takeaway 7) — closes the libFuturo `release_binding=pending` gap.

The product roadmap remains the place where one of these becomes Immediate.

## Sources

| Project | Licence | Read | Access |
|---|---|---|---|
| gabbaboy | MIT | README, docs, tests, CI, selected source | 2026-12-09 |
| chip8go | MIT | README, tests, source | 2026-12-09 |
| superfriendo | Apache-2.0 | README, docs, claims, checks, CI | 2026-12-09 |
| virtuasaturn | Apache-2.0 | README, docs, CI | 2026-12-09 |
| glueyneo | MIT | README, docs, CI | 2026-12-09 |
| an unpublished Dreamcast core | Apache-2.0 | README, docs, CI only (no public remote) | 2026-12-09 |
| tendies64 | Apache-2.0 | docs, ADRs, CI | 2026-12-09 |
| libfuturo | Apache-2.0 | README, contract, profile, seams, research, CI | 2026-12-09 |
| playstead | MIT | README, docs, planning research, adapter pin | 2026-12-09 |
| an unlicensed Lynx core | none chosen | README, docs, CI only | 2026-12-09 |
| an unlicensed GBA core | none | README, docs, CI only | 2026-12-09 |

## Owner-supplied cross-project advice (2026-12-09)

**Provenance.** The owner supplied a read-only meta-analysis of about twenty sibling emulator projects and their shared host interface (libfuturo), dated 2026-12-09. It read planning records, docs and git history only; nothing was built or run. Five read-only lenses verified its claims against this repository at `04a12cf` on 2026-12-09: visible-result/process, tests/oracles, libfuturo fit, repository hygiene, and performance/pacing. This section records what held, what was stale, and what was adopted, adapted or rejected. It is input, not authority: existing stops, rights limits, budgets and owner-decision gates still apply.

**Not verified.** Claims about other projects' internals, anything needing a live run, and the owner's play observations (taken as given). No private repository or path is named here.

### Verdicts

| Advice claim | Verdict | Evidence | Disposition |
|---|---|---|---|
| A real game ran in RetroArch on day 6 (`5919ac1`) | Holds | Phase 3 merge; CI run 37860982545; Nesteroids is a licensed MIT homebrew fixture | Keep; it proves one homebrew title, not broad compatibility |
| A play-from-boot check every milestone caught the PPUCTRL NMI-edge bug | Adapt | Check added in v2 (`d9084bf`); red evidence was `core.nmi_edge` (1086 NMIs at frame 10) | Keep the check; correct "every milestone" to "v2 onward" |
| Phase 16 had 62 consecutive docs commits and 56 plans for 13 live | Holds | `forensics/report-20261022-234424.md`; `RETROSPECTIVE.md:149` | Use as the runaway case study |
| Phase 28 had 26 plans, 45+ decision cycles, ended by a missing sentence | Adapt | 26 is the active STATE total; 72 plan records and 54 `D-*` refs exist across refs; D45 was one terminal route, later D46/D51 accepted | Cite the larger true scale; drop "ended by" |
| Closeouts by override | Holds | `MILESTONES.md` records v1-v4 and v12 override closeouts; v13 passed normally | Treat as a pressure valve, not proof of clean verification |
| README still says Status: v3 at 2,605 lines | Holds | `README.md:6`; exact line count | Fix status and trim as closeout hygiene |
| Tests can pass a shared misreading | Holds | State-bounds sweep generated from the production table it judges; DMA sweeps compare a test-local copy to production; palette regen compares generator output to generated source | Replace the two shared-source oracles; keep the independent fixed palette samples |
| CPU vectors best-covered; bugs live at seams | Adapt | 675 registered tests; 260 `cpu.*` entries (one data-driven suite), no CTest name contains `dma`; DMA is embedded in `bus.unit` | Do not cut CPU vectors; make seam coverage visible and independently keyed |
| Keep a claim ladder saying what the model cannot prove | Adopt | T1-T4 source tiers and per-suite "proves/does not prove" exist; no formal claim ladder | Add a ladder that states model limits, not just source provenance |
| Negative controls must prove cause | Adapt | Strong cause-specific controls exist; `vecconv_negative.cmake:131` accepts any exit 1 printing "offset N" | Upgrade the weak control; audit a few "diagnostic only" checks |
| Three unclassified symptoms remain | Holds (four observations) | `PRODUCT-ROADMAP.md`; detailed record on the dirty-archive branch; `.planning/playtesting/` is missing from main | Run one bounded owner-local triage; restore the sanitized playtesting docs |
| Rights-clean evidence plus an owner-local diagnosis lane | Holds | `ASSET_POLICY.md:33-36`, ignored `private/`, `AGENTS.md:174`; enforcement is outside the hygiene scan | Keep; add a retention/cleanup rule and a rights-clean twin checklist |
| Instruction-count gate with an expiring allowlist | Holds | Gate, selftest and 60-day allow rule; live R-33-03 entries at 3.50% | Keep; add the seeded-regression control below |
| Self-prove the gate with a seeded regression | Adopt | Synthetic selftest is strong; the real hosted path has no seeded regression, one head measurement, no output/work pins | Add seeded regression plus no-op twin and per-ROM digest/work pins |
| Performance is a human correctness bar; set a real-time target | Adopt | README: "Wall time is never measured or gated"; `--bench` numbers are never compared | Add a stated real-time headroom budget on a named runner |
| Host assumes 60/1 Hz while NTSC is 39,375,000/655,171 | Holds | Core exposes the exact fraction; libfuturo's player assumes 60 Hz; ~98 ms drift/min and ~79 samples/s audio deficit | Add a host-cadence conformance harness; do not change core pacing |
| libfuturo pins v0.1.20 (revision 10 / state 4); current is 17/7 | Holds, stale doc | libfuturo profile; current header; rev 17/state 7 landed in `694cd81`, not in v0.1.21 | Refresh the pin after the current release publishes 17/7 |
| libfuturo release binding pending | Holds, deliberate | Package profile is `candidate-only`; the separate release receipt is the binding | No core change; explain in consumer docs |
| Missing snapshots are a core gap | Reject | State format 7 exists; libfuturo advertises the capability for qualified fixtures | Real gap is interoperability, not absence |
| One button mask sampled at frame start | Adapt | The mask packs both ports into one `uint32_t` | Correct the wording in consumer docs |
| Measure CI and record a run ID beside each timeout | Holds | All 18 timeout lines carry a run ID; checker is lexical | Keep; consider binding the ID to the job and duration |
| Push, merge phase branches, prune worktrees and build dirs | Adapt | One worktree; 46 local branches, ~20 stale; build/ is 40 GB | Reconcile branches and reclaim named build outputs; keep private assets |

### Adopted for the next milestone (proposed, not committed)

1. **Process brake.** Make "repair a bookkeeping or evidence-transport failure inside the current step, never as a new prerequisite plan" a standing rule, and keep `.planning` documents out of verification fingerprints so a doc edit cannot stale a phase. This attacks the 62-commit/56-plan cascade and the override-closeout treadmill.
2. **Self-proving performance gate.** Add a seeded regression that must fail and a no-op twin that must pass in the real hosted path, with per-ROM frame-count and output-digest pins; measure the head twice and reject drift.
3. **Real-time and cadence conformance.** State a real-time headroom budget on a named runner using `--bench` percentiles, and add a host-cadence harness that drives the adapter at 39,375,000/655,171 and at 60/1, asserting 798/799 sample accounting and no cumulative drift.
4. **Owner-local symptom triage.** One bounded, uncommitted investigation to classify Mega Man 3 slowdown, Shatterhand disturbances, scene wobble and audio tearing as core, adapter conversion or host pacing; then a rights-clean twin for any confirmed defect.
5. **Claim ladder.** One row per public claim: same-run evidence, source tier, and what the model cannot prove; fail a claim when the inventory or source identity changes without a fresh run.
6. **Oracle independence.** Replace the state-bounds sweep's production-table source with an independent layout table, and judge DMA sweeps against an external key rather than a test-local copy of production; make the weak `vecconv` negative assert its case-specific cause.
7. **Consumer contract gaps.** Add a runtime state-format/capability query, extend `docs/provider-ntsc.json` with state extent, supported boards, snapshot capability and a refusal sub-reason table, and expose a typed cartridge-refusal sub-reason. Refresh the libfuturo pin only after the current release publishes revision 17 / state 7.
8. **Documentation hygiene.** Fix the stale README status and trim it, reconcile PROJECT/STATE with git and the release, restore the reviewed sanitized `.planning/playtesting/` files from the archive branch, and reconcile stale branches and build outputs.

### Rejected or not applicable

- Cutting CPU vectors to "rebalance" coverage: the 260 `cpu.*` entries are one data-driven suite; make seam coverage visible instead.
- Treating libfuturo qualification as proof a game plays: it is generated-fixture qualification only.
- Importing reference-emulator source: the clean-room rule allows released binaries for triage only.
- Adding a dependency for any of the above: every adopted item uses existing code, the standard library or owned fixtures.

## On-track check (2026-12-10)

**Provenance.** The owner supplied a follow-up meta-analysis dated 2026-12-10,
written from planning records and git history only. This section records what
was verified against the repository, not the outside read's authority. It does
not change v15's owner-approved scope, existing stops, rights limits, budgets
or owner-decision gates.

**Verdict: on track with caveats.** Verified: v0.1.22 is published at source
`bc93e10` with ABI 1 / revision 17 / state format 7, 20 assets and an attested
receipt (`fd999f5d…`); the campaign is 128 PASS / 18 FAIL / 5 DRAW; the exact
candidate passed the full local workflow (704/704); the worktree is clean and
the v15 setup is committed. The outside read's delivery-cadence and
three-accuracy-milestones observations hold.

**High-signal takeaways.**

1. **Game-relevance evidence for the three v15 rows is thin.** No named game is
   linked to `$2007 Stress Test`, `Stale BG Shift Registers` or `ALE + Read` in
   the preparation or playtesting records. The strongest link is
   `Stale BG Shift Registers` through mid-frame rendering, which is the same
   area as the Marble Madness text-box probe. Keep v15's approved scope; add a
   cheap Marble Madness scene probe to Phase 34 acceptance so the accuracy work
   is tied to a named scene, and run the owner-local symptom triage when time
   permits.
2. **Committed vs proposed from the 2026-12-09 eight.** Committed in v15: the
   self-proving performance gate (PERF-01) and README/header drift (DOC-03).
   Proposed or trigger-gated: process brake, real-time/cadence conformance,
   owner-local symptom triage, claim ladder, oracle independence, consumer
   contract gaps, and branch/build cleanup. The consumer contract items are
   deferred by v15's explicit no-API-change bound; after v15, consider a
   consumer-facing capability/refusal milestone if host compatibility is the
   priority.
3. **Process brake adopted as standing guidance.** Repair a bookkeeping or
   evidence-transport failure inside the current step, never as a new
   prerequisite plan; keep `.planning` documents out of verification
   fingerprints. No code or requirement change.
4. **libfuturo pin is consumer-owned and may stall.** Its checkout pins v0.1.20
   (revision 10 / state 4); v0.1.22 is revision 17 / state 7 and refuses older
   state formats. A self-contained note is prepared at
   [LIBFUTURO-V0.1.22-CONSUMER-NOTE.md](LIBFUTURO-V0.1.22-CONSUMER-NOTE.md);
   relay it to the LibFuturo session. Nothing is missing on the Nesturbator
   provider path; the capability/refusal items are not committed.
5. **Symptom triage is prepared and partially classified.** The one-session
   checklist is at
   [SYMPTOM-TRIAGE-CHECKLIST.md](../playtesting/SYMPTOM-TRIAGE-CHECKLIST.md).
   It classifies the four owner symptoms as core, adapter conversion, host
   pacing or original behavior, and keeps raw media and private paths out of
   Git. **2026-12-10 update:** the owner still sees Mega Man 3 crowded/damage
   slowdown, and a public longplay shows the same behavior, so it is classified
   as likely original game-side slowdown, not a core fault. Shatterhand, scene
   wobble and audio tearing remain open.

**Decision the owner would need to make:** keep v15 as the approved PPU
rendering-reads milestone (recommended; it is already set up and bounded), or
swap it for a symptom-triage milestone if visible play quality is the higher
priority. No scope change is made by this check.
