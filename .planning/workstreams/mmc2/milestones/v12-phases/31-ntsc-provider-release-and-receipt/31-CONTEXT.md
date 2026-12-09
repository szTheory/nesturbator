# Phase 31: NTSC provider release and receipt - Context

**Gathered:** 2026-11-19 (recovery follow-ups: 2026-11-20, 2026-11-21)
**Status:** Ready for recovery replanning

<domain>
## Phase Boundary

Publish one coherent Nesturbator patch release that aligns the human-readable
NTSC provider and DABG gameplay guides with the machine profile, accurately
describes the bounded MMC2 mapper 9/submapper 0 capability in libretro
metadata, and produces a fresh publisher receipt bound to the exact published
package. The existing licensed DABG scenario remains the only gameplay route.
This phase does not change emulation behavior, the public API/ABI, or native
state format; it does not establish LibFuturo installed-consumer, NES-host,
gameplay, or Playstead acceptance.

</domain>

<decisions>
## Implementation Decisions

### Published package identity
- **D-01:** Publish a new patch package because the immutable v0.1.14 archives contain stale provider/gameplay prose and an `.info` description that omits MMC2. A receipt overlay alone cannot repair those packaged claims. Release Please determines the actual version; v0.1.15 is expected from current v0.1.14 main. — **Reversibility:** one-way — Once published, the archive and tag are immutable; later changes require another version.
- **D-02:** The contract remains ABI 1, behavior revision 10, state format 4, and NTSC-only, unless freshly revalidated live main has moved and a compatibility review requires a different evidence-based value.

### Licensed gameplay scenario
- **D-03:** Use the existing DABG source/ROM route only. Keep its manifest identity, Zlib license, notice, permitted-use terms and restrictions together. Do not add a game or reopen Nesteroids without new source-to-ROM evidence.
- **D-04:** Preserve the existing bounded sequence and predicates: meaningful gameplay state, right-input-caused player movement, visible native-pixel response, and non-silent gameplay PCM, with the existing no-input/Start-only controls. Do not add host, battery-restart, snapshot, PAL, physical-device or wider title claims.
- **D-05:** The DABG route is candidate evidence until the new release receipt binds its exact profile, guide, source, ROM, rights, notice and package identity.

### MMC2 metadata contract
- **D-06:** Update the `.info` description to list MMC2 only as the supported NES 2.0 mapper 9/submapper 0 profile, with its bounded profile exclusions preserved. Do not claim broad mapper 9, MMC4, Punch-Out!!, hardware correctness or silicon validation.
- **D-07:** Extend the existing `libretro.info_claims` and self-test controls for the bounded MMC2 clause and a broadening/omission mutation. Reuse that CTest target rather than add a separate lane or duplicate parser.

### Source, acceptance and release
- **D-08:** Revalidate live Nesturbator `main` and build in a clean isolated Phase 31 worktree from that exact head. Preserve the dirty Phase 28 checkout and every existing candidate worktree; never treat the current local provider JSON (revision 18/state format 7) as the v0.1.14 release baseline.
- **D-09:** Run cheap source/metadata/profile/receipt consistency checks before the unchanged standard local workflow. Run the existing required campaigns on the same candidate, within the 30-minute project ceiling and stricter configured limits. Deliver through the normal reviewed PR, candidate CI, resulting-main CI, release PR CI, tagged-release CI and artifact verification.
- **D-10:** Before the receipt gate, statically preflight the real post-merge GitHub CI evidence reader against merged-run records, including the case where a merged run has an empty `pull_requests` list. Verify exact checkout paths, argv, working directory, receipt output root and source/evidence bindings before reserving a new attempt. Retrieve the DABG rights text once with its 60-second cap and no retry.
- **D-11:** The receipt is a new post-publication one-shot with a fresh attempt identity, exact invocation, limits and terminal-stop behavior in its reviewed plan. Plan 62/63 and all earlier receipt artifacts, identities, authorizations and allowances remain terminal and cannot be reused. Direct approval of the exact reviewed plan is required before invoking this new one-shot; failure is terminal and does not permit retry.
- **D-12 (follow-up, 2026-11-20):** Keep the legacy reset observer as the default for existing local and hosted candidate/main calls. Prepare revised Plans 31-03 and 31-04 with explicit Phase 31 local and hosted candidate/main dispatch routes, offline controls that prove the old routes still require their historical reset identity, and a separate clean Git directory for the normal candidate push so the installed hook sees only relevant local-only commits. The new hosted route must retain exact title and evidence checks. Plan 31-04 must reuse the exact pre-merge main proof because the title reader needs the Release Please PR open; missing or changed proof is a stop, not a post-publication retry. The owner approved preparing this scope; changing the source and rerunning acceptance require direct approval of the revised plan's exact contents.

### Provider receipt control recovery
- **D-13:** Keep one `provider.receipt.controls` CTest entry with its existing 15-second timeout and every current control. Do not raise the cap, split the test into multiple independently timed entries, remove assertions, or add a dependency or CI lane. Splitting would change the single invocation's aggregate budget.
- **D-14:** Plan a test-only runtime reduction. Keep the complete valid receipt for positive and late-stage archive/checksum/attestation controls, and use smaller stage-specific inputs for negative cases only when they still pass all preceding guards and reach the intended error independently. Make the wrong-checkout child exercise the production release-stage guard without rerunning the entire release-reader control suite first. Require an actual nonzero child exit, the exact rejection, unchanged input evidence, and the existing closed transport; a timeout string must not count as the expected failure. Mark this one test `RUN_SERIAL` to avoid concurrent CTest load on the four-job CI presets, then inspect the full-workflow timing to account for its scheduling cost.
- **D-15:** The discussion authorizes recovery planning only. The new plan must be independently reviewed and directly approved before source edits or another hosted check. It may propose one PR-head CI run on a new, changed head with the existing 30-minute workflow ceiling and all per-test limits. Run 44805689334 remains terminal and spent; do not retry that head, merge while required CI is failed, or start receipt/rights work. After approval, run a cheap source/diff and CTest registration/timeout preflight, the focused control, then the approved local workflow before the one new hosted attempt.

