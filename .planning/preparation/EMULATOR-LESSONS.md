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
