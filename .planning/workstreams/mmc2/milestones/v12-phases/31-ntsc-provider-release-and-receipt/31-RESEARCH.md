# Phase 31: NTSC provider release and receipt - Research

**Researched:** 2026-11-21
**Domain:** Python standard-library recovery controls, CMake/CTest release engineering, provider evidence
**Confidence:** MEDIUM

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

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
- **D-16:** First look for byte-identical copies in the already retained evidence stores. Do not treat a later GitHub response as restoration unless its bytes match the original pinned digest. If the exact copies cannot be found, prepare a separately reviewed evidence route that treats any current log bytes as a new observation with their own digests and independent identity checks. The owner selected a separate supplemental record, leaving `build/phase31-evidence-repair-01/release-evidence.json`, the original log digests and the failed observation unchanged.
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

### Latest disposable control-root recovery choices
- **D-26:** For a fresh reviewed recovery plan, populate the same private disposable root that the child passes to `validate_control_admission` with exactly `inventory.py`, `control.py`, `supervisor.py`, and `owned-launch.py` from the hash-verified source package. Reuse one required-file tuple across the reader and fixture seeder where that is a small local change. Keep an independent preflight expectation for the exact four reviewed names so the seeder and reader cannot make a missing shared entry self-validating. Create the target files exclusively, and reject a noncanonical root, link, nonregular file, wrong owner, missing entry, or digest mismatch before child dispatch. Then keep the behavioral check that reaches the actual admission reader on both initial and retest paths. The preflight supplements that reader test; it does not replace it.

  Prefer this source-seeded fixture plus a cheap check of the materialized root over a static name-only manifest, dummy files, or copying the entire package. The first two can pass without proving the actual reader's inputs; copying the whole tree adds unrelated files and weakens fixture scope. Use existing Python standard-library file operations with explicit source and destination checks; add no package, CI lane, or generic fixture framework. Python 3.14 documents that `shutil.copyfile` replaces an existing destination and follows source symlinks by default, while `copytree` copies a whole tree. The seeding helper must therefore validate regular non-link sources, keep destinations private and absent, and verify copied bytes and ownership after seeding.
- **D-27:** Plan 31-08's check remains terminal. The saved child result's 0.592-second elapsed time does not renew or reopen the 60-second authorization that the selected STATE and resume record as spent. Before any new timed work, require a fresh exact plan, independent review, and direct approval. That plan must record the supervising allowance start/end separately from child/script monotonic elapsed time, keep a finite attempt count and all existing per-child and stage limits, and stop before any later stage whose precondition failed. Retain the existing security rejection, process cleanup, saved-verifier, formal-preflight, synthetic-session and conditional evidence gates; none was passed or started by the failed check. This discussion authorizes planning only. Reader, archive, receipt, rights and overlay actions retain their separate approval gates.

  Keep wrapper changes local to fixture construction and its admission preflight. Do not replace the existing launch path or remove independent controls merely to shorten the harness. Preserve the explicit wrong-owner limitation rather than claiming a passing owner-mismatch fixture that requires unavailable privilege. No source edit, test, timed attempt, external request or release operation was started during this discussion.

### the agent's Discretion
- Choose the smallest implementation and test edits that fit the exact-main patterns. Prefer extending the existing provider/profile, receipt and `.info` contract checks. Keep one-off preflights local unless recurring independent value is demonstrated.
- Resolve routine release metadata and commit details through the repository's existing tooling. Do not force a version value outside Release Please.
- For this recovery, use compact per-case fixtures only where they preserve the same independent rejection proof; do not trade away the single 15-second boundary or any current control.

### Deferred Ideas (OUT OF SCOPE)
- LibFuturo installed-consumer, NES-host and gameplay acceptance, and Playstead integration, remain in the consumer's workstream.
- RM-015 remains conditional on bounded native/source evidence confirming a core fault; scoped maintenance is the smaller fallback.
- Additional mapper/title, PAL, hardware, battery-restart, snapshot or performance claims are outside Phase 31.

### Reviewed Todos (not folded)
- `2026-10-26-add-reproducible-owned-property-tests.md` — unrelated state/loader properties; this phase changes metadata and release evidence only.
- `2026-10-26-make-runner-signal-checks-deterministic.md` — unrelated signal ordering/latency coverage; no runner signal behavior changes here.
- `2026-10-26-evaluate-scoped-nightly-mutation-testing.md` — independent nightly tooling proposal; no mutation-testing need is demonstrated by this release correction.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| PROVIDER-01 | The published human-readable NTSC provider and gameplay guides agree with the machine profile and the exact release identity, including ABI 1, behavior revision 10, state format 4, region/content limits, frame/input behavior, native video, PCM cadence, load/refusal/reset behavior, and battery-memory boundary. | Align both existing guides against the exact-main profile and generated release identity; retain current contract/profile checks. [VERIFIED: .planning/workstreams/mmc2/REQUIREMENTS.md:24-26] |
| PROVIDER-02 | The existing admitted DABG scenario is reproducible from the pinned Zlib-licensed source and ROM identity, demonstrates a meaningful gameplay state, right-input-caused player movement, visible native-pixel response, and non-silent gameplay PCM, and includes required notices and permitted-use terms. | Reuse the pinned route and scenario evidence; receipt binding carries source, ROM, rights and notice identity. [VERIFIED: .planning/workstreams/mmc2/REQUIREMENTS.md:26-27] |
| PROVIDER-03 | The libretro `.info` metadata describes the supported board set and explicitly includes only the bounded MMC2 mapper 9/submapper 0 claim; an automated contract check detects future omission or unsupported broadening. | Extend the existing localized support check and self-tests, preserving the current MMC3 guard. [VERIFIED: .planning/workstreams/mmc2/REQUIREMENTS.md:28] |
| RECEIPT-01 | A new post-publication provider receipt binds the exact release tag/source, package archives and checksums/attestations, current profile and guide digests, DABG source/ROM/rights/notice, and the required candidate, main and release checks. The receipt uses a fresh attempt identity and does not reuse terminal Plan 62/63 authorization or artifacts. | Use the existing published receipt path only after release evidence is complete and preflighted; preserve the fresh one-shot stop. [VERIFIED: .planning/workstreams/mmc2/REQUIREMENTS.md:30-32] |
| DELIVERY-01 | The provider correction is built from freshly revalidated live Nesturbator main in a clean isolated phase worktree, passes the reviewed source-bound local workflow within project limits, and ships through the normal PR, required CI, resulting-main and release gates with exact package identity and verified artifacts. | Revalidate and pin source first; follow the existing CI/release path and bounded workflow policy. [VERIFIED: .planning/workstreams/mmc2/REQUIREMENTS.md:32-33] |
| BOUNDARY-01 | Release and receipt documentation identify these as Nesturbator provider-side results only; they make no LibFuturo installed-consumer, NES-host, gameplay, Playstead, hardware, broad mapper, ABI, state-format, or emulation-behavior claim. | Keep publication claims to provider evidence; no consumer or runtime work is required by this phase. [VERIFIED: .planning/workstreams/mmc2/REQUIREMENTS.md:34] |
</phase_requirements>

## Summary

Phase 31 has published v0.1.15, but DELIVERY-01 proof is incomplete. The latest recovery plan stopped in its first disposable development check: the child reached the actual admission reader, which rejected the root because the four required owned files were absent. The child was reaped, the source package did not drift, and the prior 60-second authorization is spent. No formal preflight, synthetic session, writer preflight, evidence window, reader/archive work, receipt, rights or overlay operation started. [VERIFIED: .planning/workstreams/mmc2/STATE.md:34-35,152-154; 31-08-SUMMARY.md:15-29,35-46; 31-08-RESUME.md:1-22]

**Primary recommendation:** Plan a fresh, exact recovery scope that seeds the same private disposable root passed to `validate_control_admission` with exactly `inventory.py`, `control.py`, `supervisor.py`, and `owned-launch.py` from the pinned source package. Add an independent exact-name and materialized-file preflight for canonical root, regular owned non-link source and destination files, absent destinations before exclusive creation, and source/destination digest equality; retain the real admission-reader behavior on both initial and retest paths. Record the new supervising allowance separately from child/script elapsed time, set a fresh finite allowance and attempt limit, and preserve all existing per-child/stage bounds, cleanup, no-retry, and later approval gates. This refresh supplies planning inputs only; D-27 requires independent review and direct approval before any new timed work. [VERIFIED: 31-CONTEXT.md:408-453; 31-08-PLAN.md:68-84,92-120,130-151; retained 31-07 source package `nesturbator-31-06-controls.24GZyiSr/supervisor.py`:178-190; retained 31-08 development package `nesturbator-31-06-controls.eZX49zyR/development.py`:221-258]

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Provider contract and scenario facts | API / Backend | Database / Storage | Public C API and scenario facts belong to the core; the JSON profile and receipt persist their versioned statements. [VERIFIED: docs/provider-ntsc.json@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:9-13,79-114] |
| Installed libretro board description | Browser / Client | CDN / Static | The host consumes the `.info` metadata, and the release packages it with the adapter. [VERIFIED: libretro/nesturbator_libretro.info@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:24; tests/CMakeLists.txt@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:2366-2389; docs/releases.md@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:168-172] |
| Release archives and publication identity | CDN / Static | Database / Storage | Assets are generated from the tagged source; receipt evidence stores exact tag, source and artifact identities. [VERIFIED: docs/releases.md@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:196-211; tests/cmake/provider_receipt.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:7240-7255] |
| CI and receipt evidence | Database / Storage | API / Backend | Existing receipt tooling reads hosted run/release evidence and writes a source-bound provider record. [VERIFIED: tests/cmake/provider_receipt.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:7240-7270; tests/CMakeLists.txt@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:2436-2444] |

