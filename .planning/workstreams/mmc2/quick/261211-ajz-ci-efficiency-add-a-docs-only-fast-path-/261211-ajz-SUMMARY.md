---
phase: quick-261211-ajz
plan: "01"
subsystem: infra
tags: [github-actions, ci, cmake-presets, ctest, attestation, release]

# Dependency graph
requires:
  - phase: 34-compatibility-blockers-and-test-productivity
    provides: the released v0.1.23 workflow baseline and its pinned policy tests
provides:
  - A docs-only `changes` classifier that lets the heavy CI lanes skip while `hygiene` and `CI required` still run
  - A macOS Intel PR lane that runs only the `ci-hash` build/hash-inventory/package path
  - A nightly `intel-suite` job that runs the full Intel suite and feeds the rolling report
  - Three bounded attempts with 15 s/30 s backoff for both release attestation subjects
affects: [ci-workflows, release-workflow, cmake-presets, nightly-workflow]

actuals:
  tokens: 11085
  tasks: 3
  commits: 3

tech-stack:
  added: []
  patterns:
    - "CI docs-only fast path: one `changes` job classifies the PR diff; heavy jobs gate on docs_only and CI required accepts a skip only for docs-only runs"
    - "Hash-only PR lane: a `hash-inventory` CTest label and `ci-hash` workflow preset isolate the hash tests"
    - "Bounded attestation retry: three attempts with 15 s/30 s backoff and an all-failed gate"

key-files:
  created: []
  modified:
    - .github/workflows/ci.yml
    - .github/workflows/nightly.yml
    - .github/workflows/release.yml
    - CMakePresets.json
    - tests/CMakeLists.txt
    - tests/cmake/ci_required_rollup.cmake
    - tests/cmake/ci_release_push_policy.cmake
    - tests/cmake/release_policy.cmake
    - tests/cmake/provider_receipt.cmake
    - tests/cmake/phase20_hosted_evidence.cmake
    - tests/cmake/phase20_hosted_evidence_controls.cmake

key-decisions:
  - "A skipped heavy job is accepted by CI required only when docs_only=true; hygiene and ci-required always run"
  - "The Intel PR lane runs ci-hash; the full Intel suite runs nightly, keeping six-platform hash equality intact"
  - "Each release attestation subject gets exactly three attempts and fails the job only when all three fail"

requirements-completed: []

coverage:
  - id: D1
    description: Docs-only pull requests run changes, hygiene and ci-required; heavy jobs skip and CI required passes.
    verification:
      - kind: unit
        ref: "tests/cmake/ci_required_rollup.cmake (docs=true/build=skipped accepted; docs=false/build=skipped rejected; docs=true/build=failure rejected)"
        status: pass
    human_judgment: false
  - id: D2
    description: Non-docs pull requests run every heavy job and a skipped heavy job fails CI required.
    verification:
      - kind: unit
        ref: "tests/cmake/ci_required_rollup.cmake per-job skipped/failure/cancelled cases with docs=false"
        status: pass
    human_judgment: false
  - id: D3
    description: The macOS Intel PR lane runs ci-hash and skips the AccuracyCoin upload; the other five lanes stay on ci-build.
    verification:
      - kind: integration
        ref: "cmake --workflow --preset ci-hash; tests/cmake/ci_release_push_policy.cmake; phase20/provider-receipt fixtures"
        status: pass
    human_judgment: false
  - id: D4
    description: The nightly intel-suite job runs the full Intel suite and feeds the rolling issue.
    verification:
      - kind: unit
        ref: "tests/cmake/nightly_workflow_policy.cmake (SELFTEST=ON) and yq parse"
        status: pass
    human_judgment: false
  - id: D5
    description: Each release attestation subject retries at most three times with 15 s/30 s backoff and fails only when all three fail.
    verification:
      - kind: unit
        ref: "tests/cmake/release_policy.cmake (SELFTEST=ON, includes removed-gate mutation) and tests/cmake/ci_release_push_policy.cmake"
        status: pass
    human_judgment: false

duration: 31min
completed: 2026-12-11
status: complete
---

# Quick Task 261211-ajz: CI efficiency Summary

**Docs-only CI fast path, a hash-only macOS Intel PR lane with the full Intel suite moved nightly, and three-attempt release attestation retries with 15 s/30 s backoff**

## Performance

- **Duration:** 31 min
- **Started:** 2026-12-11T12:49:14Z
- **Completed:** 2026-12-11T13:19:54Z
- **Tasks:** 3
- **Files modified:** 11

## Accomplishments
- `ci.yml` gained a `changes` job that classifies the PR diff. `build`, `vector-inventory`, `session-controls`, `asan`, `nofp`, `hash-equality`, `retroarch-e2e` and `perf` gate on `needs.changes.outputs.docs_only != 'true'`; `hygiene` and `ci-required` always run. The rollup accepts a skipped job only when `docs_only=true`.
- The macOS Intel PR lane now runs the new `ci-hash` workflow preset (build, hash inventory, package) and skips the AccuracyCoin upload; the other five lanes stay on `ci-build`.
- `nightly.yml` gained an `intel-suite` job that runs the full Intel suite and reports its result in the rolling issue.
- `release.yml` attempts the SHA256SUMS and provider receipt attestations three times each with 15 s and 30 s backoff, and fails the publish job only when all three attempts fail.

## Task Commits

Each task was committed atomically:

