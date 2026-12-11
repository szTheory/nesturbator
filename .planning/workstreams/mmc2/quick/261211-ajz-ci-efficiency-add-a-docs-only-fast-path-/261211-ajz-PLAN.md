---
quick_id: 261211-ajz
type: execute
autonomous: true
files_modified:
  - .github/workflows/ci.yml
  - .github/workflows/nightly.yml
  - .github/workflows/release.yml
  - CMakePresets.json
  - tests/CMakeLists.txt
  - tests/cmake/ci_required_rollup.cmake
  - tests/cmake/ci_release_push_policy.cmake
  - tests/cmake/provider_receipt.cmake
  - tests/cmake/phase20_hosted_evidence.cmake
  - tests/cmake/phase20_hosted_evidence_controls.cmake
must_haves:
  truths:
    - A docs-only pull request runs `changes`, `hygiene` and `ci-required`; the heavy jobs skip and `CI required` passes.
    - A non-docs pull request runs every heavy job, and a skipped heavy job fails `CI required`.
    - The macOS Intel pull-request lane runs `ci-hash` (build, hash inventory, package) and skips the AccuracyCoin upload; the other five lanes stay on `ci-build`.
    - The nightly workflow runs the full Intel suite in `intel-suite` and reports its result in the rolling issue.
    - Release attestation retries each subject at most three times with 15 s and 30 s backoff and fails the publish job only when all three attempts fail.
    - The existing rollup, release-push-policy, nightly-policy, action-pin, timeout-comment, provider-receipt and phase20 tests still pass.
  artifacts:
    - .github/workflows/ci.yml contains the `changes` job, the `hash_only` Intel matrix row and the gated AccuracyCoin upload.
    - CMakePresets.json contains the `ci-hash` test preset and `ci-hash` workflow preset.
    - .github/workflows/nightly.yml contains the `intel-suite` job and its report wiring.
    - .github/workflows/release.yml contains three bounded attempts for each attestation subject.
  key_links:
    - from: .github/workflows/ci.yml
      to: tests/cmake/ci_required_rollup.cmake
      via: the `--arg docs` jq form and the synthetic docs-only cases
    - from: .github/workflows/ci.yml
      to: tests/cmake/ci_release_push_policy.cmake
      via: the pinned heavy-job guards, ci-required needs list, jq line and Intel matrix row
    - from: .github/workflows/ci.yml
      to: tests/cmake/provider_receipt.cmake
      via: the exact `build (macos-15-intel, ci, ci-hash, true, macos, x64)` job name
    - from: .github/workflows/ci.yml
      to: tests/cmake/phase20_hosted_evidence.cmake
      via: the expected Intel build job name and workflow step
---

# CI efficiency: docs-only fast path, Intel hash-only lane and bounded attestation retry

<objective>
Land three owner-approved CI changes in one plan: classify docs-only pull requests with a
shell/git `changes` job so the heavy lanes skip, run the macOS Intel pull-request lane as a
build-plus-hash-inventory lane while the full suite runs nightly, and bound the two release
attestation steps to three attempts with 15 s and 30 s backoff.

Purpose: cut wasted runner time on docs-only changes and on the slow Intel PR lane without
weakening the required check, six-platform hash equality, nightly coverage or release
attestation.

Output: edited workflows, presets and the policy/fixture tests that pin them.

Note: changing the Intel matrix row changes its GitHub display name. The plan therefore also
updates the exact-name fixtures in `provider_receipt.cmake` and
`phase20_hosted_evidence*.cmake`; these are required to keep release verification and the
existing tests green, not new scope. The Intel PR lane no longer uploads the AccuracyCoin
artifact; the full Intel suite and its evidence run nightly.
</objective>

## Context