### Retained proof-log inventory recovery

- **D-17:** Plan one fresh, bounded recovery for the three historical log pins in D-16. Check the exact paths established by saved provenance and the original log writers first. If a pin remains unresolved, inspect only an explicit list of retained raw-log or capture directories supported by that provenance. Inspect files with different names only within those declared stores. Exclude source, test, Git, package, ROM and unrelated build trees. Freeze the roots, depth and file eligibility before the attempt. Report a miss only within the named stores after completing the prescribed inspection for that row. If the provenance leaves a plausible retained store unaccounted for, keep the fallback closed.
- **D-18:** Validate the actual inventory command on disposable synthetic files before reserving an evidence window. Exercise exact paths, an alternate filename in a declared log store, unrelated text and build trees, missing stores, symlinks and nonregular entries, blocked traversal, exact digest matches and misses. Verify supervised UTC and monotonic command timing, the first candidate and byte cap crossings, and that the command touches no subsequent candidate after a crossing. Bound total entries visited as well as admitted files and bytes so excluded entries cannot create another unbounded walk. Record absent stores, safe exclusions and traversal failures distinctly. If an expected path or required store cannot be safely inspected, or any budget is exceeded, stop with an inconclusive result and keep the fallback closed.
- **D-19:** Preserve the 31-05 stop and the other expired windows. The new plan must use fresh scratch, name exact commands and limits, and receive independent review and direct approval before inspecting real evidence. Use the prior 120-second inventory, 1,024-candidate and 512 MiB caps as ceilings for planning. Preserve D-16's byte-first rule. Only a completed scoped miss permits a separately labeled supplemental observation for that row, using the exact run, attempt, job, check, PR, source, event ordering and parsed log claims. Prefer a retained raw response with independently verified provenance. Preserve spent requests and keep the PR 76 association exception limited to its previously approved run. Prior evidence and digests stay immutable. Reader and archive checks still require direct approval of the frozen dossier. Receipt, rights and overlay remain separately gated.

### Synthetic preflight recovery

- **D-20:** Reuse the inventory evaluator from the 31-06 retest from a fresh, private scratch copy with a verified digest. Plan the smallest control-harness change that gives each invocation exclusive probe, fixture, result, journal and diagnostic paths derived from its own result directory. Preserve canonical interpreter identity across the launcher, child and journals. Retain both old attempts as diagnostic evidence.
- **D-21:** Before starting a new synthetic session, check the concrete initial and retest argv, working directories, and artifact paths against their actual producer and reader code. Require the capability directory for each invocation to be absent, contained and distinct from the other, including when the first attempt's artifacts exist. Check that the outer deadline bounds both attempts and that timeout cleanup reaches every owned child group. Accept a fresh result only when the capability probe, all inventory cases, command and script bindings, timing and cleanup checks pass together and the supervisor records a clean terminal result. The plan may propose one fresh shared 120-second synthetic session with at most one diagnosed retest inside it.
- **D-22:** Scope the new plan to the three existing v0.1.15 proof logs and preparation of a reviewable delivery dossier. A successful synthetic result and direct approval of the exact independently reviewed plan are prerequisites for a fresh 900-second preparation window, with the existing first-120-second inventory subwindow, 4,096 visits, 1,024 candidates and 512 MiB ceilings. Carry forward the frozen stores, row-specific request limits and evidence rules from D-16 through D-19 and 31-06. Preserve the terminal 31-03, 31-05 and 31-06 attempts. The reader and archives remain behind separate approval of the exact dossier and its existing limits. Plan 31-04 stays blocked until independently verified delivery evidence supports a reviewed dependency change. Receipt, rights and overlay keep their separate gates.

### Launcher directory recovery after 31-07

- **D-23:** In a fresh private scratch copy, have the shared launch producer create `owned-launches` explicitly with mode `0700` after the caller checks that its attempt outputs are absent. Check directory type, ownership, containment, owner access and private permissions at creation and before reuse, then create the per-launch leaf exclusively. Use the existing canonical path and private directory checks where they fit. Reject links and unsafe existing paths before opening launch files or starting a child. Preserve the reader's authority, descriptor, deadline and cleanup checks.
- **D-24:** Before the next formal one-shot, compare the actual parent and child paths, permissions and when each path must exist across initial, retest, nested inventory and preparation launches. Propose a bounded disposable development check of the corrected producer and reader with a closed transport. Cover positive admission with the ordinary process umask, rejection of an unsafe existing parent before child dispatch, and retest isolation when initial diagnostics remain. Use the exact harness and verifier paths in the formal preflights and pin their bytes for subsequent stages. The fresh synthetic session must prove the capability probe, all retained inventory cases, strict deadlines and cleanup together. Saved partial passes support diagnosis.
- **D-25:** Add one recovery plan after completed 31-02. One independent review and subsequent direct approval of the exact new plan can cover its ordered disposable checks and conditional evidence preparation. Carry forward the 20-second launch and writer preflights, one shared 120-second synthetic session with at most one diagnosed retest, and one conditional 900-second preparation window with D-22's limits and existing request restrictions. The plan must specify a finite, separately accounted local development allowance before the formal windows. Formal failures remain terminal under their existing rules. Keep 31-07 and earlier halts terminal. Observations still follow D-16 through D-19 and preparation ends at the reviewed dossier or a terminal stop. The next step is planning. The reviewed dossier, receipt, rights and overlay retain their existing approval gates.

### the agent's Discretion
- Choose the smallest implementation and test edits that fit the exact-main patterns. Prefer extending the existing provider/profile, receipt and `.info` contract checks. Keep one-off preflights local unless recurring independent value is demonstrated.
- Resolve routine release metadata and commit details through the repository's existing tooling. Do not force a version value outside Release Please.
- For this recovery, use compact per-case fixtures only where they preserve the same independent rejection proof; do not trade away the single 15-second boundary or any current control.

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.** The
mainline files must be read from the freshly revalidated isolated worktree;
the current dirty Phase 28 copies are not the source baseline.

