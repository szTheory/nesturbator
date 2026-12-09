---
phase: 31-ntsc-provider-release-and-receipt
verified: 2026-12-07T06:20:08Z
status: human_needed
score: 6/7 must-haves verified
behavior_unverified: 0
overrides_applied: 0
decision_coverage: {honored: 24, total: 24, not_honored: []}
covered_files:
  - .github/workflows/ci.yml
  - .github/workflows/release.yml
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-01-PLAN.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-01-SUMMARY.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-02-PLAN.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-02-SUMMARY.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-03-ASSERTION-RECOVERY-PLAN.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-03-ASSERTION-RECOVERY-SUMMARY.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-03-DISCOVERY-RECOVERY-PLAN.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-03-DISCOVERY-RECOVERY-SUMMARY.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-03-PLAN.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-03-SUMMARY.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-04-PLAN.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-05-PLAN.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-05-SUMMARY.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-06-PLAN.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-06-SUMMARY.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-07-PLAN.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-07-SUMMARY.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-08-PLAN.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-08-SUMMARY.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-09-PLAN.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-10-PLAN.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-11-PLAN.md
  - .planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-11-SUMMARY.md
  - CMakeLists.txt
  - CMakePresets.json
  - THIRD-PARTY-NOTICES.md
  - docs/nrom-gameplay.md
  - docs/provider-ntsc.json
  - docs/provider-ntsc.md
  - docs/releases.md
  - include/nesturbator.h
  - libretro/nesturbator_libretro.info
  - tests/CMakeLists.txt
  - tests/cmake/check_archives.cmake
  - tests/cmake/info_claims.cmake
  - tests/cmake/provider_profile.cmake
  - tests/cmake/provider_receipt.cmake
  - tests/cmake/qualified_consumer.cmake
  - tests/consumer/CMakeLists.txt
  - tests/consumer/main.c
  - tests/roms/licenses/DABG-ZLIB-LICENSE.txt
  - tests/roms/manifest.txt
covered_digest: v4:sha256:8dfdd862eea9637793144615a6fae4836ab804b08d979605f855da8974097773
re_verification:
  previous_status: human_needed
  previous_score: 6/7
  gaps_closed: []
  gaps_remaining:
    - The later receipt candidate's retained local full-workflow provenance remains unestablished.
  regressions: []
human_verification:
  - test: Resolve the retained local-acceptance provenance for the later receipt candidate
    expected: Recover existing source-bound local workflow evidence for PR 79 or document an explicit acceptance decision about the earlier qualified candidate plus later successful hosted gates.
    why_human: The retained local workflow record concerns the earlier v0.1.15 candidate; it does not establish that the later receipt candidate underwent the required local workflow before CI. A present-day rerun cannot prove that historical ordering.
audit_acknowledged:
  milestone: v12
  at: 2026-12-07
  status: human_needed
---

# Phase 31: NTSC provider release and receipt verification

**Goal:** Downstream integrators can verify the published NTSC provider contract, licensed DABG scenario and bounded MMC2 support against one exact Nesturbator release and its receipt.

**Status:** `human_needed` — the published provider result is independently verified; one required delivery-history claim remains uncertain. Re-verification after correcting the requirement and reconciliation records, with no overrides.