1. **Task 1: Add the docs-only changes fast path** - `af515bf` (feat)
2. **Task 2: Make the Intel PR lane hash-only and add the nightly Intel suite** - `351d656` (feat)
3. **Task 3: Bound release attestation retries** - `fdbadc6` (fix)

_Note: Task 3's commit includes the necessary `release_policy.cmake` reconciliation described under Deviations._

## Files Created/Modified
- `.github/workflows/ci.yml` - `changes` classifier, gated heavy jobs, docs-aware rollup, Intel `ci-hash` row, gated AccuracyCoin upload
- `.github/workflows/nightly.yml` - `intel-suite` job and report wiring
- `.github/workflows/release.yml` - three bounded attestation attempts per subject with backoff and all-failed gates
- `CMakePresets.json` - `ci-hash` test preset and workflow preset
- `tests/CMakeLists.txt` - `hash-inventory` label on `runner.write_hashes` and `runner.write_hashes.content`
- `tests/cmake/ci_required_rollup.cmake` - docs-aware jq form and three new cases
- `tests/cmake/ci_release_push_policy.cmake` - docs gates, pinned needs/jq fragments, new Intel matrix row
- `tests/cmake/release_policy.cmake` - narrow allowance for the sanctioned bounded-retry pattern plus an all-failed-gate requirement and a removed-gate mutation
- `tests/cmake/provider_receipt.cmake` - new Intel job display name
- `tests/cmake/phase20_hosted_evidence.cmake` - new Intel job name and `ci-hash` step
- `tests/cmake/phase20_hosted_evidence_controls.cmake` - new Intel job name in the fixture

## Decisions Made
- The `changes` classifier treats only `.planning/*`, `docs/*` and exact `CHANGELOG.md` as docs-only; `README.md` is not docs-only, and every non-PR event keeps `docs_only=false`.
- A skipped heavy job is accepted only for docs-only pull requests; `hygiene` and `ci-required` always run.
- The Intel PR lane runs only the hash inventory; the full Intel suite runs nightly so six-platform hash equality keeps its Intel leg.
- Attestation retries fail the publish job only when all three attempts fail, so a transient upstream error cannot publish unattested assets.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Reconciled `release_policy.cmake` with the sanctioned attestation retry**
- **Found during:** Task 3 verification (`cmake --workflow --preset ci`)
- **Issue:** The existing `release.nonbehavioral_policy` test forbids any `continue-on-error` or step-level `if:` inside the publish job. The plan's prescribed three-attempt retry uses both, so the test failed. A composite action would have preserved that test but broken `ci_release_push_policy`'s pinned `uses: actions/attest@` fragment and moved the attempts out of `release.yml`, contrary to the plan's artifact.
- **Fix:** Kept `release.yml` exactly as the plan specifies and narrowed `release_policy.cmake`: `continue-on-error` is allowed only on the six sanctioned attestation attempt ids, step-level `if:` only with the exact retry conditions, and both all-failed gates are now required. The existing weakening mutations still fail, and a new mutation proves a removed gate is rejected.
- **Files modified:** `.github/workflows/release.yml`, `tests/cmake/release_policy.cmake`
- **Verification:** `release_policy.cmake` (normal and SELFTEST=ON), `ci_release_push_policy.cmake` (SELFTEST=ON), full `cmake --workflow --preset ci` 707/707, and `cmake --workflow --preset hygiene` 15/15
- **Committed in:** `fdbadc6` (Task 3 commit)

---

**Total deviations:** 1 auto-fixed (1 blocking)
**Impact on plan:** The reconciliation preserves the release gate's protective intent (publication still fails on an unattested release, and every other weakening construct is rejected) while enabling the owner-approved bounded retry. No product scope change.

## Issues Encountered
- `accuracycoin.activation` requires an exact clean checkout. The untracked GSD quick-task directory made `git status --porcelain` non-empty, so the first full CI run failed that test. The final full CI ran with the plan directory temporarily outside the tree and passed 707/707; the directory was restored afterwards. This was an environmental artifact of the GSD run, not a code defect.

## Verification

- `tests/cmake/ci_required_rollup.cmake` (docs and non-docs cases) - pass
- `tests/cmake/ci_release_push_policy.cmake` (SELFTEST=ON) - pass
- `tests/cmake/nightly_workflow_policy.cmake` (SELFTEST=ON) - pass
- `tests/cmake/release_policy.cmake` (normal and SELFTEST=ON) - pass
- `tests/cmake/action_pins.cmake` (47 keys) - pass
- `tests/cmake/timeout_comments.cmake` (23 lines) - pass
- `yq` parse of `ci.yml`, `nightly.yml`, `release.yml`, `CMakePresets.json` - pass
- `cmake --workflow --preset ci-hash` plus targeted `runner.write_hashes.content` - pass
- `timeout 1800 cmake --workflow --preset ci` - 707/707 pass
- `cmake --workflow --preset hygiene` - 15/15 pass

## Next Phase Readiness
- Ready for the orchestrator's docs-only commit and PR. No product source changed; only workflows, presets and their policy/fixture tests.
- The new required check remains `CI required`, which always reports and always includes `hygiene`.

---
*Quick task: 261211-ajz*
*Completed: 2026-12-11*

## Self-Check: PASSED

- SUMMARY.md exists at the requested path.
- Commits `af515bf`, `351d656` and `fdbadc6` are ancestors of HEAD.
- All eleven modified workflow, preset, test and fixture files exist.
- Full `cmake --workflow --preset ci` passed 707/707 and `cmake --workflow --preset hygiene` passed 15/15.