Read the current versions of `.github/workflows/ci.yml`, `.github/workflows/nightly.yml`,
`.github/workflows/release.yml`, `CMakePresets.json`, `tests/CMakeLists.txt`,
`tests/cmake/ci_required_rollup.cmake`, `tests/cmake/ci_release_push_policy.cmake`,
`tests/cmake/provider_receipt.cmake`, `tests/cmake/phase20_hosted_evidence.cmake` and
`tests/cmake/phase20_hosted_evidence_controls.cmake` before editing. Tasks are sequential
because Tasks 1 and 2 both touch `ci.yml` and `ci_release_push_policy.cmake`.

<tasks>

<task type="auto">
  <name>Task 1: Add the docs-only `changes` fast path</name>
  <files>.github/workflows/ci.yml, tests/cmake/ci_required_rollup.cmake, tests/cmake/ci_release_push_policy.cmake</files>
  <action>
    In `.github/workflows/ci.yml`, add a `changes` job before `hygiene`, running on `ubuntu-24.04` with the same folded release-push guard used by `hygiene`, `permissions: contents: read`, `timeout-minutes: 5` and a directly-above comment naming run 38288411183 (the 58 s hygiene sample) so the timeout-comment check passes. Declare `outputs.docs_only` from `steps.classify.outputs.docs_only`.

    The `changes` job checks out with `fetch-depth: 0` and `persist-credentials: false`, then runs one `classify` step with `id: classify` and `shell: bash`. Initialize `docs_only=false`. Only when `GITHUB_EVENT_NAME` is `pull_request`, read `git diff --name-only --diff-filter=ACMRT "${{ github.event.pull_request.base.sha }}" HEAD`; when the list is non-empty, start at `docs_only=true` and scan each path with a `case`, resetting to false on the first path that is not `.planning/*`, not `docs/*`, and not exactly `CHANGELOG.md`. Do not treat `README.md` as docs-only. Every non-`pull_request` event leaves `docs_only=false`. Write `docs_only=$docs_only` to `$GITHUB_OUTPUT`.

    Gate `build`, `vector-inventory`, `session-controls`, `asan`, `nofp`, `hash-equality`, `retroarch-e2e` and `perf` with `needs: changes` and prepend `(needs.changes.outputs.docs_only != 'true') &&` to each existing folded `if: >-` guard. Merge existing needs: `build` becomes `[changes, vector-inventory]`, `hash-equality` becomes `[changes, build]`; `perf` gains `needs: changes`. Leave `hygiene` ungated and without a `changes` need.

    Add `changes` as the first entry of `ci-required`'s `needs` list. Add `DOCS_ONLY: ${{ needs.changes.outputs.docs_only }}` to the rollup step's `env`. Change the jq run line to `--arg event "$EVENT" --arg docs "$DOCS_ONLY"` and extend the program with `or ($docs == "true" and .value.result == "skipped")` after the existing perf exception, so a skipped job is accepted only for docs-only runs. Update the trigger-level path-filter comment to explain that the `changes` job classifies the diff, `hygiene` and `ci-required` always run, and the heavy jobs skip on docs-only changes.

    In `tests/cmake/ci_required_rollup.cmake`, extend the captured run-line regex to the `--arg event "$EVENT" --arg docs "$DOCS_ONLY"` form. Add a fourth positional `docs` parameter to `expect` and pass `--arg docs "${docs}"` to jq. Pass `false` for every existing case and in the final per-job loop. Add three cases: docs=true with `build=skipped` expects exit 0; docs=false with `build=skipped` expects non-zero; docs=true with `build=failure` expects non-zero.

    In `tests/cmake/ci_release_push_policy.cmake`, add `docs_guard` (`needs.changes.outputs.docs_only != 'true'`), `gated_guard` (`(${docs_guard}) && (${release_push_guard})`) and `gated_perf_guard` (`(${docs_guard}) && ${perf_guard}`). In `check_policy`, expect `gated_perf_guard` for `perf`, `required_guard` for `ci-required`, `release_push_guard` for `hygiene` and `changes`, and `gated_guard` for the other jobs. In `run_selftest`'s guard loop, assert the same expected strings while still setting `component_${job}` to `release_push_guard` for the event cases. Update the pinned `needs` fragment to `[changes, hygiene, vector-inventory, session-controls, build, asan, nofp, hash-equality, retroarch-e2e, perf]` and the pinned jq fragment to the new expression. Update the "skipped build accepted" mutation's old and new jq strings to the new expression.
  </action>
  <verify>
    <automated>rm -rf /tmp/nesturbator-261211-ajz-rollup && cmake -DCI_YML=.github/workflows/ci.yml -DJQ="$(command -v jq)" -DWORK=/tmp/nesturbator-261211-ajz-rollup -P tests/cmake/ci_required_rollup.cmake && cmake -DROOT="$PWD" -DSELFTEST=ON -P tests/cmake/ci_release_push_policy.cmake && yq eval '.' .github/workflows/ci.yml >/dev/null</automated>
  </verify>
  <done>The rollup self-test passes with the new docs cases; the release-push-policy self-test passes with the new guards; `ci.yml` parses as YAML.</done>