## Observable truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | The published guides agree with the profile and exact release identity, ABI 1, behavior revision 10, state format 4 and the bounded NTSC API contract. | VERIFIED | Read the shipped source guides/profile/header; independently downloaded the public library ZIP in memory. Its profile, both guides, license and notices match the receipt and current source byte hashes. The guides explain version discovery from the header/pkg-config and the separate immutable release receipt. |
| 2 | The admitted licensed DABG route is reproducible and demonstrates meaningful state, input-caused progress, visible native pixels and non-silent PCM with controls. | VERIFIED | `tests/consumer/main.c:762` requires mapped gameplay state, at least 30 X units of movement, changed player-sweep pixels and nonzero PCM. `qualified_consumer.cmake` pins the ROM hash, relocates the installed prefix, checks compile/link provenance and invokes positive, no-input, Start-only, refusal-twin, buffer and verdict controls. The exact release Linux job log records `install.gameplay` passing. Manifest, pinned-source guide, Zlib license and notices agree with receipt fields. |
| 3 | The packaged metadata has the bounded MMC2 claim, and automated checks detect omission and broadening. | VERIFIED | `.info` identifies NTSC mapper 9/NES 2.0 submapper 0, exactly 128 KiB PRG/CHR and exclusions. `info_claims.cmake:601-614` rejects absent, broadened and duplicate MMC2 clauses/exclusions. CTest registration is active; exact release log records `libretro.info_claims` and its self-test passing. Archive verification passed in all six release lanes. |
| 4 | A qualified clean-worktree candidate passed the required source-bound local workflow and exact delivery gates, with verified public archives. | UNCERTAIN — WARNING | Exact candidate, main, release PR and tagged-release hosted gates and public archive identities are verified. Retained local full-workflow records bind earlier PR 77 candidate `5a0fea61...` and PR 75 candidate `cf70498...`. Neither establishes local acceptance for receipt candidate PR 79 head `5a1c028...` or the later receipt metadata changes. See the provenance question below. |
| 5 | The normal workflow publishes a fresh receipt binding release/source, packages, profile/guides, DABG rights/scenario and real CI run/attempts, with provider-only scope. | VERIFIED | Public v0.1.20 is immutable at `939bfbed...`; receipt SHA-256 `1cc746f3...` matches live asset metadata. Independently matched all 19 receipt asset records and 18 checksum lines. All four linked run/attempt/head identities have successful live outcomes. The tagged publish job's archive verification, receipt generation/attestation, tamper negative, upload and published metadata verification steps passed. Receipt schema is 3/`provider-release-asset`; no top-level attempt object is claimed. Guides explicitly reserve LibFuturo/host/gameplay acceptance for downstream. |
| 6 | All six v12 requirements have an explicit evidence mapping and a preserved consumer boundary. | VERIFIED | `31-11-RECONCILIATION.md#requirement-evidence-matrix` maps every requirement and preserves scope. Reconciliation, summary and REQUIREMENTS now explicitly mark DELIVERY-01 partial; five requirements are complete and one remains open. |
| 7 | The expired v0.1.15 recovery route is excluded from current readiness while its history remains. | VERIFIED | Plans 31-04/09/10 are `superseded` by 31-11. `phase-plan-index 31 --ws mmc2` has no incomplete or ready plans. Earlier halted plans and stop records remain. D-11 remains historical; D-30 selects the normal release asset route. Live v0.1.15 is still immutable and lacks a receipt asset. |

**Score:** 6/7 truths verified; zero behavior-unverified truths. Truth 4 is an evidence/provenance uncertainty, not a demonstrated source defect.

## Artifacts and wiring

| Artifact | Substantive content and connection | Status |
|---|---|---|
| `docs/provider-ntsc.md`, `docs/provider-ntsc.json`, `docs/nrom-gameplay.md` | Complete compatibility, lifecycle, frame/input/video/audio, storage and scenario contract. CMake installs them into the library component; archive checker verifies source bytes; receipt binds their hashes. | VERIFIED |
| `tests/consumer/main.c`, `tests/cmake/qualified_consumer.cmake` | Real public C API consumer and strict moved-prefix build/run driver; wired as `install.gameplay` in `tests/CMakeLists.txt:2321`. | VERIFIED |
| DABG manifest, license and `THIRD-PARTY-NOTICES.md` | Exact source/ROM, Zlib permissions/restrictions and notice distribution paths; license/notices installed in library ZIP. No ROM bytes in component archive. | VERIFIED |
| `.info`, `info_claims.cmake` | Bounded support clause and active positive/negative parser checks, registered in CTest and archive validation. | VERIFIED |
| `provider_receipt.cmake`, `release.yml`, `ci.yml` | Production generator validates GitHub release/assets/checksums and CI identities. Release waits for reusable exact-source CI, uploads and attests receipt while draft, then checks immutable published assets. | VERIFIED |
| `31-11-RECONCILIATION.md` | Explicit primary-evidence matrix, public identities, CI timing and limits. Its local acceptance attribution now explicitly marks DELIVERY-01 partial. | VERIFIED with provenance warning |
| `31-VERIFICATION.md` | This report supplies the phase verification artifact; it was absent before verification, as expected by Plan 31-11's post-plan gate. | CREATED |