### Milestone scope and limits
- `.planning/workstreams/mmc2/ROADMAP.md` — Phase 31 goal, success criteria, requirement mapping and release boundaries.
- `.planning/workstreams/mmc2/REQUIREMENTS.md` — six provider, receipt, delivery and ownership requirements.
- `.planning/workstreams/mmc2/STATE.md` — selected workstream state, exact-plan approval gate and preserved stops.
- `.planning/workstreams/mmc2/milestones/v12-MILESTONE-CONTEXT.md` — v12 opening evidence and alternatives.
- `.planning/VERIFICATION-POLICY.md` — local workflow, receipt preflight, CI efficiency, release and no-retry rules.
- `.planning/DISCUSSION-POLICY.md` — bounded review and adversarial synthesis policy.
- `AGENTS.md` — clean-room, source/worktree, testing, versioning and release requirements.

### Exact released contract and game evidence
- `docs/provider-ntsc.json` — machine profile; read from tag/main at `bf9aacb3244ea40b2c2afb62651ef063c7452c1f`, not the local dirty revision-18/format-7 copy.
- `docs/provider-ntsc.md` — provider contract prose to reconcile with the machine profile and release identity.
- `docs/nrom-gameplay.md` — source mapping, bounded DABG input route and observable gameplay predicates.
- `tests/roms/manifest.txt` — admitted DABG source, ROM digest and license identity.
- `THIRD-PARTY-NOTICES.md` — exact Zlib notice, permitted uses and restrictions to bind and link.
- `.planning/seeds/SEED-261009-zs2-single-game-playability-check.md` — meaningful-start, game-progress, responsive-input, visible-output and audio predicates.

### Existing automation and package delivery
- `libretro/nesturbator_libretro.info` — installed RetroArch metadata to update narrowly.
- `tests/cmake/info_claims.cmake` and `tests/CMakeLists.txt` — existing `.info` claim parser, positive/negative controls and CTest registration; extend the existing contract rather than add a parallel test lane.
- `tests/cmake/provider_profile.cmake` — current provider facts and drift-control checker.
- `tests/cmake/provider_receipt.cmake` — provider release/receipt gates, output bindings and controls; inspect exact-main version before planning an invocation.
- `tests/cmake/provider_receipt.cmake` at PR 77 candidate `4f2734a39b768aa9b4cfc211d2a8a8324b2ec59c` — `pr_receipt_controls`, `pr_release_reader_controls`, and the wrong-checkout child path implicated in the timed-out self-test.
- `tests/CMakeLists.txt` at the same candidate — the single `provider.receipt.controls` registration and 15-second timeout. The CI preset runs four test jobs.
- `docs/releases.md` — release Please, candidate/main/release CI and artifact-publication process.
- `phases/31-ntsc-provider-release-and-receipt/31-03-BLOCKER.md` — failed preflight, route diagnosis, push-hook scope and approved repair planning boundary.
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-03-REPAIR-PR-CI-FAILURE.md` — terminal PR 77 CI failure, per-platform results, and spent-run stop.
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-03-EXECUTION-RESUME.md` — current continuation record and pending discussion disposition.

### Current public targets
- `https://github.com/szTheory/nesturbator/tree/bf9aacb3244ea40b2c2afb62651ef063c7452c1f` — latest public Nesturbator main and v0.1.14 tag as checked on 2026-11-19.
- `https://github.com/szTheory/libfuturo/tree/fa1908a9831354cb325f9480be0559d7c5dca687` — current consumer direction; no installed NES acceptance is claimed.
- `https://github.com/szTheory/libfuturo/blob/fa1908a9831354cb325f9480be0559d7c5dca687/docs/nesturbator-seams.md` — current published consumer seam evidence and its limitations.