</task>

<task type="auto">
  <name>Task 2: Make the Intel PR lane hash-only and add the nightly Intel suite</name>
  <files>.github/workflows/ci.yml, .github/workflows/nightly.yml, CMakePresets.json, tests/CMakeLists.txt, tests/cmake/ci_release_push_policy.cmake, tests/cmake/provider_receipt.cmake, tests/cmake/phase20_hosted_evidence.cmake, tests/cmake/phase20_hosted_evidence_controls.cmake</files>
  <action>
    In `tests/CMakeLists.txt`, add `LABELS hash-inventory` to `runner.write_hashes` (keeping `FIXTURES_SETUP hashes_txt COST 50`) and to `runner.write_hashes.content` (keeping `FIXTURES_REQUIRED hashes_txt`). Both tests already run when the label is selected, so the fixture relationship stays intact.

    In `CMakePresets.json`, add a test preset `ci-hash` inheriting `ci` with `filter.include.label` set to `hash-inventory`. Add a workflow preset `ci-hash` whose steps are configure `ci`, build `ci`, test `ci-hash`, package `ci`.

    In `.github/workflows/ci.yml`, change only the `macos-15-intel` matrix row to `{ runner: macos-15-intel, preset: ci, workflow: ci-hash, hash_only: true, os: macos, arch: x64 }`; the other five rows stay on `ci-build`. Gate the "Upload AccuracyCoin evidence" step with `if: always() && matrix.hash_only != true`. Keep the `archives-*` and `hashes-*` uploads, `check_archives`, and the always-run test-log step on every lane. Update the Intel-row comment to say the PR lane runs the hash inventory only and the full suite runs nightly. The resulting GitHub job display name is `build (macos-15-intel, ci, ci-hash, true, macos, x64)`.

    In `tests/cmake/ci_release_push_policy.cmake`, update the pinned Intel matrix-row fragment to the new row above.

    In `tests/cmake/provider_receipt.cmake`, replace every occurrence of `build (macos-15-intel, ci, ci-build, macos, x64)` with `build (macos-15-intel, ci, ci-hash, true, macos, x64)`, including the four `ci / `-prefixed occurrences. There are eight occurrences; a single replace-all is correct.

    In `tests/cmake/phase20_hosted_evidence.cmake`, update `phase20_expected_build_job_name` so `macos-x64` returns `build (macos-15-intel, ci, ci-hash, true, macos, x64)` and the step `Run cmake --workflow --preset ci-hash`; keep the other five platforms unchanged. In `tests/cmake/phase20_hosted_evidence_controls.cmake`, update the hardcoded Intel entry in the fixture job list to the same name.

    In `.github/workflows/nightly.yml`, add an `intel-suite` job after `session-controls` with the same folded nightly release-PR guard as the other nightly lanes, `runs-on: macos-15-intel`, `permissions: contents: read`, and `timeout-minutes: 39` with a directly-above comment naming run 38645462773. Its steps are: checkout with `persist-credentials: false`; `cmake -P tests/cmake/prepare_scoreboard_baseline.cmake`; `cmake --workflow --preset ci-build`; and an `if: failure()` upload of `build/ci/Testing/Temporary/LastTest.log` with `if-no-files-found: warn`. Update the nightly Intel comment to say the full suite is nightly and PRs run the hash inventory only.

    Add `intel-suite` to the `report` job's `needs`, add `needs.intel-suite.result == 'success' &&` to its `RESULT` expression, add `INTEL_SUITE: ${{ needs.intel-suite.result }}` to its `env`, and add an `Intel full suite: %s` line plus the matching argument to the issue body `printf`.
  </action>
  <verify>
    <automated>cmake -DROOT="$PWD" -DSELFTEST=ON -P tests/cmake/ci_release_push_policy.cmake && cmake -DROOT="$PWD" -DSELFTEST=ON -P tests/cmake/nightly_workflow_policy.cmake && yq eval '.' .github/workflows/ci.yml >/dev/null && yq eval '.' .github/workflows/nightly.yml >/dev/null && yq eval '.' CMakePresets.json >/dev/null && cmake --workflow --preset ci-hash && ctest --preset ci-hash -R '^runner\.write_hashes\.content$' --no-tests=error --output-on-failure</automated>
  </verify>
  <done>The `ci-hash` workflow builds and packages and passes `runner.write_hashes` and `runner.write_hashes.content`; the policy self-tests pass; all edited YAML/JSON parses; the Intel job name is consistent across the workflow and its fixtures.</done>