The generic `verify.artifacts` query initially found the reconciliation and the expected not-yet-created report. The generic path-matching key-link query is not a substitute for the manual external-asset trace below.

| Link | Actual data source and path | Result |
|---|---|---|
| Release → receipt → assets | Live GitHub release ID 471806882; receipt asset 843875940; every listed asset ID/name/size/digest compared to the live API. | VERIFIED |
| Receipt → package contract | macOS arm64 library asset 843871141 digest recomputed; ZIP member bytes compared to receipt inputs and source files. | VERIFIED |
| Receipt → CI | `linked_ci` run IDs/attempts/head SHAs compared to live attempt records; current required jobs inspected. | VERIFIED |
| Source scenario → executed behavior | Active CTest registration invokes the moved-prefix driver and actual consumer; exact release Linux job 146395826413 log shows pass. | VERIFIED |
| Requirements → evidence | Six traceability rows link to the reconciliation matrix. | VERIFIED, with DELIVERY-01 partial |

## Independent read-only checks

No tests, CI, receipt generation, rights fetch, release mutation or LibFuturo operation was run. Public metadata, receipt/package bytes and existing job logs were read in memory; no scratch downloads were written.

| Check | Observed result |
|---|---|
| v0.1.20 release/tag | Published, non-draft, immutable; tag resolves directly to source commit `939bfbed1c72586fa101959794b60039f31754e8`; 20 assets. |
| Receipt and library digests | Receipt `1cc746f36378156af9a089072b8bf90c4846c04b8f77ac19dea926f0bedd8a66`; macOS arm64 library `a9d148778738d3946b03d9bfbfa3942ec456df709e4ce5c0607d87216994194f`. Both match GitHub. |
| CI run identities | Candidate 47706078755/1, main 47718850181/1, release PR 47746577390/1, release source 47748491756/1 all completed successfully on receipt-recorded heads. Main `perf` and release `ci / perf` were allowed skips under `ci.yml` rollup policy. |
| Exact release Linux behavior | Job 146395826413: `install.gameplay` 5.85 s, `libretro.info_claims` 0.02 s, self-test 0.35 s, `provider.profile` 0.08 s, profile controls 1.67 s, receipt controls 2.88 s; 699/699 passed in 339.30 s. These are existing hosted observations, not fresh local test claims. |
| Release publication | Six archive verification lanes passed; publish step verified archives, receipt attestation, changed-archive rejection, draft assets, publication and immutable published metadata. |
| Historical release | v0.1.15 remains immutable and receipt-less. |
| Plan readiness | No incomplete/ready plan; superseded plans excluded. |

No phase-declared shell probe or `<human-check>` block was found. Superseded timed reader/overlay stages were not invoked. The optional terminal Nightly failure remains outside the required release gate and was not restarted.

## Requirements coverage

| Requirement | Relevant plans | Status | Evidence |
|---|---|---|---|
| PROVIDER-01 | 31-01, 31-11 | SATISFIED | Published ZIP/profile/guides agree; profile controls passed on release source. |
| PROVIDER-02 | 31-01, 31-11 | SATISFIED | Source-mapped scenario with real positive and semantic negative controls; pinned rights/notices; exact release behavior passed. |
| PROVIDER-03 | 31-01, 31-11 | SATISFIED | Bounded metadata, omission/broadening controls, active CTest and archive checks. |
| RECEIPT-01 | 31-02, 31-11; later release tooling | SATISFIED under D-30 | Immutable release asset binds actual inputs/assets and live successful CI. |
| DELIVERY-01 | 31-03, 31-11 | PARTIAL — WARNING | Current hosted delivery and artifacts verified; exact later candidate's retained local prerequisite is not established. |
| BOUNDARY-01 | 31-01, 31-11 | SATISFIED | Provider-only scope explicit in shipped guides; no consumer or broad hardware claim. |