### Post-release proof-log recovery
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-03-EXECUTION-RESUME.md` — current post-merge gates, missing proof paths, expired window and next action.
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-03-PLAN.md` — reviewed reader and archive scope, exact identities, limits and no-retry boundary.
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-04-READER-REPAIR.md` — approved earlier PR-association substitution and supplemental reader contract.
- `build/phase31-reader-repair-01/preflight/reader-preflight-summary.json` — immutable preflight result showing missing pinned checkout log and mismatched current response digest.
- `build/phase31-reader-repair-01/preflight/log-captures/attempt-02/job-136366665365.log` — current captured response; its parsed checkout SHA is useful evidence, but the new digest does not restore the old pin.
- `build/phase31-evidence-repair-01/release-evidence.json` — frozen pre-merge evidence and original checkout/title log digests; do not edit.
- `build/phase31-reader-repair-01/source/tests/cmake/provider_receipt.cmake` — exact reviewed reader candidate; use this copy to understand the verifier, not the dirty root checkout.
- [GitHub job-log API](https://docs.github.com/en/rest/actions/workflow-jobs) — describes the downloadable plain-text job log and expiring download link.
- [GitHub Actions log retention](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/enabling-features-for-a-repository/managing-github-actions-settings-for-a-repository) — describes configured log retention; it does not promise a later response will reproduce an earlier byte stream.

- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-05-SUMMARY.md` and `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-05-RESUME.md` — terminal inventory result, preserved limits and current handoff.
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-05-PLAN.md` — historical pin and dossier contracts to carry forward into a fresh reviewed plan.
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-RESEARCH.md` — existing source and API analysis. Its 31-05 inventory direction is superseded by D-17 through D-19.
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-06-PLAN.md` and `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-06-REVIEW.md` — reviewed inventory, timing, proof and reader-dossier contracts carried forward within D-20 through D-22.
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-06-SUMMARY.md` and `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-06-RESUME.md` — saved synthetic outcomes, terminal stop and planning handoff.
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-07-PLAN.md` and `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-07-REVIEW.md` — prior launch, deadline, writer and preparation contracts for the recovery planner.
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-07-SUMMARY.md` and `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-07-RESUME.md` — retained launch failure, scratch identity, evidence hashes and current handoff.
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-08-PLAN.md` — exact prior source pins and limits; its approval is terminal and does not authorize another timed attempt.
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-08-SUMMARY.md` and `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-08-RESUME.md` — failed disposable-control admission result, verified cleanup and current recovery handoff.
- [Python `Path.mkdir` contract](https://docs.python.org/3.14/library/pathlib.html#pathlib.Path.mkdir) and [Python `stat` mode checks](https://docs.python.org/3.14/library/stat.html#stat.S_IMODE) — directory creation and validation semantics.
- [Python 3.14 `shutil` documentation](https://docs.python.org/3.14/library/shutil.html) — exact-file copying, destination replacement, and symbolic-link behavior relevant to disposable fixture construction.

### Plan 31-09 continuation
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-09-PLAN.md` — reviewed, expired execution scope and ordered remaining gates; its old approval cannot be reused.
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-09-RESUME.md` — terminal workflow cap, preserved private staging, newline-literal defect and unstarted stages.
- `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-10-PLAN.md` — dependent reader/archive plan and separate dossier approval gate.
- `.planning/PRODUCT-ROADMAP.md` — current RM-017 provider direction; RM-015 remains conditional on native/source evidence of a core fault.
- [Python 3.14 string escape sequences](https://docs.python.org/3.14/reference/lexical_analysis.html#escape-sequences) — `\\n` produces a backslash and `n`, while `\n` produces a line feed.
- [Python 3.14 `json.loads`](https://docs.python.org/3.14/library/json.html#json.loads) — parse the disposable writer output to verify valid JSON after byte-level checks.

</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
- The saved 31-06 synthetic supervisor, inventory command and controls are available by the scratch identity in `31-06-SUMMARY.md`. The retest's inventory cases provide a verified starting point for a fresh, source-bound whole-session check.
- The saved 31-07 `supervisor.py` has the shared `run_owned` producer, `validate_attempt_layout` and `validate_control_admission` consumers, and canonical and private-directory helpers. The retained preflight and preparation sources identify the real call sites and the order in which outputs may appear.
- `tests/cmake/info_claims.cmake` already parses and validates `.info` claims and has a self-test suite. Extend it with bounded MMC2 positive and omission/broadening controls.
- `tests/cmake/provider_profile.cmake` already compares provider facts to public API/profile inputs and has offline drift controls.
- `tests/cmake/provider_receipt.cmake` already handles package identities, CI/release evidence, rights checks, relocated-package replay and receipt output; use its exact-main interface after static path/API preflight.
- The PR 77 candidate's `pr_receipt_controls` composes dispatch, reset/run-selection, scratch ownership, offline ancestry, receipt/right checks, checksum checks and hosted-reader controls in one CMake script. `pr_d46_controls` also calls `pr_release_reader_controls`; its wrong-checkout child currently repeats the broader reader suite before the production rejection. Preserve all these independent controls while avoiding duplicate setup.
- `pr_release_reader_fixture_use_transport` provides a closed test transport. Keep it installed around the production reader call and fail on any unexpected request.
- `tests/CMakeLists.txt` already uses `RUN_SERIAL` for selected hosted-evidence controls; CTest's `RUN_SERIAL` property can serialize this single target without changing its name or timeout.
- `tests/roms/dabg.nes` and its pinned source mapping supply the existing game-state, movement, native-pixel and PCM evidence.

### Established Patterns
- Existing CTest tests and their `self_test` modes provide recurring metadata and receipt regression controls; prefer those over a new generic framework or CI lane.
- Published package content is immutable. Post-publication receipt evidence is an overlay and must identify the exact tag, candidate, resulting main, release source, archives, checksums and attestations.
- Full workflow and package checks must remain bound to one exact candidate, and all rights/notice evidence remains source- and digest-bound.

### Integration Points
- `.info` metadata is copied into the libretro package, so source metadata, its checker and package-content verification must agree.
- Provider prose, machine profile, DABG guide, rights notice, receipt overlay, CI identities and package archives form one release-bound provider record.
- The current original checkout is dirty and on Phase 28. Only the isolated Phase 31 worktree from revalidated live main is an implementation source.
- The preflight exposed that the legacy reset observer also intercepts Phase 31's intended local and hosted candidate/main modes. Preserve that observer unchanged; new explicit modes may reach the existing acceptance and hosted validators only after checking the Phase 31 base, forbidding legacy reset/observer inputs, and requiring title proof on hosted stages.
- The retained macOS Intel log for run 44805689334 records a 15.05-second timeout before the final control marker. Its internal markers show about 4.4 seconds across reset/run-selection controls and about 6.7 seconds in receipt/rights controls before checksum controls; ancestry setup itself is about 0.25 seconds. ARM64 and Windows passed but close to the cap. Use these as diagnosis, not a successful Intel result.
- The exact reader candidate binds checkout logs to the parsed checked-out commit and records the raw-log digest. Its title-log validator requires the retained raw file at the pinned path, the pinned digest, and a successful parse. Missing or changed bytes therefore block these proofs; a new digest must be recorded as a new observation, not substituted into the frozen input.
- The Plan 31-08 harness creates a separate `control-output` root but does not seed the four production files that `validate_control_admission` checks there. The child rejected the disposable fixture at `inventory.py`; this is a fixture-closure failure, not evidence of changed emulator or production behavior.
- The pinned source package is the reusable source for a fresh private fixture. Seed only `inventory.py`, `control.py`, `supervisor.py`, and `owned-launch.py`; verify the materialized paths, regular-file and owner status, non-symlink status, and exact hashes before dispatch. A name-only declaration or placeholder files do not establish the fixture the actual reader sees.
- The saved result reports 0.592 seconds of checker time and `deadline_met: true`; the selected workstream STATE and resume mark the overall 60-second authorization spent. Keep both records intact. Any later plan must distinguish its supervising allowance clock from child/script elapsed time and cannot infer unused authority from the child result.
- Control initial/retest admission, preparation launch wrappers, security rejection cases, the wrong-owner predicate, and saved development verification remain unproven. Formal preflight, the 24-case synthetic session, writer preflight, and the conditional evidence-preparation window did not start. The result records that a wrong-owner fixture was not representable without privilege and the predicate was not verified; preserve that limitation.
- Plan 31-09's saved private stage contains `development.py` newline literals at lines 65, 551 and 565 that would emit literal backslash-plus-`n` bytes. Static Python parsing passed and would not detect this semantic error. Hash checks over markers made from those same literals are not an independent oracle; exercise the actual writer on disposable inputs and check exact output bytes and parsed object shape.

</code_context>

<specifics>
## Specific Ideas

The exact v0.1.14 release and main share commit `bf9aacb...`, but the release
machine profile is revision 10/state format 4 while the bundled human guides
still say v0.1.12/revision 9/state format 3. A receipt-only overlay cannot make
the old archive coherent. The DABG scenario already supplies the needed user
behavior evidence; no new route is needed. LibFuturo main remains
`fa1908a...`, and its installed consumer, host and gameplay acceptance stay
downstream-owned.

</specifics>

<deferred>
## Deferred Ideas

- LibFuturo installed-consumer, NES-host and gameplay acceptance, and Playstead integration, remain in the consumer's workstream.
- RM-015 remains conditional on bounded native/source evidence confirming a core fault; scoped maintenance is the smaller fallback.
- Additional mapper/title, PAL, hardware, battery-restart, snapshot or performance claims are outside Phase 31.

### Reviewed Todos (not folded)
- `2026-10-26-add-reproducible-owned-property-tests.md` — unrelated state/loader properties; this phase changes metadata and release evidence only.
- `2026-10-26-make-runner-signal-checks-deterministic.md` — unrelated signal ordering/latency coverage; no runner signal behavior changes here.
- `2026-10-26-evaluate-scoped-nightly-mutation-testing.md` — independent nightly tooling proposal; no mutation-testing need is demonstrated by this release correction.

</deferred>

---

*Phase: 31-ntsc-provider-release-and-receipt*
*Context gathered: 2026-11-19; recovery follow-up: 2026-11-21*

## Post-release reader recovery context — 2026-11-20

GitHub's successful PR 76 CI attempt record no longer includes a `pull_requests`
entry after merge, and the prior pre-merge evidence does not preserve that run
association. Read-only commit-associated-PR and PR-detail queries verify the
merged PR's head, base and merge identity. Any use of these records to identify
the CI run is an explicitly approved evidence substitution, not a recovered
historical field.

The bounded repair addendum is
[31-04-READER-REPAIR.md](31-04-READER-REPAIR.md), independently reviewed at
SHA-256 `6e90532cde7cfee6859719861528d910fd26036800b39f3c59e5d7ad75c9943f`.
It keeps candidate PR matching strict, adds a typed merged-release fallback,
requires passing attempt-2 checks to have completed before merge, and limits
evidence production to one supplemental reader result plus package checksum
and attestation checks. A release-neutral source PR may merge only after its
no-new-version safeguards and required CI pass. The addendum does not authorize
receipt or rights work. No implementation or retry has started.

CI efficiency review found Release at about 13.5 minutes and Nightly at about
14 minutes; the Nightly randomized suite is the longest job and remains useful
coverage. No quality-preserving check removal or caching change was supported
by current evidence. Project instructions and the verification policy now
require timing/failure review after CI and describe targeted `act` replay for
workflow behavior that act can reproduce. Hosted release checks, attestations,
permissions and GitHub API evidence remain hosted-only.

## Provider receipt control recovery discussion — 2026-11-20

The selected recovery domain is the existing test's runtime. Preserve its one
CTest registration, every assertion and its 15-second timeout. The strongest
test-only approach is to stop the wrong-checkout subprocess from rebuilding and
rerunning the whole reader-control suite before exercising the production
release-stage rejection, and to shrink fixtures only for negative cases that
fail before later receipt checks. Keep each negative mutation separate, retain
the full positive fixture and late-stage archive/checksum/attestation cases,
verify evidence immutability and closed transport, and reject a timed-out child
as a test failure even if it emitted the expected diagnostic first. Use
`RUN_SERIAL` for this target as a scheduling safeguard; verify its cost in the
full-workflow timings. Splitting the test into multiple entries would give the
subtests separate clocks and is outside this recovery direction.

The review group covered CMake/test performance, CI/evidence recovery, and an
adversarial clean-room and failure-mode pass. The implementation review found
repeated whole-receipt parsing; the CI review proposed splitting the tests, but
the adversarial review rejected that option because it expands the aggregate
time allowance. The selected narrow child path and compact early-exit fixtures
retain the validator's production path and all existing controls. Official CMake
documentation confirms that `execute_process(TIMEOUT ...)` reports timeout as
a string in `RESULT_VARIABLE`, which must not be accepted as a normal expected
failure.

No source edit, test, new PR-head run, merge, receipt or rights operation is
authorized by this discussion. Plan the recovery in a new, exact reviewed scope;
the failed run and the spent allowance remain terminal.


## CTest discovery interpreter recovery — 2026-11-20

Before spending the approved focused tests, local workflow, or changed-head CI
allowance, CTest discovery exposed one exact command mismatch. The same 702
test names and all properties match after the planned RUN_SERIAL addition, but
hygiene.push_format.controls resolved Python 3.9.6 at /usr/bin/python3 in the
retained baseline and Python 3.14.4 at /opt/homebrew/bin/python3 in the fresh
candidate clone. Both are selected through NESTURBATOR_PYTHON in
tests/retroarch/CMakeLists.txt.

Recommendation: use the retained /usr/bin/python3 only for this candidate
clone's local qualification, then make one fresh discovery capture and require
strict command, fixture, and cap equality apart from RUN_SERIAL. Normalizing
the executable difference would hide an actual runtime-version change; keeping
3.14.4 would leave the explicit discovery guard unsatisfied. This is a
local-only CMake cache correction, with no source or dependency change.

The exact recovery scope is in 31-03-DISCOVERY-RECOVERY-PLAN.md. No test,
build, push, hosted check, merge, supplemental reader, or artifact download
started after the mismatch. The mismatch and the full discovery captures are
preserved in build/phase31-receipt-controls-01/ctest-discovery-blocker.json
and the neighboring logs. Run 44805689334 remains terminal.

## Focused receipt assertion recovery — 2026-11-21

The corrected Python 3.9 discovery passed: the new candidate matches the
retained 702-test capture, with only the planned `RUN_SERIAL TRUE` property on
`provider.receipt.controls`. The one focused receipt test then failed in 1.248
seconds (CTest exit 8), below its 15-second limit. Its nested child exited
numerically with `1` and emitted the intended checkout mismatch: actual
`aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa`, expected merge
`82848618e4c5d0fbe376e39bfdd0886533848be3`. The assertion compared that full
sentence contiguously, but CMake line-wrapped the fatal diagnostic. The
production guard behaved as intended; the failure is in test output matching.
The failed logs and child marker are retained under
`build/phase31-receipt-controls-01/`.

Recommended correction: in the assertion only, normalize spaces, tabs and
newlines in captured child output before matching the exact diagnostic and its
two hashes. Keep the numeric nonzero-result check, timeout rejection, closed
transport, marker, input-evidence SHA and cleanup unchanged. CMake 3.25
documents both line wrapping for non-indented warning/error paragraphs and
the whitespace escape characters supported by its regex commands:
[message](https://cmake.org/cmake/help/v3.25/command/message.html),
[string](https://cmake.org/cmake/help/v3.25/command/string.html).

The current exact plan allows one focused receipt-control attempt and says
failed/consumed attempts stay spent. Its failed invocation is terminal; do not
run the fingerprint check, full workflow, push or hosted CI under that plan.
A fresh reviewed scope is required to make the narrow assertion correction,
create a new candidate, preflight it, and authorize one fresh focused attempt
on that changed candidate. If it passes, only the already approved, unspent
Plan 31-03 checks may resume. No extra hosted run, receipt/rights action, or
retry of the original failed attempt is proposed.

## Owner direction update — 2026-11-21

After approving the exact assertion recovery plan, the owner directed that
bounded local test attempts and diagnosed retests within an authorized task do
not require another approval. Before each scarce or long run, use the cheapest
independent sanity checks; for nontrivial failures, use a small parallel review
fan-out and synthesize against the raw evidence. After a run, inspect exact
candidate, output, markers, timing and cleanup. Before a CI push, complete the
local checks that can run against the exact candidate. The owner also requested
identifiable Docker resources and cleanup of only task-owned images, volumes,
containers and networks.

The assertion recovery plan was updated accordingly and independently reviewed
at SHA-256 `48609cd04537786223a151bf9dec66ee81fcbe61f8cebe639adcfa211ecc3476`.
It bounds receipt-control recovery to three invocations total including the
spent original, other local checks to two attempts each, and full local
workflows to two attempts. All exact per-test, child, resource and workflow
caps remain; the old PR-head run and its window remain terminal.

## Post-merge proof-log recovery — 2026-11-21

The PR 77 correction merged at `aafa16f62a06f5cdadd70e504e95639bb2f5f0c5`.
Its Release no-publication check, resulting-main CI and Nightly passed on that
exact tree. The shared 02:48:26–03:18:26 UTC window expired before the
supplemental reader or archive download started. The earlier PR 76
run-association substitution remains approved as recorded above; this
follow-up does not reopen that settled decision.

### Decision D-16

First look for byte-identical copies in the already retained evidence stores.
Do not treat a later GitHub response as restoration unless its bytes match the
original pinned digest. If the exact copies cannot be found, prepare a
separately reviewed evidence route that treats any current log bytes as a new
observation with their own digests and independent identity checks. The owner
selected a separate supplemental record, leaving
`build/phase31-evidence-repair-01/release-evidence.json`, the original log
digests and the failed observation unchanged.

The scoped inventory found that
`build/provider-ci-checkouts/job-136366665365.log` is absent. Its frozen digest
is `3b1965d8b17f7556c6346e718d57d57e2bd008a8261a2ad3f4758f1eec174db3`. The
current captured GitHub response is 193,502 bytes with digest
`63f3f41943217bf8e24f8e7dac22de43aa7ec203886969e3a57e194bb0815805`; it parses
to the expected tested checkout
`7e9cd0f1d891e2d44eeccf86fa62b57362398d09`, but it is not byte-identical to
the pinned log. The retained title logs for candidate run `44759036094`
attempt 1 / job `136366336884` and release-PR run `44763046663` attempt 1 /
job `136380310582` are also absent. Their frozen digests remain
`443af2913b584ddd107f41264e42093a1dc0b496320aff5e3b008ad156c92c8d` and
`f8d4e831e587631edf6a66c01bb0ef9b04580e73032f8ada4a37651d4a5187e7`.

Any fallback plan must keep the old evidence immutable and store changed or
recovered log captures in a separate supplemental record. It must identify
each exact run, attempt, job, check, workflow, PR and source/head/merge
identity; verify the checkout SHA and parse the title bytes against the
pre-merge title proof; and preserve the relevant run-before-merge ordering.
Retain both the old and new digests and clearly label which records are
historical pins and which are fresh observations. The release-reader and
archive checks remain one-shot and no-retry. Any mismatch, ambiguity or
timeout stops the route.

The existing 30-minute window is expired and is not renewed here. Run
`44805689334` remains terminal. This discussion authorizes planning only; a
changed proof contract needs a new exact plan, independent review and direct
approval before any reader invocation. It does not authorize an archive
download, receipt, rights lookup, source change or publication. Plan 31-04's
receipt, rights and overlay actions remain separately gated.

Official GitHub documentation describes job logs as plain-text downloads from
an API endpoint and a configurable retention period, but does not promise that
a later download reproduces the original bytes. This is why a new hash cannot
be treated as restoration. The review group recommended a bounded search for
exact copies first, then the separately reviewed supplemental-record route if
that search fails. The stronger stop-until-exact-bytes alternative remains
available if a future identity check cannot be satisfied.

## Disposable control-root recovery discussion — 2026-11-21

The owner selected updating this context and replanning after the discussion.
The discussion was limited to the terminal Plan 31-08 fixture failure; it did
not reopen the published release, historical proof-log decisions, receipt or
rights gates.

Three independent read-only reviews covered source/behavior, test/evidence,
and scope/limits. The saved harness constructs the `control-output` namespace
without placing the four files required by the actual `validate_control_admission`
reader at that root. The inventory parent/worker reuse case passed, the failed
control child was reaped, its scope reported cleanup, and the pinned source
package did not drift. The failed control admission and later unstarted
coverage remain visible in the [31-08 summary](31-08-SUMMARY.md).

### Decision D-26 — materialize and preflight the exact fixture

For a fresh reviewed recovery plan, populate the same private disposable root
that the child passes to `validate_control_admission` with exactly
`inventory.py`, `control.py`, `supervisor.py`, and `owned-launch.py` from the
hash-verified source package. Reuse one required-file tuple across the reader
and fixture seeder where that is a small local change. Keep an independent
preflight expectation for the exact four reviewed names so the seeder and
reader cannot make a missing shared entry self-validating. Create the target
files exclusively, and reject a noncanonical root, link, nonregular file,
wrong owner, missing entry, or digest mismatch before child dispatch. Then
keep the behavioral check that reaches the actual admission reader on both
initial and retest paths. The preflight supplements that reader test; it does
not replace it.

Prefer this source-seeded fixture plus a cheap check of the materialized root
over a static name-only manifest, dummy files, or copying the entire package.
The first two can pass without proving the actual reader's inputs; copying the
whole tree adds unrelated files and weakens fixture scope. Use existing Python
standard-library file operations with explicit source and destination checks;
add no package, CI lane, or generic fixture framework. Python 3.14 documents
that `shutil.copyfile` replaces an existing destination and follows source
symlinks by default, while `copytree` copies a whole tree. The seeding helper
must therefore validate regular non-link sources, keep destinations private
and absent, and verify copied bytes and ownership after seeding.

### Decision D-27 — preserve the stop and make clocks unambiguous

Plan 31-08's check remains terminal. The saved child result's 0.592-second
elapsed time does not renew or reopen the 60-second authorization that the
selected STATE and resume record as spent. Before any new timed work, require
a fresh exact plan, independent review, and direct approval. That plan must
record the supervising allowance start/end separately from child/script
monotonic elapsed time, keep a finite attempt count and all existing per-child
and stage limits, and stop before any later stage whose precondition failed.
Retain the existing security rejection, process cleanup, saved-verifier,
formal-preflight, synthetic-session and conditional evidence gates; none was
passed or started by the failed check. This discussion authorizes planning
only. Reader, archive, receipt, rights and overlay actions retain their
separate approval gates.

Keep wrapper changes local to fixture construction and its admission preflight.
Do not replace the existing launch path or remove independent controls merely
to shorten the harness. Preserve the explicit wrong-owner limitation rather
than claiming a passing owner-mismatch fixture that requires unavailable
privilege. No source edit, test, timed attempt, external request or release
operation was started during this discussion.

## Plan 31-09 continuation discussion — 2026-11-21

The owner delegated the context-handling and recovery recommendations. The
phase remains the Nesturbator-owned RM-017 provider handoff; the product
roadmap has no new consumer or emulator capability to add here. The saved
resume confirms the 30-minute Plan 31-09 execution window expired before any
timed invocation. The 20-second development allowance, formal preflight,
synthetic session, writer preflight and 900-second evidence preparation remain
unstarted. Delivery proof is still incomplete, and Plan 31-10 remains
conditional on a reviewed dossier and separate direct approval.

Three read-only reviews covered private source recovery, continuation scope
and resource limits, and adversarial evidence/security boundaries. They agreed
the old approval cannot restart execution after its window expired. The
strongest alternative was to leave delivery recovery halted because no new
execution permission exists; that preserves every stop but leaves the current
committed provider outcome open. The selected route continues planning with
one fresh, bounded plan while preserving all earlier results and approvals.

### Decision D-28 — repair only verified private staging

Keep the failed Plan 31-09 scratch and its source bytes unchanged as evidence.
Prepare a fresh private working copy only after confirming the saved package
pins and the narrowly scoped diff. Apply only the three newline-literal
corrections in the fresh copy. If the pins or diff do not match, rebuild the
stage from the hash-pinned Plan 31-08 package and reapply only the already
reviewed Plan 31-09 changes; stop on any unexplained difference. Keep the
existing canonical-parent, owner, private-mode, non-link and exclusive-output
checks. Use Python's standard library; add no dependency or maintained test
lane.

Before any timed stage, add a disposable preflight that calls the actual staged
JSON writer and checks the produced bytes contain LF line endings rather than
literal backslash-`n`, the records parse with `json.loads`, and their expected
object fields and marker content are correct. Static parsing alone is
insufficient, and a marker digest derived from the same malformed literal is
not an independent check. Python's official lexical reference confirms that
`\\n` is a literal backslash followed by `n`, while `\n` is ASCII LF.

### Decision D-29 — fresh continuation and preserved gates

Prepare one new continuation plan covering the private source correction,
disposable preflight and every unstarted Plan 31-09 stage in its existing
order. Do not modify the already reviewed Plan 31-09 bytes in place or run it
again under the expired approval. Preserve that plan and review as historical
evidence; make the new plan and its relationship to 31-09/31-10 explicit, and
reconcile the plan index and selected STATE before execution can be dispatched.
Require fresh independent review and the owner's direct approval of the exact
new plan before any timed command or evidence reservation.

Keep one new workflow window at or below the existing 30-minute ceiling. The
20-second development allowance remains unspent, but grants no permission
under the expired window; any use must be explicitly listed in the exact new
plan and limited to one invocation. Retain the existing 20-second formal
preflight, one initial-only 120-second synthetic session with no retest,
20-second writer preflight and one conditional 900-second preparation window
with its 120-second inventory subwindow. Preserve the 4,096-visit, 1,024
candidate and 512 MiB caps, existing request counts and per-command limits,
row-specific GET rules, typed evidence, process cleanup and terminal failure
behavior. A failed or late gate blocks every later stage.

The continuation ends with a reviewable delivery dossier. Reader/archive work
still requires separate review and direct approval of that exact dossier.
Receipt, rights, overlay and 31-04 remain separately gated; do not add
LibFuturo consumer work, emulator changes, CMake/CI work or a new dependency to
this recovery. No test, source change, timed call, external request or
delivery action started in this discussion.

## the agent's Discretion — Plan 31-09 continuation

- Use the smallest fresh private staging path that preserves the failed bytes
  and proves source/package identity; reconstruct from the pinned Plan 31-08
  package only if the saved staged pins or diff do not verify.
- Use a one-off standard-library preflight to check actual output bytes and
  parsed shape. Do not add a recurring test or dependency for this isolated
  preparation script.

## Deferred Ideas — Plan 31-09 continuation

None. The discussion stayed within the approved Phase 31 recovery scope.

## Published receipt reconciliation — 2026-12-07

The immutable [v0.1.20 release](https://github.com/szTheory/nesturbator/releases/tag/v0.1.20)
at source `939bfbed1c72586fa101959794b60039f31754e8` now carries the
release-bound provider receipt. The exact-source [release workflow](https://github.com/szTheory/nesturbator/actions/runs/47748491756)
passed required CI, archive verification, receipt generation, attestation,
upload and published-metadata checks. The receipt's public digest and the
package digest are recorded in the current workstream STATE. Immutable v0.1.15
and all earlier drafts remain unchanged.

Three independent read-only reviews covered phase acceptance and old-plan
scope, release/CI evidence, and the Nesturbator/LibFuturo ownership boundary.
They agreed that Phase 31's provider-side success criteria are met by v0.1.20.
The saved Nightly same-port test failure is outside required release CI; retain
it as a separate unresolved result and do not restart its terminal run.

### Decided autonomously

- [Release evidence] Q: Must Phase 31 continue the old v0.1.15 reader/archive recovery after a newer immutable release includes the required receipt? → Selected: No; reconcile Phase 31 against v0.1.20 and mark 31-09/31-10 superseded for this goal — the current success criteria require one exact published release with a receipt, and v0.1.20 supplies it. Preserve the old plans, expired window, failures and unspent allowance as historical evidence; do not invoke them.
- [Verification scope] Q: Does completing this release require another product release or a new CI run? → Selected: No, unless the read-only closeout discovers a concrete missing acceptance item — required PR, main and release checks already passed on the published source, and a docs-only milestone archive does not change the package.
- [Consumer boundary] Q: Does this provider receipt establish LibFuturo acceptance? → Selected: No; keep installed-consumer, NES-host and gameplay checks downstream-owned — this is the existing Phase 31 boundary and the receipt only binds Nesturbator release evidence.
- [Nightly failure] Q: Should the optional Nightly same-port failure block closeout or be restarted? → Selected: Preserve and report it separately without a retry — it is outside the release gate and restarting a terminal hosted run is not authorized.

### the agent's Discretion

- Use the existing release, receipt, CI and summary artifacts to reconcile requirement and roadmap status. Do not modify provider source, rerun tests or CI, or publish another release unless review finds a specific missing phase criterion.

### Deferred Ideas

- LibFuturo package pinning, installed-consumer checks, NES-host support and gameplay acceptance remain consumer-owned work. No shared checkout or source copy in LibFuturo is required by this provider phase.

## Receipt path clarification — 2026-12-07

The owner’s original task required the next normal release to carry a truthful
release-bound receipt, and the subsequent direction authorized continuing the
normal release path after CI passed. Immutable v0.1.20 now carries the generated
`provider-ntsc-release.json` asset. The receipt contains linked candidate,
main, release-PR and release-source GitHub run IDs and attempt numbers. It has
no separate top-level receipt `attempt` object. The release-source run was
captured as `in_progress` while that same workflow was producing the receipt;
the live GitHub run later completed successfully.

### Decision D-30 — use the normal release receipt as the phase delivery

For this phase goal, a receipt produced and uploaded by the normal release
workflow satisfies the requested publisher-side binding: release tag/source,
package identities and checksums, profile and guide configuration, DABG
verification scenario and rights/notices, and real CI run/attempt identities.
The direct owner authorization was for that normal release path. Do not claim
that a separate post-publication receipt invocation, top-level attempt object,
or exact-plan approval for a manual overlay occurred.

The old D-11 one-shot applies to its separately planned manual post-publication
overlay route. That route is not needed to put the required receipt on the next
release and is superseded for the current Phase 31 goal by the owner-authorized
release-asset route. Preserve D-11, its approvals, terminal attempts and all
old v0.1.15 stops unchanged as historical constraints; never use them to
authorize a later manual overlay. Do not alter or backfill immutable v0.1.15.

Update RECEIPT-01 and success criterion 5 to require a newly generated receipt
on the exact normal release, with `linked_ci` run/attempt identities that can
be checked against the live workflow records. Do not require a standalone
receipt-attempt object or manual-overlay approval for this release-asset
route. The release and receipt prove publisher-side evidence only; consumer
installation, NES-host and gameplay acceptance remain LibFuturo-owned.

No second product release is warranted: v0.1.20 already contains the receipt.
No new source tests, hosted CI, receipt attempt, overlay, push or publication
is authorized for the read-only closeout.