## Project Constraints (from AGENTS.md)

- Keep to the three existing deliverables: C library, headless runner and libretro adapter; add no window, audio-device or input-device code. [VERIFIED: AGENTS.md:69-83]
- Keep implementation and tests owned in this repository; `libretro.h` is the sole vendored file; do not read or retain GPL/LGPL emulator source. [VERIFIED: AGENTS.md:80-90]
- Preserve integer-only deterministic core behavior and instance-owned state. This phase has no runtime/API/state-format change, so docs must not imply one. [VERIFIED: AGENTS.md:91-96]
- Keep ROM/BIOS bytes limited to fixtures listed in the manifest; reuse admitted DABG and add no content. Commits use the GitHub noreply identity and existing hygiene hook. [VERIFIED: AGENTS.md:84-87]
- Behavior changes require a test, README and public-header comment updates plus the standard workflow. Phase 31 is documentation/metadata/evidence only. [VERIFIED: AGENTS.md:93-96]
- Work from a clean isolated Phase 31 worktree at freshly revalidated live main. Preserve the dirty Phase 28 checkout and candidate worktrees. Use a reviewed PR and Conventional Commit title. [VERIFIED: AGENTS.md:97-113; phase context:36-40]
- Follow the verification policy: cheap checks first; preserve exact caps and no-retry stops; diagnose failures before any permitted retry; do not restart old campaigns or receipt attempts. [VERIFIED: .planning/VERIFICATION-POLICY.md:8-31,48-70,91-112; phase context:38-40]
- Local workflow and normal milestone PR/release path are within standing authority. The fresh post-publication receipt still needs direct approval of its exact reviewed plan. Do not interpret release authority as permission to restart a stopped run. [VERIFIED: AGENTS.md:169-178; phase context:38-40]

## Standard Stack

### Core