No orphaned requirement was found. The decision coverage query reports 24/24 trackable decisions honored, with no unhonored entries; this heuristic result does not resolve the separate local-provenance warning. No `must_haves.prohibitions` block was found in phase plans.

### Re-verification and remaining counts

The corrected reconciliation and summary preserve the earlier local candidate identities and no longer claim they prove local acceptance of PR 79. REQUIREMENTS contains five completed requirements and one unchecked partial requirement, DELIVERY-01. ROADMAP leaves the sole v12 phase open with `human_needed`. The phase index has 10 summarized indexed plans, no incomplete or ready plans, and three superseded plans excluded from readiness. Summarized halted plans remain historical records; 10 summaries do not mean ten successful executions. The milestone has 0/1 accepted phases pending the delivery-history decision.

STATE frontmatter and current position now agree: 10/10 plan summaries, 0/1 accepted phases, 6/7 verified truths, DELIVERY-01 partial and the owner closeout decision next. This is a provenance decision for historical closeout; the state does not call for another product release or hosted retry.

The final hygiene refresh checked the reconciliation after removal of its formatting spaces. Its DELIVERY-01 partial result is unchanged and it has no trailing whitespace. The fingerprint command returns the same digest because ordinary planning-root evidence documents are inert; its covered implementation and automatically included phase PLAN/SUMMARY files remain unchanged.

No new product input, published asset, runtime result or verification override was introduced during this refresh. The previously verified product truths retain the evidence above. No additional gaps or regressions were found, and the report remains `human_needed` rather than `passed`.

### Advisory (new scope, unevidenced)

None.

## Test quality and anti-pattern review

| Test | Active / strength | Verdict |
|---|---|---|
| Installed gameplay | Active; real replay, public API state/output predicates, independent twin refusal/buffer checks, no-input/Start-only controls and strict package relocation. | Behavioral proof for the bounded scenario. Source-mapped semantics are distinguished from historical supporting hashes; no general title/hardware claim. |
| Profile and controls | Active; contract values and guide digest checked against public/header arithmetic and mutation controls. | Value/contract proof. |
| Metadata self-test | Active; missing and broadened support clauses must produce named errors. | Independent negative controls. |
| Receipt controls | Active; complete positive receipt, wrong identity/types/CI/attempt/timing and missing bindings rejected. | Value and failure-path proof; synthetic records prove parser/gate behavior only. Live metadata establishes the published identities. |

No unresolved `TBD`, `FIXME` or `XXX` marker, disabled requirement test, placeholder receipt or disconnected release invocation was found in the inspected phase implementation files. The profile's `candidate-only`/`pending` fields are intentional prepublication metadata; the shipped guide explains the separate receipt binding. The in-progress `release_source` snapshot is also intentional: its required CI jobs completed before receipt generation and the same live workflow later succeeded.

The disconfirmation pass found one partial requirement (local acceptance provenance), distinguished synthetic receipt/verdict controls from real gameplay and release observations, and checked negative wrong-release/attempt/checkout and failed-required-job paths in the actual validator. It found no additional source blocker.

## Remaining decision

The current publisher receipt and package are usable inputs for LibFuturo's own qualification. The milestone's stronger delivery-history assertion cannot yet be marked fully verified: retained local acceptance names the earlier v0.1.15 source, while the release receipt names PR 79 and later release tooling changes. Exact hosted qualification is independently green and does not prove when a local prerequisite occurred.

First recover any existing exact-source local acceptance log/manifest for the later candidate. If none exists, the owner must explicitly decide whether the earlier qualified provider implementation plus the later complete hosted qualification is acceptable for historical closeout and have that decision recorded in the requirement or verification override. A new present-day local run would supply current confidence but cannot establish the historical pre-push ordering. Do not silently rewrite that claim, rerun a terminal hosted job, modify an immutable release or publish another version for this planning question.

The warning is local to milestone provenance. No LibFuturo acceptance or source defect is inferred, and no additional product release is needed.