</task>

<task type="auto">
  <name>Task 3: Bound release attestation retries</name>
  <files>.github/workflows/release.yml</files>
  <action>
    In `.github/workflows/release.yml`, replace the unnamed `actions/attest` step for `subject-checksums: dist/SHA256SUMS` with three bounded attempts. Attempt 1 has `id: attest-sums-1` and `continue-on-error: true`. If it failed, a `sleep 15` step runs. Attempt 2 has `id: attest-sums-2`, `if: steps.attest-sums-1.outcome == 'failure'` and `continue-on-error: true`. If attempts 1 and 2 both failed, a `sleep 30` step runs. Attempt 3 has `id: attest-sums-3`, `if: steps.attest-sums-1.outcome == 'failure' && steps.attest-sums-2.outcome == 'failure'` and `continue-on-error: true`. Follow them with a gate step whose `if` requires all three outcomes to be `failure` and whose `run` prints an `::error::` and exits 1.

    Replace the named `Attest provider receipt` step (`subject-path: dist/provider-ntsc-release.json`) the same way. Keep the exact name `Attest provider receipt` on attempt 1 (`id: attest-receipt-1`) so the release-order policy still finds it; name attempts 2 and 3 `Attest provider receipt (attempt 2)` and `Attest provider receipt (attempt 3)`, with the same 15 s/30 s backoff and all-three-failed gate.

    Keep the existing `Each archive verifies` and `Verify provider receipt attestation` steps unchanged and after the gates. Reuse the existing pinned `actions/attest@1e69f48acb82d1966a394da916b4c1698aa569d6` SHA and add no new action dependency. Add a comment above the first attempt citing the 2026-12-11 transient GitHub transparency-log 500 on `dist/SHA256SUMS` and stating the three-attempt bound; keep the publish job's existing 5-minute cap.
  </action>
  <verify>
    <automated>yq eval '.' .github/workflows/release.yml >/dev/null && cmake -DROOT="$PWD" -DSELFTEST=ON -P tests/cmake/ci_release_push_policy.cmake && cmake -DROOT="$PWD/.github" -P tests/cmake/action_pins.cmake && cmake -DROOT="$PWD/.github/workflows" -P tests/cmake/timeout_comments.cmake</automated>
  </verify>
  <done>Each attestation subject has exactly three attempts with the two backoff waits and an all-failed gate; the release-push-policy, action-pin and timeout-comment checks pass; `release.yml` parses as YAML.</done>