| Tool or module | Version / status | Purpose | Why standard |
|---------------|------------------|---------|--------------|
| CMake and CTest | Preset declares `"cmakeMinimumRequired": { "major": 3, "minor": 25, "patch": 0 }`; current probes reported CMake/CTest 4.4.3. | Configure, build, tests, packaging and offline contract controls. | Existing `ci` preset includes configure, build, test and package; preserve that standard workflow. [VERIFIED: CMakePresets.json@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:1-3,157-163; local probes 2026-11-19] |
| Git and GitHub CLI | Local probes: Git 2.41.0 and gh 2.101.0; gh authenticated. | Pin/revalidate exact source and gather hosted CI/release evidence through existing tooling. | Receipt and release checks already call Git and gh. [VERIFIED: tests/cmake/provider_receipt.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:7240-7270; local probes 2026-11-19] |
| Release Please | Existing repository workflow/configuration; Release Please determines the version. | Derive the patch release from accepted Conventional Commit titles and publish through the existing release job. | The repository documents this as its release owner; do not force a version. [VERIFIED: docs/releases.md@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:166-201; phase context D-01] [CITED: https://github.com/googleapis/release-please] |
| Provider/profile/receipt CMake scripts | Existing; no new package or framework. | Contract consistency, offline mutation controls, hosted evidence validation and receipt assembly. | Existing CTest registrations are the selected extension points. [VERIFIED: tests/CMakeLists.txt@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:2366-2391,2421-2444] |

### Supporting

| Tool | Purpose | When to use |
|------|---------|-------------|
| curl | Read-only GitHub source/API checks. | Narrow research or identity reads; no binary or ROM downloads. [VERIFIED: local probe 2026-11-19] |
| Existing CTest controls | Exercise metadata mutation and offline receipt-reader cases. | Use the existing info self-test for MMC2 omission/broadening and receipt controls for the real merged-push reader shape; no new lane. [VERIFIED: tests/CMakeLists.txt@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:2370-2391,2436-2444] |
| Python standard library | Local disposable fixture creation, file-type/owner checks and digest comparisons for the bounded recovery. | Reuse the existing recovery harness and standard-library file operations; D-26 adds no package or generic fixture framework. [VERIFIED: 31-CONTEXT.md:426-432; 31-08-PLAN.md:92-103] |

No package installation is needed or recommended; no external packages are added, so the package-legitimacy audit does not apply. [VERIFIED: phase scope and selected exact-main implementation paths]

**Validation command:** The configured command is `cmake --workflow --preset ci`; its existing preset performs configure, build, test and package. Run it only in the authorized clean Phase 31 candidate after cheap checks and required campaign preflight. [VERIFIED: AGENTS.md:93-96; .planning/config.json:58-60; CMakePresets.json@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:157-163]

## Architecture Patterns

### System Architecture Diagram

Revalidated live main and immutable release identity
→ update provider prose, gameplay guide and bounded .info claim
→ run existing profile, metadata and receipt consistency checks
→ run the approved local workflow and required campaigns on one candidate
→ reviewed PR and candidate CI
→ resulting-main CI
→ Release Please PR and CI
→ tagged release workflow, archives and checksums
→ after publication, one approved receipt invocation binds exact source, guides, profile, DABG rights, CI and package.

The published receipt path includes the pinned DABG rights fetch, bounded to 60 seconds. Do not follow it with another live verification mode under the one-fetch limit. [VERIFIED: tests/cmake/provider_receipt.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:313-319,7214-7255; phase context:38-40]

### Recommended Project Structure

No new source tree or test lane is indicated. Keep edits at existing contract boundaries:

- `docs/provider-ntsc.md` and `docs/nrom-gameplay.md`: align human contracts with the current profile and generated release identity.
- `libretro/nesturbator_libretro.info`: add only bounded MMC2 wording and preserve existing board constraints.
- `tests/cmake/info_claims.cmake`: extend its localized support parser and mutation self-tests.
- `tests/cmake/provider_receipt.cmake`: add offline controls for the actual push-run reader and empty pull_requests array if the reader does not already accept that valid record.
- `docs/releases.md`: update release-contract guidance only where needed.
- `docs/provider-ntsc-release.json`: generate receipt output at publication time, not as a prepublication result. The exact profile field is `"published_receipt": "docs/provider-ntsc-release.json"`. [VERIFIED: docs/provider-ntsc.json@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:4-7; tests/CMakeLists.txt@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:2366-2391,2436-2444]

### Pattern 1: Extend the localized .info contract

**What:** The checker currently validates the localized MMC3 support clause's region, board, mapper, submappers and exclusions. Extend that same contract to validate the narrow MMC2 claim while retaining the MMC3 rules and surrounding prose flexibility. [VERIFIED: tests/cmake/info_claims.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:151-225]

**When to use:** When source metadata changes and the claim needs an automated guard against omission or expansion.

**Example pattern:** Keep existing CTest registrations `libretro.info_claims` and `libretro.info_claims.self_test`; add focused positive, omission and unsupported-broadening fixtures to the existing self-test. [VERIFIED: tests/CMakeLists.txt@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:2366-2391]

### Pattern 2: Preflight hosted receipt evidence offline

**What:** Keep synthetic reader controls in the existing receipt self-test and check the actual reader's identity/event handling before any live receipt invocation. GitHub's official workflow-run example permits an empty pull_requests array for a push run. The current reader skips PR association checks when no PR number is expected; therefore add a closed control for the merged-push shape and retain workflow, event, head, attempt and job identity checks. This is a static inference from source, not live API verification. [CITED: https://docs.github.com/en/rest/actions/workflow-runs; VERIFIED: tests/cmake/provider_receipt.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:1057-1172,6116-6169; INFERENCE]

**When to use:** Before choosing and freezing exact hosted evidence for the post-publication attempt.

**Example pattern:** Add the record-shape fixture to the existing `provider.receipt.controls` self-test; do not invoke hosted, published or verification modes to test it. [VERIFIED: tests/CMakeLists.txt@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:2436-2444]

### Anti-Patterns to Avoid

- Do not use the dirty Phase 28 checkout or its revision-18/state-format-7 JSON as release base. Revalidate public main and create a clean isolated worktree at that exact head. [VERIFIED: phase context D-08, lines 36-40]
- Do not duplicate metadata parsing or add a separate lane for this bounded claim; D-07 selects the current target. [VERIFIED: phase context D-07, line 34]
- Do not set the next version manually or use ordinary docs/chore as the sole release trigger. Repository policy filters those ordinary types; use the appropriate release-triggering Conventional Commit title and let Release Please generate the version. [VERIFIED: docs/releases.md@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:186-194; tests/cmake/release_policy.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:86-92]
- Do not perform a separate rights lookup or invoke verify-published after published mode: the latter calls the published-notice verification path, which fetches the notice again. Keep the single 60-second fetch inside the newly approved receipt invocation. [VERIFIED: tests/cmake/provider_receipt.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:313-319,7184-7190,7252-7255; phase context D-10/D-11]
- Do not run historical Plan 62/63, earlier receipt attempts, D-39, Phase 29 or interrupted campaigns. Those remain terminal. [VERIFIED: phase context D-11, line 40; requirements:47-49]

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Version calculation and release assets | Manual version bump or separate release script | Existing Release Please config and release workflow | It updates configured public markers and publishes from the release commit. [VERIFIED: docs/releases.md@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:166-211] |
| .info support text validation | Second parser or standalone lane | Existing info_claims.cmake and its CTest self-test | The source, parser, guard and mutation controls already define this contract boundary. [VERIFIED: tests/cmake/info_claims.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:151-225; tests/CMakeLists.txt@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:2366-2391] |
| Receipt, CI and package identity binding | New evidence format or ad hoc hosted-run parser | Existing provider_receipt.cmake and offline controls | Existing logic binds profile, guides, CI, rights and package; extend only a demonstrated reader gap. [VERIFIED: tests/cmake/provider_receipt.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:7240-7270; tests/CMakeLists.txt@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:2436-2444] |
| DABG notice proof | Custom fetcher or copied notice in the repository | Existing pinned-notice comparison, once in the approved published-receipt invocation | It uses TLS verification and the existing 60-second timeout. [VERIFIED: tests/cmake/provider_receipt.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:313-319,7252-7255] |
| Disposable control admission fixture | Whole-package copy, dummy source files, or a general fixture framework | Small seeder for the four pinned admission files plus an independent exact-name/digest preflight | The production reader needs the actual owned files; extra unrelated files weaken fixture scope. [VERIFIED: 31-CONTEXT.md:410-432; retained 31-07 source package `nesturbator-31-06-controls.24GZyiSr/supervisor.py`:185-190] |

**Key insight:** Reusing the current profile, metadata checker, receipt path and Release Please keeps published claims connected to their source and package evidence. [VERIFIED: phase requirements and exact-main source references above]

## Common Pitfalls

### Pitfall 1: Releasing prose that still disagrees with the profile

**What goes wrong:** The immutable archive still describes older compatibility facts or candidate-only status even if the later receipt is correct. **Why:** Published archives cannot be edited in place. **How to avoid:** Update both human guides from the current machine profile before the release PR; verify packaged content and receipt digests against that release. **Warning signs:** A guide retains old version/revision/state wording or an archive differs from the reviewed candidate. [VERIFIED: phase context D-01 and specifics:23-25,110-116; docs/provider-ntsc.json@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:4-13; docs/releases.md@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:196-211]

### Pitfall 2: Broadening the adapter claim

**What goes wrong:** A short board label can imply support for variants the current profile excludes. **Why:** The checker currently guards MMC3 but has no equivalent MMC2 contract yet. **How to avoid:** Keep metadata narrowly bounded; add positive and mutation controls while preserving the MMC3 guard. The current README sentence is exactly `Supported NTSC MMC2: mapper 9, NES 2.0 submapper 0 only; exactly 128 KiB PRG and CHR ROM; no trainer, RAM or four-screen.` [VERIFIED: README.md@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:1724; tests/cmake/info_claims.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:151-225; phase context D-06/D-07]

### Pitfall 3: A valid merged push run has no linked pull request

**What goes wrong:** A reader rejects a real push run because pull_requests is empty. **Why:** GitHub's API example permits that shape for push events. **How to avoid:** Add a closed offline control through the actual reader for an expected push record with empty PR associations; keep exact head/event/workflow/job checks. **Warning signs:** The reader demands an associated PR on a push record or a synthetic control bypasses the production reader. [CITED: https://docs.github.com/en/rest/actions/workflow-runs; VERIFIED: tests/cmake/provider_receipt.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:1057-1172,6116-6169; phase context D-10]

### Pitfall 4: Spending the one-shot before paths and source checks are settled

**What goes wrong:** The published mode stops if the source is dirty, receipt already exists, tag/input binding is invalid or work directory cannot be owned. **Why:** It checks the clean exact source and refuses receipt overwrite. **How to avoid:** Before exact-plan review, resolve absolute paths; bind SOURCE_DIR to the clean tagged release-source checkout; keep acceptance/release evidence and fresh WORK outside that source checkout where appropriate; confirm the output is absent; inspect full argv and cwd; prepare the fresh attempt identity. **Warning signs:** Relative output paths resolve differently under CTest, evidence dirties the source tree, or an existing output/work path is reused. [VERIFIED: tests/cmake/provider_receipt.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:7214-7250; .planning/VERIFICATION-POLICY.md:48-56,163-174]

### Pitfall 5: Accidentally fetching rights twice

**What goes wrong:** An extra rights or published-verification command exceeds the once-only fetch policy. **Why:** published mode already compares the pinned notice; verify-published separately invokes notice verification. **How to avoid:** Reserve one fetch for the exact approved post-publication invocation, with the existing 60-second timeout and no retry. Use offline receipt/output inspection afterward unless a new authority is approved. **Warning signs:** The plan includes a separate rights mode, verify-published or a retry path. [VERIFIED: tests/cmake/provider_receipt.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:313-319,7184-7190,7252-7255; phase context D-10/D-11]

## Code Examples

Verified existing local workflow command:

    cmake --workflow --preset ci

The ci preset performs configure, build, test and package in that order. [VERIFIED: AGENTS.md:93-96; CMakePresets.json@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:157-163]

Existing registered control names:

    libretro.info_claims
    libretro.info_claims.self_test
    provider.receipt.controls

Extend those controls; do not invoke the live receipt route during implementation checks. [VERIFIED: tests/CMakeLists.txt@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:2366-2375,2436-2444]

Existing bounded rights fetch pattern:

    file(DOWNLOAD source_url fetched_notice STATUS download_status TIMEOUT 60 TLS_VERIFY ON)

The project constructs its URL and scratch destination around this call; use the current implementation contract rather than historic receipt commands. [VERIFIED: tests/cmake/provider_receipt.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:307-319; CITED: https://cmake.org/cmake/help/v3.25/command/file.html]

## State of the Art

| Old approach | Current approach | When changed | Impact |
|--------------|------------------|--------------|--------|
| Treat an old archive or receipt overlay as enough to correct provider prose | Publish a new immutable patch archive, then bind a fresh receipt to its tag and source | Locked for this phase on 2026-11-19 | The package itself must contain aligned guides and metadata; the receipt supplements the package. [VERIFIED: phase context D-01/D-05] |
| Infer release version manually | Let configured Release Please derive the release from accepted Conventional Commit titles | Existing repository policy | Preserve configured markers and release CI; do not force a tag. [VERIFIED: docs/releases.md@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:168-201; CITED: https://github.com/googleapis/release-please] |
| Require a PR association on every hosted run | Accept documented empty PR association array on post-merge push records while checking exact run identity | GitHub Actions API shape | Avoid false rejection without loosening event/head/workflow identity. [CITED: https://docs.github.com/en/rest/actions/workflow-runs; phase context D-10] |

**Deprecated/outdated:**

- Historic Phase 28 receipt instructions, IDs and allowances are not a current route. The new invocation must come from the separately reviewed Phase 31 plan. [VERIFIED: phase context D-11; requirements:47-49]
- A receipt overlay does not replace corrections to files shipped in immutable archives. [VERIFIED: phase context D-01]

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | The empty-pull_requests shape is accepted by the reader for merged push records because no PR number is expected; this is static inference pending the requested offline control, not live verification against the next release. | Architecture Patterns / Pitfall 3 | A mistaken assumption could reject the receipt or weaken run identity selection. Planner should add and run the closed control before the local workflow. |
| A2 | Keeping acceptance and hosted release evidence outside the clean source checkout is a practical way to satisfy the clean-source check while providing external input files; exact placement must be fixed in the reviewed plan. | Pitfall 4 | Incorrect placement could dirty the release source or bind evidence for a different source. |

No external packages are introduced. No unresolved scope decision remains. The generated Release Please tag is a workflow output; record the observed result instead of encoding an assumed tag. [ASSUMED: path-layout recommendation; VERIFIED: phase context D-01/D-08/D-11]

## Open Questions

1. **RESOLVED for planning — What allowance and attempt limit does the recovery plan propose?**
   - Plan 31-09 proposes a fresh 20-second supervising development allowance for exactly one checker invocation, recorded separately from child and script elapsed times. The previous 60-second allowance remains spent. The new limit remains a proposal until the exact plan receives independent review and subsequent direct owner approval. [VERIFIED: 31-CONTEXT.md:436-445; 31-09-PLAN.md:18,69; .planning/workstreams/mmc2/STATE.md:152-164]
   - The formal 20-second preflights, single 120-second synthetic session and conditional 900-second preparation keep their separate limits and prior saved-verification gates. [VERIFIED: 31-CONTEXT.md:438-447; 31-09-PLAN.md Tasks 2 and 3]

The published version is already recorded as v0.1.15 in selected STATE. The receipt, rights, overlay and reader/archive approval boundaries remain unchanged. [VERIFIED: .planning/workstreams/mmc2/STATE.md:7,34-35; 31-CONTEXT.md:444-447]

## Environment Availability

| Dependency | Required by | Available | Version | Fallback |
|------------|-------------|-----------|---------|----------|
| CMake/CTest | Local contract checks and standard workflow | Yes | 4.4.3 / 4.4.3 | None needed; preset declares minimum 3.25. [VERIFIED: local probes; CMakePresets.json@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:1-3] |
| Git | Exact source identity and clean worktree checks | Yes | 2.41.0 | None for source-bound delivery. [VERIFIED: local probe 2026-11-19] |
| GitHub CLI (gh) | Hosted release/receipt evidence reads | Yes | 2.101.0, authenticated | None for hosted checks; unavailable authenticated CLI blocks the existing live receipt path. [VERIFIED: local probe 2026-11-19] |
| Network access | Read-only main revalidation and sole bounded rights fetch at receipt stage | Available for research reads | — | No substitute for the required pinned notice fetch; do not probe it again during research. [VERIFIED: read-only GitHub source/API retrieval; phase context D-10] |

No tool installation is required. Research did not run the project workflow, campaigns, hosted receipt or rights fetch. [VERIFIED: research session actions]

## Security Domain

Security enforcement is explicitly disabled by project configuration, so the mandatory ASVS section is omitted. This phase changes documentation/metadata and release evidence only; preserve the existing TLS-verified notice fetch and clean source/evidence bindings. [VERIFIED: .planning/config.json:49; tests/cmake/provider_receipt.cmake@bf9aacb3244ea40b2c2afb62651ef063c7452c1f:313-319,7247-7255]

## Sources

### Primary (HIGH confidence)

- Exact pinned Nesturbator main at `bf9aacb3244ea40b2c2afb62651ef063c7452c1f`: [provider profile](https://github.com/szTheory/nesturbator/blob/bf9aacb3244ea40b2c2afb62651ef063c7452c1f/docs/provider-ntsc.json), [provider guide](https://github.com/szTheory/nesturbator/blob/bf9aacb3244ea40b2c2afb62651ef063c7452c1f/docs/provider-ntsc.md), [gameplay guide](https://github.com/szTheory/nesturbator/blob/bf9aacb3244ea40b2c2afb62651ef063c7452c1f/docs/nrom-gameplay.md), [libretro metadata](https://github.com/szTheory/nesturbator/blob/bf9aacb3244ea40b2c2afb62651ef063c7452c1f/libretro/nesturbator_libretro.info).
- Exact pinned automation: [.info checker](https://github.com/szTheory/nesturbator/blob/bf9aacb3244ea40b2c2afb62651ef063c7452c1f/tests/cmake/info_claims.cmake), [receipt checker](https://github.com/szTheory/nesturbator/blob/bf9aacb3244ea40b2c2afb62651ef063c7452c1f/tests/cmake/provider_receipt.cmake), [CTest registration](https://github.com/szTheory/nesturbator/blob/bf9aacb3244ea40b2c2afb62651ef063c7452c1f/tests/CMakeLists.txt), [release guide](https://github.com/szTheory/nesturbator/blob/bf9aacb3244ea40b2c2afb62651ef063c7452c1f/docs/releases.md), [CMake presets](https://github.com/szTheory/nesturbator/blob/bf9aacb3244ea40b2c2afb62651ef063c7452c1f/CMakePresets.json).
- Project constraints: AGENTS.md, .planning/VERIFICATION-POLICY.md, .planning/config.json, Phase 31 31-CONTEXT.md and .planning/workstreams/mmc2/REQUIREMENTS.md were opened this session.

### Secondary (MEDIUM confidence)

- [GitHub REST: Workflow runs](https://docs.github.com/en/rest/actions/workflow-runs) — official run-record shape and push-event example with an empty pull_requests array.
- [Google Release Please](https://github.com/googleapis/release-please) — official Conventional Commit/release PR/tag workflow description.
- [CMake 3.25 add_test](https://cmake.org/cmake/help/v3.25/command/add_test.html) and [CMake 3.25 file](https://cmake.org/cmake/help/v3.25/command/file.html) — official CTest registration and bounded download options.

### Tertiary (LOW confidence)

- None used for recommendations.

## Metadata

**Confidence breakdown:**

- Standard stack: HIGH — existing exact-main CMake/CTest, Git/gh and Release Please paths were read; current local tools were probed. External documentation was cross-checked where it informs workflow behavior.
- Architecture: MEDIUM — source-to-package-to-receipt ownership is visible in repository files; empty push-run association behavior still needs the requested offline production-reader control.
- Pitfalls: MEDIUM — internal one-shot and release constraints are source-backed; external workflow-run shape is supported by official docs.
- Validation Architecture: skipped because .planning/config.json explicitly sets workflow.nyquist_validation to false at line 25.

**Research date:** 2026-11-21
**Valid until:** 2026-12-20 for stable repository patterns; revalidate live main and hosted behavior immediately before source work and receipt planning.

## Recovery Research Addendum — 2026-11-21

**Scope:** D-16's exact-log recovery and the separately reviewed supplemental-evidence route. The Phase 31 research above is preserved as written. This addendum uses the selected `mmc2` planning records, exact local reader sources, and current official GitHub documentation. It did not query live GitHub records, download logs or archives, run a reader, or run tests/builds. **Confidence:** HIGH for documented API shapes and inspected source checks; MEDIUM for the feasibility conclusion because the reader and archive one-shots remain unrun.

### User Constraints

D-16 says: “First look for byte-identical copies in the already retained evidence stores. Do not treat a later GitHub response as restoration unless its bytes match the original pinned digest.” If no exact copy exists, current bytes must be a separately recorded observation with their own digests and independent identities. The original release evidence, pins, and failed observation remain unchanged. [VERIFIED: `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-CONTEXT.md:308-317`]

Use the exact bounded scope in 31-05. Its inventory covers the retained Phase 31 evidence roots, stops inconclusively on an incomplete traversal, and applies the listed candidate and byte caps. The original window is expired and run `44805689334` remains terminal; D-16 grants planning only, with a fresh exact plan, independent review, and direct approval required before any reader invocation. [VERIFIED: `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-CONTEXT.md:332-347`; `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-05-PLAN.md:94-112`]

The three frozen inputs are byte pins, not suggested replacement values:

| Historical record | Run / attempt / job | Original SHA-256 |
|---|---|---|
| `linked_ci.exact_candidate.checkout_evidence` | `44759035464` / `1` / `136366665365` | `3b1965d8b17f7556c6346e718d57d57e2bd008a8261a2ad3f4758f1eec174db3` |
| `linked_title.candidate` | `44759036094` / `1` / `136366336884` | `443af2913b584ddd107f41264e42093a1dc0b496320aff5e3b008ad156c92c8d` |
| `linked_title.release_pr` | `44763046663` / `1` / `136380310582` | `f8d4e831e587631edf6a66c01bb0ef9b04580e73032f8ada4a37651d4a5187e7` |

[VERIFIED: `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-05-PLAN.md:74-82`]

The local discussion record says the checkout log is absent and a later `193,502`-byte response has digest `63f3f41943217bf8e24f8e7dac22de43aa7ec203886969e3a57e194bb0815805`; it parses to checkout `7e9cd0f1d891e2d44eeccf86fa62b57362398d09`, but differs from the original digest. Both title logs are absent. These are recorded observations, not a byte-identity restoration. [VERIFIED: `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-CONTEXT.md:319-330`]

### GitHub API contracts and retention

- The official workflow-runs API exposes run identity and selection fields including run ID, `run_attempt`, `head_sha`, workflow `path`, `event`, `created_at`, status/conclusion, and `pull_requests`; run listings can be narrowed by head SHA and event. GitHub documents that `exclude_pull_requests=true` returns an empty `pull_requests` array, so an empty association is not sufficient PR identity by itself. A specific workflow run attempt can also be read by run ID and attempt number. [CITED: [workflow runs](https://docs.github.com/en/rest/actions/workflow-runs)]
- The workflow-jobs API lists jobs for a specific run attempt and returns job ID, run ID, head SHA, status/conclusion, job name, `check_run_url`, and step records. Its job-log endpoint is keyed by job ID and returns a redirect to a plain-text log; the download link expires after one minute. The check-runs API can independently read the exact check-run ID and returns its head SHA, status/conclusion, name, and suite identity. [CITED: [workflow jobs](https://docs.github.com/en/rest/actions/workflow-jobs), [check runs](https://docs.github.com/en/rest/checks/runs)]
- The pull-request detail endpoint supplies current PR title, state, head/base, merge state, merge commit SHA, and merge time. The commit-associated PR endpoint lists PRs associated with a commit; its documented purpose is to identify merged PRs that introduced a commit. It corroborates the PR/merge relationship, while the workflow-run, job, and check records establish which run and attempt produced the evidence. GitHub documents that `merge_commit_sha` represents a test merge before merge, then the merge/squash/rebase result afterward, so preserve tested-checkout and resulting-merge identities separately. [CITED: [pull requests](https://docs.github.com/en/rest/pulls/pulls), [commit-associated pull requests](https://docs.github.com/en/rest/commits/commits#list-pull-requests-associated-with-a-commit)]
- GitHub documents a default 90-day retention period for workflow logs, with repository/organization settings that can shorten it; for public repositories, the documented configurable range is one to 90 days. The actual setting for these historical runs was not queried and is unknown. Do not assume a retained log will remain available. [CITED: [GitHub Actions log retention](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/enabling-features-for-your-repository/managing-github-actions-settings-for-a-repository#configuring-the-retention-period-for-github-actions-artifacts-and-logs-in-your-repository)]

The documentation consulted defines log retrieval, redirects, and retention, but I found no byte-stability contract for repeated log downloads. This is a documentation gap, not evidence that repeated downloads must differ. D-16's exact digest remains the only basis for classifying a downloaded file as restoration. **[ASSUMED: a later GitHub response must be treated as a new observation unless its raw bytes match the pin; risk if wrong: labeling a distinct response as historical evidence.]**

### Existing reader and tagged-input compatibility

The qualified PR 77 reader source is available locally at `5a0fea61da895aa19c6de6cc3da772aba531671c`, and the published v0.1.15 source object is `9bc313fcf4e128fb1655ec2d68759f0f33a82734`. The run validator requires typed run ID/attempt, head and tested-checkout identities, exact workflow name/path/event, and completed success. For pull-request runs it also requires a numeric PR number and typed `checkout_evidence` fields; the checkout SHA must equal the tested checkout SHA. The source's exact role loop is:

```cmake
foreach(kind IN ITEMS exact_candidate main release_pr release_source)
```

[VERIFIED: `build/phase31-receipt-controls-02/source/tests/cmake/provider_receipt.cmake@5a0fea61da895aa19c6de6cc3da772aba531671c:782-850,4294-4345`]

The title parser requires a single `PR_TITLE_EVIDENCE` payload, typed fields for the title, event, repository, PR, head, run and attempt, and exact title-text SHA-256. The wrapper compares the raw title-log SHA-256 with the proof record before parsing. For already-merged PRs, the checker explicitly takes the title digest from the retained proof, so later PR-title edits do not replace historical title evidence. [VERIFIED: `build/phase31-receipt-controls-02/source/tests/cmake/provider_receipt.cmake@5a0fea61da895aa19c6de6cc3da772aba531671c:2008-2045,2206-2288,3197-3249`]

The release-stage writer accepts a mutable `RELEASE_EVIDENCE` path and writes the newly observed release-stage result back to that file. Therefore the plan's separate immutable derived `reader-input.json` plus fresh mutable copy is required; pointing the reader at either original frozen JSON is incompatible with the writer's behavior. [VERIFIED: `build/phase31-receipt-controls-02/source/tests/cmake/provider_receipt.cmake@5a0fea61da895aa19c6de6cc3da772aba531671c:3462-3486,3891-3896`]

The tagged `MODE=published` consumer reads the same release evidence, validates the candidate/release title-proof pair, iterates the four CI roles above, checks run types and identities, and rejects a tested-checkout mismatch. It consumes the raw title proofs, so supplemental title-log bytes and the corresponding changed title-log digest leaves remain acceptable only when they match and pass the existing parser. The published consumer checks the checkout record's typed digest and checkout SHA; the recovery manifest and offline parser must independently bind the historical checkout-log bytes to that digest and to the required `actions/checkout` SHA. [VERIFIED: `build/phase31-receipt-controls-02/source/tests/cmake/provider_receipt.cmake@9bc313fcf4e128fb1655ec2d68759f0f33a82734:8194-8200,8211-8257`; `build/phase31-receipt-controls-02/source/tests/cmake/provider_receipt.cmake@5a0fea61da895aa19c6de6cc3da772aba531671c:1201-1293`]

**Important additional reader output:** the release stage selects a current release-PR run, lists its jobs, then calls `pr_live_checkout_evidence` whenever the selected run event is `pull_request`. That helper captures a checkout log into `build/provider-ci-checkouts/job-${job_id}.log`, parses the checkout SHA, hashes the raw capture, and attaches `job_id`, `checkout_sha`, `log_sha256`, and `evidence_log` to the new run record. This is a fourth, reader-produced log observation in addition to the three historical rows, not one of their replacements. [VERIFIED: `build/phase31-receipt-controls-02/source/tests/cmake/provider_receipt.cmake@5a0fea61da895aa19c6de6cc3da772aba531671c:1216-1293,1753-1873`]

### Planning recommendation and required plan adjustment

Keep the 31-05 exact-copy-first route. If a row has no byte-identical retained copy, preserve its original hash and original evidence object, classify the new bytes as supplemental, copy the verified raw file only to the corresponding evidence-relative path in the tagged product checkout, and derive the reader input by changing only that row's `log_sha256` value. Static source review supports this shape without source changes: title-log readers compare their proof digest to the raw file and run the existing strict parser; the hosted release writer updates a separate mutable evidence copy; the tagged publisher accepts the same four-role and title-proof structures.

**Plan change required:** make 31-05 explicitly account for the reader-produced current release-PR checkout log described above. Before the approved reader call, the dossier should pin its exact selected run/attempt, job ID and linked check identity, workflow path/event/head/PR, expected tested checkout SHA, source-relative output path, and allowed single capture. After the call, the saved output's checkout-evidence row must match the raw file's SHA-256 and parsed checkout SHA. Keep this observation separate from the three historical substitutions and include it in the post-call result manifest. The current plan discusses the four CI roles, but its three historical log rows do not name this additional reader-created log explicitly.

Also make the derived-input check explicit: for each supplemental historical row, require `reader-input.json`'s changed digest leaf to equal both the staged raw file's SHA-256 and that row's observed digest in `proof-manifest.json`; then rehash the immutable input immediately before the reader. Existing plan wording implies this binding, but the explicit three-way equality closes an avoidable ambiguity in the execution criteria. [VERIFIED: `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-05-PLAN.md:94-112`]

No other source change is justified by this static review. A failed identity, wrong checkout SHA, missing/duplicate title payload, digest mismatch, incomplete search, API ambiguity, or deadline remains a stop; the expired window and terminal run stay unchanged. The reader and archive operation still require their own exact reviewed dossier and direct approval under D-16. [VERIFIED: `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-CONTEXT.md:332-347`]

### Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|---|---|---|
| A1 | The GitHub documentation pages consulted do not state that repeated downloads of a job log are byte-identical; this is an absence-of-contract finding, not evidence of variability. | GitHub API contracts and retention | A later response might in fact be byte-identical, but it still must match the pinned digest before being called restored. |
| A2 | The repository's effective retention override for the historical run logs is unknown because live repository settings and records were intentionally not queried. | GitHub API contracts and retention | Logs may no longer be retrievable; the bounded retained-store search and stop conditions remain necessary. |

### Sources for this addendum

- [GitHub REST API: workflow runs](https://docs.github.com/en/rest/actions/workflow-runs) — run/attempt identity, filtering, path, event, status/conclusion and association fields.
- [GitHub REST API: workflow jobs](https://docs.github.com/en/rest/actions/workflow-jobs) — attempt-scoped job lists, check URL identity, job logs and temporary download URL behavior.
- [GitHub REST API: check runs](https://docs.github.com/en/rest/checks/runs) — exact check-run lookup and check identity fields.
- [GitHub REST API: pull requests](https://docs.github.com/en/rest/pulls/pulls) — current PR detail, merge state and test-merge versus resulting merge commit semantics.
- [GitHub REST API: commit-associated pull requests](https://docs.github.com/en/rest/commits/commits#list-pull-requests-associated-with-a-commit) — PRs associated with a commit.
- [GitHub Actions log retention](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/enabling-features-for-your-repository/managing-github-actions-settings-for-a-repository#configuring-the-retention-period-for-github-actions-artifacts-and-logs-in-your-repository) — default and configurable retention limits.

## D-17–D-19 Retained Proof-Log Inventory Addendum — 2026-11-21

Use one provenance-bound search for the outstanding delivery proof. The previous stop records 10,401 candidate-like files, a late cap check and no per-command timing. Its inventory is inconclusive for all three pins. Freeze a small list of raw-log directories and use the exact historical paths first. This review used planning records and local Git objects. It did not open or hash real ignored evidence, enumerate a real log store, or query the live repository. **Confidence:** HIGH for the original writer and intended paths. Retained copies, saved provenance and fallback eligibility require approved intake. [VERIFIED: 31-CONTEXT.md:48-52; 31-DISCUSSION-LOG.md:261-297; 31-05-SUMMARY.md:33-45; 31-05-RESUME.md:18-38]

### Original writer and exact lookup

The candidate and pre-merge main invocations used the same cwd and `SOURCE_DIR`, the isolated `build/phase31-provider` worktree under the planning checkout, on branch `phase/31-ntsc-provider-release-and-receipt`. The writer is `tests/cmake/provider_receipt.cmake` at `cf70498ec7766ee5ccbf1523b269bf5597b70b61`. Candidate stage stores `linked_ci.exact_candidate` and `linked_title.candidate`. Main stage validates the saved candidate title and captures `linked_title.release_pr` while PR 76 is open. The JSON output is a separate argument. [VERIFIED: 31-01-SUMMARY.md:1-5; 31-03-BLOCKER.md:75-92; 31-03-PUBLICATION-HISTORY.md:55-59,116-121; tests/cmake/provider_receipt.cmake@cf70498ec7766ee5ccbf1523b269bf5597b70b61:2981-3000,3020-3066]

| Frozen row | PR and run / attempt / job | Exact `evidence_log` expected beneath that `SOURCE_DIR` | Frozen SHA-256 |
|---|---|---|---|
| `linked_ci.exact_candidate.checkout_evidence` | PR `75`, `44759035464` / `1` / `136366665365` | `build/provider-ci-checkouts/job-136366665365.log` | `3b1965d8b17f7556c6346e718d57d57e2bd008a8261a2ad3f4758f1eec174db3` |
| `linked_title.candidate` | PR `75`, `44759036094` / `1` / `136366336884` | `build/phase28-normal/title-logs/run-44759036094-attempt-1-job-136366336884.log` | `443af2913b584ddd107f41264e42093a1dc0b496320aff5e3b008ad156c92c8d` |
| `linked_title.release_pr` | PR `76`, `44763046663` / `1` / `136380310582` | `build/phase28-normal/title-logs/run-44763046663-attempt-1-job-136380310582.log` | `f8d4e831e587631edf6a66c01bb0ef9b04580e73032f8ada4a37651d4a5187e7` |

The literal writer templates are `build/provider-ci-checkouts/job-${job_id}.log` and `build/phase28-normal/title-logs/run-${run_id}-attempt-${run_attempt}-job-${job_id}.log`. The title writer stages `${log_path}.${capture_suffix}.capture` in the same directory with 24 lowercase hexadecimal characters in the suffix, hashes the file and promotes with `NO_REPLACE`. The checkout writer applies `string(STRIP "${api_content}" api_content)` before hashing and writing the captured string. The historical pin binds the writer's saved bytes, and the later response's distinct hash alone cannot establish why the bytes differ. Match bytes as found and preserve supplemental responses as captured. [VERIFIED: 31-05-PLAN.md:76-84; 31-04-READER-REPAIR.md:27-37; tests/cmake/provider_receipt.cmake@cf70498ec7766ee5ccbf1523b269bf5597b70b61:1010-1027,1190-1235,2409-2425,2523-2571,2575-2599]

### Approved intake and finite store list

Before scanning, verify the three original pinned hashes and open the exact `release-evidence.json`, `release-evidence-before-main.json` and `release-pr-run-postmerge-observation.json` beneath `ROOT/build/phase31-evidence-repair-01`. Verify the final pre-merge JSON has the three typed rows, digests and literal `evidence_log` paths above. Corroborate both candidate rows from the before-main snapshot and preserve the failed post-merge observation separately. Use `build/phase31-reader-repair-01/preflight/reader-preflight-summary.json` and the saved capture/command records it identifies to resolve which exact paths were checked, all attempted endpoints and output destinations, and any copying of bytes. Compare the recorded original candidate/main invocation's `SOURCE_DIR`, cwd, branch and head/tree to the registered owned worktree and local identity. Resolve every named handoff destination against the applicable copy/stop records. Contradictory paths, unsupported additions to the reviewed scope, or a missing record that leaves a plausible destination unaccounted for are inconclusive. Keep this approved read-only intake within the preparation window. [VERIFIED: 31-05-PLAN.md:67-84,109-115; 31-03-PUBLICATION-HISTORY.md:57,118-126; 31-03-EXECUTION-RESUME.md:15-24; 31-CONTEXT.md:102-115; 31-DISCUSSION-LOG.md:275-287]

| Provenance to settle | Fixed paths to review | Treatment |
|---|---|---|
| Original Phase 31 writer | `ROOT/build/phase31-provider/build/provider-ci-checkouts` and `ROOT/build/phase31-provider/build/phase28-normal/title-logs` | Required coverage for the original writer. Resolve a moved, missing or unauthenticated worktree before claiming a miss. |
| Historical direct locations in 31-05 | `ROOT/build/provider-ci-checkouts` and `ROOT/build/phase28-normal/title-logs` | Keep both named locations. The prior stop reported them absent. Record their actual resolution in the new window. |
| Later capture of the candidate checkout job | `ROOT/build/phase31-reader-repair-01/preflight/log-captures/attempt-01` and `ROOT/build/phase31-reader-repair-01/preflight/log-captures/attempt-02` | Freeze the raw-only leaves or exact outputs attributed by the command ledger. The known attempt-02 file is `job-136366665365.log`. Preserve the earlier failed capture. |
| Reviewed tagged-copy routes | The two writer-relative raw-log directories under each of `ROOT/build/phase31-tagged` and `ROOT/build/phase31-reader-repair-01/tagged-source` | Resolve whether a copy was attempted. Cover a corroborated destination through these fixed leaves alone, or record the saved evidence that the copy never started. A plausible destination that cannot be accounted for keeps fallback closed. |

The publication history ordered tagged copies after the reader and archives. The earlier reader stopped before final evidence and its archive check never started. The later repair reader and archive work were unstarted. These facts constrain the copy routes but leave preflight staging to the saved records. The receipt-control and repair source roots, the repair PR's `hosted-logs` store, the separate push worktree and the stopped 31-05 scratch have other documented purposes. Exclude those trees and use only an exact raw-log leaf separately attributed to one of the three pins within reviewed scope. [VERIFIED: 31-03-PUBLICATION-HISTORY.md:109-126; 31-03-POST-RELEASE-READER-BLOCKER.md:7-14,27-41; 31-04-READER-REPAIR.md:142-153; 31-03-EXECUTION-RESUME.md:15-24,455-467; 31-05-SUMMARY.md:37-41]

### Inventory command and synthetic preflight

- Recommend one small owned Python standard-library supervisor/worker in fresh scratch. Review its content hash, interpreter, argv, cwd, environment, scope manifest, output path and numeric limits. Exercise the same command on a disposable manifest before reserving the evidence window. Local Python `3.14.4` exposes `os.scandir(fd)`, directory-relative `os.stat` and `os.open`, `O_NOFOLLOW`, `O_DIRECTORY`, `O_NONBLOCK` and a monotonic clock. Verify these capabilities for the chosen interpreter. [VERIFIED: local Python capability probe; AGENTS.md:138-148; 31-CONTEXT.md:50-52]
- Freeze depth one per declared raw-only leaf. First check exact paths at all applicable destinations. For unresolved pins, stream regular direct children of raw-only directories regardless of name or extension, including a possible renamed copy. For mixed capture directories, use the exact outputs attributed by the saved ledger. Skip out-of-scope siblings and distinguish optional absent locations, expected missing files, safe exclusions and genuine traversal failures. A symlink or nonregular entry at a required exact path, broken required directory, permission error, iterator/stat/read failure, path change or incomplete traversal is inconclusive. Use directory-relative no-follow opens and compare opened type, identity and size to discovery before reading. Detect changes during the read. [VERIFIED: 31-CONTEXT.md:50-52; 31-DISCUSSION-LOG.md:268-281; 31-05-SUMMARY.md:37-41]
- Set reviewed limits at or below 120 seconds of aggregate inventory, 1,024 regular candidates and 512 MiB, with 4,096 visits proposed as the additional ceiling. Count exact-path probes and skipped entries toward visits. Count exact-path candidates against the same file and byte caps. Charge each new visited entry before inspecting it. Deduplicate paths already handled without a second open. Check counts and total bytes before opening a candidate. Stop immediately on entry 4,097, candidate 1,025, or the first candidate that crosses the byte cap. Read only the charged byte extent in bounded chunks. Record the crossing and unexplored remainder without taking another iterator step. Produce UTC and monotonic start/end, exit or timeout, elapsed time and deadline for each supervised command. Retain a common deadline for the first-120-second inventory subwindow. Missing timing evidence and timeouts are inconclusive. [VERIFIED: 31-CONTEXT.md:50-52; 31-05-PLAN.md:99-111; 31-05-SUMMARY.md:37-41]
- Exercise exact lookup before enumeration, renamed hit and complete scoped miss, out-of-scope text and build trees, absent stores, safe skips, required traversal failures, both kinds of timestamps and all three immediate cap stops. Place a sentinel after each simulated crossing and assert the worker never stats, opens or hashes it. Verify the supervisor records a deadline stop after terminating an owned child even when the child cannot report its own timing. [VERIFIED: 31-CONTEXT.md:50-52; 31-DISCUSSION-LOG.md:275-281]

### Saved response and fresh observation

A row can report a scoped miss only after complete inspection of its admitted locations and resolution of its underlying provenance. An exact hit can be staged and rehashed as a recovery. For a miss, separately bind a new observation to exact repository, workflow path/name/event/action, run and attempt, job/check/check-suite IDs, successful source/head, PR and event-time base, tested checkout versus resulting squash SHA, and run creation/job/check completion before merge. Use each title's saved at-merge proof and exact typed `PR_TITLE_EVIDENCE` claim. The PR 76 association exception stays confined to CI run `44763046537` attempt `2`, including the separately planned reader-owned fourth capture. [VERIFIED: 31-CONTEXT.md:50-52,329-357; 31-05-PLAN.md:86-93,113-127; 31-04-READER-REPAIR.md:27-51,145-153]

Plan zero fresh GETs for candidate checkout job `136366665365`. Preserve the failed attempt-01 and distinct attempt-02. Reuse attempt-02 only after a completed miss and independent verification of its exact saved command, endpoint, bytes, job and historical identity. Its reported `193,502` bytes at SHA-256 `63f3f41943217bf8e24f8e7dac22de43aa7ec203886969e3a57e194bb0815805` and checkout claim `7e9cd0f1d891e2d44eeccf86fa62b57362398d09` may support a separately labeled supplemental observation. Stop that row if attribution, bytes or parsed claim fail. For the two title jobs, check for usable saved captures and establish any supplemental request's unspent status. An approved unspent GET may run once following a clean miss and independent identity checks, with the existing raw transport flags, an exclusive fresh output, original bytes, failure retained, and prior preparation ceilings of 24 metadata requests, 60 seconds per request and 32 MiB per raw response inside 900 seconds. Freeze the concrete argv and stricter applicable limits. An ambiguous ledger, failed retrieval, duplicate or missing `PR_TITLE_EVIDENCE`, conflicting historical payload or unproven event ordering keeps the row blocked. [VERIFIED: 31-CONTEXT.md:50-52,329-357; 31-03-EXECUTION-RESUME.md:20-24; 31-05-PLAN.md:109-119; tests/cmake/provider_receipt.cmake@cf70498ec7766ee5ccbf1523b269bf5597b70b61:1442-1458,2543-2550,2575-2599]

This preparation supports the outstanding artifact-verification part of `DELIVERY-01` and keeps the evidence provider-side under `BOUNDARY-01`. The frozen reader/archive dossier requires separate direct approval. Receipt, rights and overlay keep their existing gates. [VERIFIED: ../../REQUIREMENTS.md:30-34; 31-CONTEXT.md:50-52; 31-05-PLAN.md:129-168]

## Current recovery research — private launch parents (2026-11-21)

**Recommendation:** Fix the shared `supervisor.run_owned` producer and exercise its actual callers in one separately budgeted, closed-transport development check before either formal preflight. Require stdout and stderr to share the caller-prepared canonical private output parent. Create its `owned-launches` child explicitly with mode `0700` and no recursive parents after the caller has proved the fresh output namespace; validate owner, directory type, containment, owner access and private permissions both on creation and every reuse. Reuse only that validated parent within the current fresh attempt. Keep each launch-ID leaf and stdout/stderr file exclusive. Reject links, wrong types, unsafe modes/owners, unexpected occupied parents or mismatched paths before opening diagnostics or starting a child. This applies D-23 exactly and preserves the existing launch authority, descriptors, deadline and cleanup protocol. [VERIFIED: 31-CONTEXT.md:62-64]

The retained producer has these literal operations: `stdout_path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)`, `stderr_path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)`, `launch_dir = stdout_path.parent / "owned-launches" / launch_id`, and `launch_dir.mkdir(mode=0o700, parents=True, exist_ok=False)`. `Path.mkdir` applies `mode` subject to the process umask, and when `parents=True` creates missing parents with default permissions; that explains why the intermediate `owned-launches` was `0755` while the launch-ID leaf was private. The saved preflight confirms the child reached registration before control admission rejected the parent, and its process was reaped. [VERIFIED: retained `preflight-smoke/supervisor.py`:515-542, SHA-256 `424e3731c912f904b990e7a9f36b780c31a94c614eead5a2a7d901ed837be782`; `31-07-SUMMARY.md`:21-30] [CITED: https://docs.python.org/3.14/library/pathlib.html#pathlib.Path.mkdir]

| Call path | Existing parent ordering and reader | Planning consequence |
|---|---|---|
| Initial and retest controls | The supervisor creates the literal `initial` and `retest` directories, checks both layouts, then runs the control with `control.stdout` and `control.stderr`. `validate_control_admission` checks those inherited descriptors and the authority leaf, but runs inside the child, after the producer's `Popen`. Retest permits the initial tree as a read-only sibling while requiring retest outputs to be disjoint and absent. | Keep caller creation and both-layout preflight; move unsafe launcher-parent rejection before any child dispatch. Retain initial diagnostics and create retest-owned outputs only under its own tree. [VERIFIED: retained `preflight-smoke/supervisor.py`:120-190,1080-1144, SHA-256 `424e3731c912f904b990e7a9f36b780c31a94c614eead5a2a7d901ed837be782`] |
| Nested controls and inventory | Control creates `capability-probe`, case roots and each case `output` before launching. The probe and inventory-parent calls write their streams there; the inventory parent then calls `run_owned` again for `--worker` under that same case output. The existing attempt reader validates only the attempt-level `owned-launches`, so nested launch parents need the producer's own pre-dispatch check. [VERIFIED: retained `preflight-smoke/control.py`:92-155,184-191,261-315,442-477, SHA-256 `a49a33f9423d2f5824dc09684242e79077263a2bc8b804e39af82983398b45a3`; `preflight-smoke/inventory.py`:415-452,455-485, SHA-256 `60524674118b090c86852459cb5c372bee006ec744b9070c39c80ff985caa47d`; `supervisor.py`:120-175] | Use one shared parent validator for top-level, probe, case-output and worker launches. Preserve exclusive per-launch leaves and test the nested reuse path. |
| Preparation launches | `real_preparation` creates the fresh recovery output and `commands` directory before launch. `launch_real` writes stdout/stderr under the recovery output; `stage_runner` writes every command's streams under `commands`. The preparation wrapper calls the same loaded `run_owned`, so these two parents are reused across ordered preparation stages and commands. [VERIFIED: retained `nesturbator-31-06-controls.24GZyiSr/preparation.py`:985-995,1003-1034,1347-1363,1374-1414, SHA-256 `52eb630ce166373dfde851fdb2e1ee010f68a229e6d1c80e64c5f7c7b9e0283b`] | Validate that the caller-created `out` and `commands` parents exist before launch. Allow only their verified private `owned-launches` directories to be reused in this fresh run. Do not reset or delete their prior launch records. |

The extra `stdout`/`stderr` recursive `mkdir` is a second latent mismatch: current callers already prepare the intended parents, but the shared producer would otherwise create missing ancestors with default permissions or accept an existing directory without checking its owner/mode. Remove that implicit setup or constrain it to explicit secure creation; do not let the diagnostic-path convenience bypass the same canonical/private-parent admission. All inspected callers pass stdout and stderr beneath the same prepared parent. The launch parent must be reusable because inventory-parent/worker and preparation-stage commands are nested or repeated. Reuse is safe only after validating that it is the current attempt's owned private directory, while an unexpected existing destination or any untrusted path is rejected closed. [VERIFIED: retained `preflight-smoke/supervisor.py`:515-542; `preflight-smoke/control.py`:150-155,267-281; `preflight-smoke/inventory.py`:434-436,483-485; retained `preparation.py`:991-995,1013-1020; source digests above]

**Bounded development check:** Before the unchanged 20-second launch preflight, use a fresh private scratch fixture and the same producer, reader and closed transport. Give this development allowance a finite bound separate from the 20-second launch and writer preflights, 120-second synthetic session and conditional 900-second preparation window. With ordinary umask, require a successful first launch and safe second launch reusing the verified parent. Require wrong-mode, wrong-owner where testable, symlink/dangling-link, wrong-type and escaped/mismatched-parent cases to reject before a child-start marker or stdout/stderr creation. Run the actual initial and retest path order with initial diagnostics left present; prove retest writes remain disjoint. Exercise nested capability-probe, inventory parent/worker and preparation `out`/`commands` parents through the shared helper. Save source digests, exact argv/cwd, mode/owner observations, start counters, terminal results and cleanup. Keep transport closed and never touch original evidence or a live service. Then retain the plan's formal gates unchanged: launch preflight, one shared synthetic session (at most one diagnosed retest), writer preflight, and conditional preparation only after exact plan review/approval. A failed formal attempt remains terminal; 31-07 and prior halts stay terminal, pinned-byte-first recovery and all request ceilings remain, and reader/archive, receipt, rights, overlay and 31-04 dependency gates are not advanced by this research. [VERIFIED: 31-CONTEXT.md:62-64; 31-07-PLAN.md:95-137; 31-07-REVIEW.md:1-29; `AGENTS.md`:117-131]

The saved `supervisor.synthetic()` starts only the initial attempt and `verify.verify_synthetic()` requires exactly that one attempt. The retest layout probe checks isolation with the initial artifacts present. A future retest would also need its own in-session dispatch and verified result binding. The documented ceiling permits the plan to keep that optional attempt unused. The preparation helper also pins the earlier plan digest, approval phrase and recovery leaf, so the fresh copy needs explicit rebinding to this plan at the approval, writer-preflight and saved-verification seams. [VERIFIED: retained `supervisor.py` synthetic; `verify.py` verify_synthetic; `preparation.py` approval, real_preparation and verify]

## Current recovery research — source-seeded control admission and clock accounting (2026-11-21)

**Finding:** The saved 31-08 harness creates `attempt / "control-output"` and `control-output / "initial"`, then prepares the marker and dispatches the child. It does not seed the four production admission files into that root before invoking the reader. The actual reader loops over the exact names `("inventory.py", "control.py", "supervisor.py", "owned-launch.py")` and rejects a missing file, symlink, or file not owned by the current user. The failed result is therefore a disposable fixture-closure failure; it does not change or falsify the production source package. The harness already invokes the real admission reader for both initial and retest and checks that the initial diagnostic bytes remain unchanged, so preserve that behavioral coverage. [VERIFIED: retained 31-08 development package `nesturbator-31-06-controls.eZX49zyR/development.py`:221-258; retained 31-07 source package `nesturbator-31-06-controls.24GZyiSr/supervisor.py`:178-190; 31-08-SUMMARY.md:15-29]

The source anchors are:

```python
for name in ("inventory.py", "control.py", "supervisor.py", "owned-launch.py"):
    p = Path(root) / name
    if not p.is_file() or p.is_symlink() or p.stat().st_uid != os.getuid():
        raise ValueError(f"required regular owned source missing: {name}")
```

This production reader checks owned regular non-link file presence but does not compare each file's content digest in this function. The D-26 materialization preflight therefore supplies an independent source/destination digest check before the child runs. This is a static inference from the opened function body. [VERIFIED: retained 31-07 source package `nesturbator-31-06-controls.24GZyiSr/supervisor.py`:185-190; INFERENCE]

```python
control = attempt / "control-output"
control.mkdir(mode=0o700)
(control / "initial").mkdir(mode=0o700)
```

These are the existing fixture-root setup lines; no admission-file seeding occurs between this setup and the first real-reader dispatch. The existing call sites then exercise both `initial` and `retest` and compare the original stdout/stderr hashes after retest. [VERIFIED: retained 31-08 development package `nesturbator-31-06-controls.eZX49zyR/development.py`:221-258; INFERENCE]

### Planner instructions for D-26

- Seed the actual private root passed as `root` to `validate_control_admission` from the hash-pinned retained package, using exactly the four names quoted above. Do not copy the whole package, insert placeholder files, or rely on a name-only manifest. The source pin table for the retained package remains in [31-08-PLAN.md](31-08-PLAN.md#retained-source-pins); a fresh plan must bind the input package and its exact bytes again. [VERIFIED: 31-CONTEXT.md:408-432; 31-08-PLAN.md:68-84]
- Keep the preflight's expected four-name set independent of any shared reader/seeder tuple. Compare the four required admission-file leaves against that independent expectation before dispatch; this is not a claim that the entire `control-output` root contains only those four entries, because its separate `initial` and `retest` layout must remain intact. The seeder can share the production reader's required-file tuple when that stays a small local change, but the preflight must still catch the case where the shared tuple omits a name. [VERIFIED: 31-CONTEXT.md:410-421; retained 31-08 development package `nesturbator-31-06-controls.eZX49zyR/development.py`:221-258; INFERENCE]
- Before copying, require the canonical private destination root, an absent destination leaf, and regular owned non-link sources. Create each destination exclusively. After seeding, check regular-file type, ownership, non-link status and SHA-256 equality for source and destination; reject a missing or extra entry, wrong owner, link, nonregular file or digest mismatch before child dispatch. Keep the preflight cheap and local to fixture construction/admission. [VERIFIED: 31-CONTEXT.md:416-432]
- Retain the existing production admission-reader execution on both initial and retest paths. The preflight establishes the bytes and layout it will read; only the real reader invocation proves the production behavior. Preserve the initial diagnostics while checking retest path isolation. [VERIFIED: 31-CONTEXT.md:418-421; retained 31-08 development package `nesturbator-31-06-controls.eZX49zyR/development.py`:221-258]
- Keep edits local to the fixture seeder and admission preflight. Do not replace the launch path or remove independent security rejection, cleanup, saved-verifier or later-stage controls. If a wrong-owner fixture cannot be represented without privilege, preserve that limitation and inspect the actual owner predicate rather than claiming the rejection was exercised. [VERIFIED: 31-CONTEXT.md:426-432,449-452]

The context cites Python 3.14's [`shutil` documentation](https://docs.python.org/3.14/library/shutil.html) for the fact that `shutil.copyfile` replaces an existing destination and follows a source symlink by default, while `copytree` copies an entire tree. Keep those as cited API facts; this no-network refresh did not fetch the page. The resulting design constraint is to validate source links and destination absence explicitly and seed only the reviewed files. [CITED: https://docs.python.org/3.14/library/shutil.html; 31-CONTEXT.md:135,426-432]

### Planner instructions for D-27

The prior disposable development check and its saved failure remain terminal. The context states: “The saved child result's 0.592-second elapsed time does not renew or reopen the 60-second authorization that the selected STATE and resume record as spent.” Preserve the original result, diagnostic and process registries; do not replace the failure with a later pass or infer remaining approval from the child result. The summary records that the three started children were reaped and process groups were gone, while formal launch preflight, synthetic session, writer preflight and evidence preparation did not start. [VERIFIED: 31-CONTEXT.md:436-445; 31-08-SUMMARY.md:20-29,35-46; 31-08-RESUME.md:7-22]

The child script reports its own monotonic interval:

```python
report["elapsed"] = report["ended_monotonic"] - started
report["deadline_met"] = report["ended_monotonic"] <= deadline
```

That is not the supervising allowance clock. A fresh exact plan must record the supervisor's allowance start/end separately from each child/script elapsed interval, include a finite new local allowance and attempt count, and fail closed before later stages when an earlier precondition fails. The plan must pass independent review and receive direct approval before any new timed work. [VERIFIED: retained 31-08 development package `nesturbator-31-06-controls.eZX49zyR/development.py`:421-446; 31-CONTEXT.md:436-445]

Carry forward the prior formal command bounds as plan inputs, not as renewed authority. The reviewed plan recorded:

```text
"$PY" -I "$SYN/supervisor.py" preflight --root "$SYN" --max-seconds 20
"$PY" -I "$SYN/supervisor.py" synthetic --root "$SYN" --max-seconds 120
"$PY" -I "$SYN/preparation.py" preflight --synthetic "$SYN" --out "$SCRATCH/preparation-preflight" --max-seconds 20
"$PY" -I "$SYN/preparation.py" --root "$ROOT" --synthetic "$SYN" --recovery "$RECOVERY" --preflight "$SCRATCH/preparation-preflight/preflight-result.json" --max-seconds 900 --inventory-seconds 120
```

Keep the inherited per-child and per-stage caps, owned-process cleanup, saved-verifier sequence and no-retry rules. A later stage cannot start until its own preconditions pass. The conditional preparation stage still follows the verified synthetic and writer preflight, and its intake/inventory subwindow remains within the total preparation window. [VERIFIED: 31-08-PLAN.md:95-120,130-151; 31-CONTEXT.md:436-447]

The previous plan's direct approval applies only to that plan and its spent development attempt. A new disposable check requires a new exact plan and approval. The reader and archive checks need separate approval of the exact dossier; receipt, rights and overlay remain separately gated, and 31-04 remains blocked pending its evidence dependency. Preserve all earlier terminal attempts and the 31-08 failed files in place. [VERIFIED: 31-08-REVIEW.md:28-36; 31-08-RESUME.md:24-43; .planning/workstreams/mmc2/STATE.md:34-35,152-164; 31-CONTEXT.md:444-453]

### Recovery confidence and sources

- **HIGH:** The four required names, actual reader checks, missing-file cause, initial/retest call path and retained historical outcome are grounded in the opened source package and saved Phase 31 artifacts. [VERIFIED: retained 31-07 source package `nesturbator-31-06-controls.24GZyiSr/supervisor.py`:178-190; retained 31-08 development package `nesturbator-31-06-controls.eZX49zyR/development.py`:221-258; 31-08-SUMMARY.md:15-29]
- **HIGH:** D-26/D-27 fixture, clock, no-retry and approval constraints are locked in current context and selected workstream state. [VERIFIED: 31-CONTEXT.md:408-453; .planning/workstreams/mmc2/STATE.md:34-35,152-164]
- **MEDIUM:** Python copy behavior is cited through the official Python 3.14 docs link already recorded in `31-CONTEXT.md`; the documentation page was not fetched during this no-network refresh. [CITED: https://docs.python.org/3.14/library/shutil.html; 31-CONTEXT.md:135,426-432]

No new test, script, timed work, source change, network evidence retrieval, release action or evidence operation was started. The next action is independent review of Plan 31-09. Any timed check requires the owner's subsequent direct approval of the exact reviewed plan. The former authorization remains spent. [VERIFIED: 31-08-RESUME.md:24-43; 31-CONTEXT.md:434-453; 31-09-PLAN.md:69]