</task>

</tasks>

<threat_model>
## Trust Boundaries

| Boundary | Description |
|----------|-------------|
| pull-request diff → `changes` classifier | Untrusted PR file paths decide whether heavy jobs skip |
| release workflow → GitHub attestation API | A transient upstream failure must not publish unattested assets |

## STRIDE Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation Plan |
|-----------|----------|-----------|----------|-------------|-----------------|
| T-261211-01 | Spoofing | `changes` docs-only classifier | medium | mitigate | Classify only `.planning/*`, `docs/*` and exact `CHANGELOG.md`; never `README.md`; require a non-empty diff; non-PR events always run the full suite |
| T-261211-02 | Tampering | skipped heavy jobs in `CI required` | high | mitigate | Accept a skipped job only when `docs_only=true`; `hygiene` and `ci-required` always run; keep the perf-on-non-PR exception |
| T-261211-03 | Denial of service | release attestation | medium | mitigate | Three bounded attempts with 15 s/30 s backoff; a gate fails the job only when all three fail; verify steps unchanged |
| T-261211-SC | Tampering | GitHub Actions `uses:` | high | mitigate | Reuse the existing pinned action SHAs; add no new action dependency; `hygiene.action_pins` enforces full-SHA pins |
</threat_model>

<verification>
Run from the repository root.

1. Rollup self-test:
   `rm -rf /tmp/nesturbator-261211-ajz-rollup && cmake -DCI_YML=.github/workflows/ci.yml -DJQ="$(command -v jq)" -DWORK=/tmp/nesturbator-261211-ajz-rollup -P tests/cmake/ci_required_rollup.cmake`
2. Workflow policy self-tests:
   `cmake -DROOT="$PWD" -DSELFTEST=ON -P tests/cmake/ci_release_push_policy.cmake`
   `cmake -DROOT="$PWD" -DSELFTEST=ON -P tests/cmake/nightly_workflow_policy.cmake`
3. YAML/JSON parse:
   `yq eval '.' .github/workflows/ci.yml >/dev/null && yq eval '.' .github/workflows/nightly.yml >/dev/null && yq eval '.' .github/workflows/release.yml >/dev/null && yq eval '.' CMakePresets.json >/dev/null`
4. Pin and timeout checks:
   `cmake -DROOT="$PWD/.github" -P tests/cmake/action_pins.cmake`
   `cmake -DROOT="$PWD/.github/workflows" -P tests/cmake/timeout_comments.cmake`
5. Hash lane:
   `cmake --workflow --preset ci-hash`
   `ctest --preset ci-hash -R '^runner\.write_hashes\.content$' --no-tests=error --output-on-failure`
6. Project-required full local workflow, bounded to 30 minutes:
   `timeout 1800 cmake --workflow --preset ci`
7. Registered hygiene suite (includes the modified rollup and policy tests):
   `cmake --workflow --preset hygiene`
</verification>

<success_criteria>
- `ci-required` accepts a skipped heavy job only when `docs_only=true`; the three new rollup cases behave.
- `hygiene` still runs on docs-only PRs and `ci-required` always reports.
- The Intel PR lane runs `ci-hash`, uploads `hashes-macos-x64`, and skips the AccuracyCoin upload; the other five lanes run `ci-build`.
- `cmake --workflow --preset ci-hash` passes, including `runner.write_hashes.content`.
- The nightly `intel-suite` job runs the full Intel suite and feeds the rolling report.
- Each release attestation subject retries at most three times and the gate fails only when all three fail.
- The provider-receipt and phase20 fixtures use the exact new Intel job name.
- `timeout 1800 cmake --workflow --preset ci` passes.
</success_criteria>

<output>
Create `.planning/workstreams/mmc2/quick/261211-ajz-ci-efficiency-add-a-docs-only-fast-path-/261211-ajz-SUMMARY.md` when done.
</output>
