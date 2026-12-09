# Phase 31 post-release reader recovery

Proposed addendum before Plan 31-04 Task 1. Keep Plans 31-03 and 31-04 and
their evidence unchanged. This addendum is dispatched from the workstream
resume record after independent review and direct approval of its exact bytes.
It does not add a scheduled plan or change the four-plan dependency graph.

## Recommendation and decision

Repair the checked-in hosted reader on a clean branch from revalidated main.
For release PRs with a typed empty run `pull_requests` array, confirm the exact
PR through GitHub's commit-associated PR endpoint and the merged PR detail
already fetched by the release stage. Keep all source, check, title, log and
artifact requirements. Use the qualified reader for one supplemental v0.1.15
observation. Direct approval of this reviewed addendum must explicitly cover
the evidence substitution below for Plan 31-03 and Plan 31-04 Task 1, provided
all checks pass. The frozen original observer attempt remains failed. The later
receipt requires separate execution approval.

| Approach | Disposition |
|---|---|
| Repair the checked-in reader and run it against the frozen release | Recommended. Future release evidence can use the same tested code, and this observation has independently identified verifier and target commits. |
| Use a standalone companion with no project source change | Avoids a project PR now, but duplicates identity checks and leaves the next release exposed to the same failure. An offline fixture is useful to develop the checked-in fix. |
| Treat an empty array or a matching head as sufficient | Reject. A matching head alone cannot show which PR ran the workflow or resolve duplicate runs. |
| Publish another patch or modify a frozen checkout or input | Reject. v0.1.15 is already published and qualified. These changes either expand publication scope or destroy the provenance of existing evidence. |

## Pinned evidence and scope

| Item | Retained identity |
|---|---|
| Candidate PR 75 | Head `cf70498ec7766ee5ccbf1523b269bf5597b70b61`, tested merge `7e9cd0f1d891e2d44eeccf86fa62b57362398d09`, CI `44759035464` attempt 1 |
| Implementation main before the release PR | `59b458f2e0d1ed611571ba440fb0acecf3c4abe4`, CI `44762970303` attempt 1 |
| Release PR 76 | Head `682389e75fe248256f70e23cf98d26f044e232df`, tested merge `82848618e4c5d0fbe376e39bfdd0886533848be3`, title proof `44763046663` attempt 1 |
| Release PR CI | Run `44763046537` attempt 2, `CI`, `.github/workflows/ci.yml`, `pull_request`, `completed/success`, exact PR head |
| Published release and source checks | `v0.1.15`, `9bc313fcf4e128fb1655ec2d68759f0f33a82734`, Release `44770737538` and Nightly `44770737380` |
| Original pre-merge evidence | `build/phase31-evidence-repair-01/release-evidence.json`, SHA-256 `5bb9efee974853b770211a65e0cc9e08d9ebab6877103f2569250f7bb972e5aa` |
| Original post-merge observation | `build/phase31-evidence-repair-01/release-pr-run-postmerge-observation.json`, SHA-256 `d5bfec51a046088f3d52653eb5b749fa35a7deac0a1a0166a4899c6723ae2200` |

The read-only `commits/682389e75fe248256f70e23cf98d26f044e232df/pulls`
probe returned one closed PR 76 with the exact head, implementation main as
its base, the released merge commit, `merged_at` of `2026-11-20T16:10:48Z`,
and title `chore(main): release 0.1.15`. `pulls/76` confirmed the same fields
and a Boolean `merged: true`. The two response shapes are separate contracts.
No separately retained pre-merge workflow-run `pull_requests` association
for PR 76 exists. The `.release_pr` lookup in the retained pre-merge evidence
yields `null`, `.linked_ci.release_pr` was never written, and the retained
post-merge workflow-run observation has `pull_requests: []`. The matching
commit-associated PR list, merged PR detail and exact workflow run record
together form a proposed substitute for the missing run association. Save
them as independent observations. Keep the retained at-merge title bytes and
digest authoritative for title proof. Require the current list and detail
title fields to agree and to match the observed title for this specific
recovery. Require run creation at `2026-11-20T15:24:58Z` before the independently
confirmed PR merge timestamp, and bind the exact run head, event, workflow
name/path, attempt and conclusion to the retained tested checkout. The
reusable reader compares current responses and their time ordering while
preserving historical title evidence.
[GitHub workflow runs](https://docs.github.com/en/rest/actions/workflow-runs),
[commit-associated PRs](https://docs.github.com/en/rest/commits/commits#list-pull-requests-associated-with-a-commit),
[PR detail](https://docs.github.com/en/rest/pulls/pulls#get-a-pull-request),
and [workflow jobs](https://docs.github.com/en/rest/actions/workflow-jobs).

Before approval, preparation consists of this artifact and its review. Source
edits, live reader calls, asset downloads, pushes, and releases stay stopped.
Record direct approval against the independently reviewed addendum SHA-256.
An autonomous invocation from before the reviewed addendum existed supplies
orchestration authority only. Approved implementation files are
`tests/cmake/provider_receipt.cmake` and `docs/releases.md`. Use the current
main release workflow, normal review and the enabled push hooks. This scope
covers opening the repair PR and conditionally squash-merging its exact
verified head after the checks in Task 2. Direct approval must cover that
merge explicitly. Use the Conventional Commit title
`chore(ci): recover merged release PR evidence`. Release Please 17.6.0
documents `chore` as non-releasable by default. A main push still starts the
repository's Release workflow, whose app can auto-merge a generated release
PR. The static pre-merge review must therefore rule out publication from the
actual repository version, configuration, commit range, and proposal state.
Leave the repair PR open if that proof is missing or conflicting.
[Pinned action dependency](https://github.com/googleapis/release-please-action/blob/45996ed1f6d02564a971a2fa1b5860e934307cf7/package-lock.json#L5129),
[releasable commit types](https://github.com/googleapis/release-please/blob/v17.6.0/README.md#step-1-ensure-releasable-units-are-merged),
[force-tag-creation configuration](https://github.com/googleapis/release-please/blob/v17.6.0/schemas/config.json#L68-L71),
and [release and PR outputs](https://github.com/googleapis/release-please-action/blob/45996ed1f6d02564a971a2fa1b5860e934307cf7/src/index.ts#L175-L214).

Preserve the Phase 28/29 stops, frozen candidate, tagged source, original
acceptance and pre-merge evidence per D-01, D-02, D-08, D-09 and D-12. This
plan has no source package, ABI, behavior, state, workflow, test-cap or
protected campaign change. D-03 through D-07 and the receipt approval and
rights operation in D-10 and D-11 stay in the existing plans. The tagged
script's `MODE=published` validates the prepared linked run records and log
digests. A later receipt dossier must bind the provenance of the supplemental
reader and explain its distinct script and target identities. Keep the tagged
script, its direct approval, all asset/replay gates and the 60-second rights
fetch cap in that separate receipt plan.

<tasks>

<task type="tracer" tdd="true">
  <name>Task 1: Repair only the merged release PR association</name>
  <files>tests/cmake/provider_receipt.cmake, docs/releases.md</files>
  <precondition>The exact addendum is independently reviewed and directly approved. The original evidence hashes match and the release tag peels to the pinned release source.</precondition>
  <behavior>
    - The real hosted release caller succeeds through its final writer for a unique exact run with typed empty associations and a uniquely confirmed exact merged PR, with the original JSON responses preserved.
    - The caller stops on missing or mistyped associations, a nonempty wrong PR association, a missing or mismatched commit-associated PR, duplicate eligible runs or list records, identity drift, an unsuccessful run or job, and a checkout log on the wrong SHA. No failure changes its input evidence.
    - The strict candidate path still rejects an empty PR association even when the commit endpoint could supply a PR. Existing push stages and reset dispatch keep their behavior.
  </behavior>
  <action>
    Per D-08/D-10/D-12, read live main and tag refs with git ls-remote against origin. Require the pinned tag commit and a reviewed main source baseline. If main has advanced, inspect the source and release workflow delta before editing. Stop for a material change in source, workflow, compatibility, authority or scope. Use a new clean phase branch at the revalidated main commit and isolated checkout at build/phase31-reader-repair-01/source. Require the whole owned root absent, including dangling symlinks, before creating it. Keep product changes in the two files above and preserve unrelated worktrees. Use the existing selftest transport seam to drive the production hosted release caller with closed JSON and raw transports. Unknown endpoints must fail without network access. Prove the new empty-array case fails at the expected selector before the repair and succeeds through the real schema 1 writer after it.

    Restrict the alternate linkage to pr_hosted_stage's release PR CI call, passing an explicit context proven from the merged release PR detail and evidence. After validating the actual workflow run list count and JSON field types, require one exact CI workflow name/path, event, head, and PR association record. When an otherwise matching run has a typed array of length zero, query exactly the head commit's associated PR list using pr_gh_api. Require an unambiguous complete result and a uniquely matching object with integer PR number, exact head SHA, exact base SHA and repository/ref, closed state, valid merged_at, exact merge SHA and consistent title with the single PR detail. Require the detail's typed merged Boolean and non-draft state and base identity from the recorded implementation main. Require typed, valid timestamps and run created_at strictly before the matching list/detail merged_at. Use the GitHub UTC timestamp contract and compare whole timestamps at their declared precision. Reject malformed or truncated lists and duplicate qualifying run records even if only one has a direct PR association. A missing array, a bad entry or a nonempty incorrect association cannot open the fallback. Pass the independently confirmed PR relation to pr_live_run_record and its existing validators so the same relation governs selection and record construction. Never alter a raw run response or insert a purported GitHub association into it. Preserve current required checks, successful completion, exact run/attempt, actual checkout log matching the retained tested merge, pre-merge title proofs, release-source checks, tag/publication checks and version delta validation. Document the release-specific fallback and its provenance in docs/releases.md.

    Add negative controls to the same focused fixture set. Use the genuine observed response shapes and synthetic substitutions, assert no writes to the input JSON on failure and preserve the strict candidate empty-association control. Include malformed, mismatch and ambiguity cases, missing/mistyped timestamps and run creation at or after merge. Validate the writer output's identity and retained input objects. Reuse existing in-process fixture setup, batch checks that can share it, and avoid repeated child CMake launches for assertions that can be checked in process. The last Windows ARM64 pass took 14.37 seconds against this test's 15-second cap. Preserve the cap and measure the cost of the added coverage. If the protected test would exceed its cap after removing duplicate setup, stop with a measured remedy for review.
  </action>
  <verify>
    <automated>From the repair checkout configure with `cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON` and use `ctest --test-dir build/ci -R '^provider\.receipt\.controls$' --output-on-failure --no-tests=error` for the targeted controls. Record the expected pre-repair rejection and the post-repair complete writer and negative-control results. Inspect `ctest --test-dir build/ci --show-only=json-v1` for unchanged registration, timeout and intended fixture closure.</automated>
    <fails_when>The repair touches an unapproved path, the offline release caller fails to reach the writer, an invalid identity reaches it, a control uses live transport or writes input evidence on failure, candidate or push behavior drifts, or the existing scope, registrations or caps cannot be preserved.</fails_when>
  </verify>
  <done>The actual release caller accepts one independently proved merged association, preserves every guard in the existing call paths, and writes a valid evidence copy in offline controls.</done>
</task>

<task type="auto">
  <name>Task 2: Qualify the checked-in reader repair</name>
  <files>build/phase31-reader-repair-01/local-workflow.log, build/phase31-reader-repair-01/qualification.json</files>
  <precondition>The focused controls passed and closed fixture transports admit no network access. The reviewed repair diff touches only its allowed files and has no protected input or registration changes. The exact approved addendum covers one local full CI attempt, one repair PR-head full CI attempt, one resulting-main full CI attempt and one resulting-main Release no-publication check. Before each start, bind its source, deadline and remaining active workflow budget and confirm this allowance has not been used.</precondition>
  <action>
    Per D-08/D-09, compare the exact diff, source manifest, protected AccuracyCoin input set, CTest registration, selected fixtures and configured caps before freezing a commit. Confirm live main has no material drift, the release tag identity is unchanged, both original evidence files still hash to their recorded values, and there is enough time to run the full workflow within the current authorized window. Record the exact candidate commit, tree and reader file SHA-256. In the background under an owned process supervisor, run the unchanged cmake workflow preset ci once with the full AccuracyCoin campaign configured. Preserve test caps and a 1800-second wall-clock maximum, cut down to the remaining approved window when it is shorter. At expiry use the owned supervisor to stop the exact local CI process tree. Preserve diagnostics and record the terminal state, or record it as unknown if termination cannot be confirmed. Mark the attempt spent and stop without retry. Verify the three local packages with the existing archive checker. Retain the timestamp, elapsed time, terminal exit, test selection, campaign result and archive checks. This qualification belongs to the repair candidate. It neither replaces nor reruns the existing v0.1.15 qualification. If the run fails or hits a guard, retain the result and stop before requalifying or pushing.

    Obtain bounded source review before pushing. Inspect the normal pre-push selection for this one branch. Use a dedicated clean Git directory if unrelated refs would otherwise enter the selection, keeping the hook enabled and preserving the existing checkout. Push only the qualified repair candidate, open one repair PR with the exact Conventional Commit title above, and monitor its required current-head CI and title/review checks. Bound repair PR-head CI to 1800 seconds from its triggering operation, counting queue time and any shorter remaining active window. Record the live PR head, tested merge, run/attempt, required checks, terminal result and elapsed versus job runtime. If its head/base changes materially or a check fails, stop before accepting or rerunning. Evaluate the critical path and clearly duplicate work using available job/step data. Targeted `act` replay could help a portable job-wiring question, but the observed failure is a GitHub response-shape problem. Use the closed fixture and direct CMake feedback for this repair. Preserve the required hosted Windows ARM64 evidence for the near-cap receipt control.

    After the PR's required checks pass on its exact current head, statically review the effect of a main push. Bind the current `.github/workflows/release.yml`, `release-please-config.json` and `.release-please-manifest.json` to the latest checked main. Confirm the pinned action and its configured versioning, package, changelog and override rules. Start from the published v0.1.15 tag and inventory all main commits since that tag plus the exact proposed squash subject and body. Confirm no releasable commit or override (`Release-As`, breaking change, or PR body commit override), version/config delta, already merged pending release PR, unresolved prior release run, draft release, or open/queued Release Please PR can result in a new release. Verify the current `force-tag-creation` setting affects creation of an otherwise eligible release, and does not transform this maintenance commit into an eligible release. Require an independent review of the exact static proof and compare the current PR title and head/base to it immediately before any merge. If the inputs are ambiguous, stale, or already show release automation activity, leave the repair PR open and return for a scope decision. No bypass, auto-merge, workflow edits or trigger changes are permitted.

    Once the reviewed proof and direct approval cover the exact PR, squash-merge with the normal match-head guard, the exact reviewed chore subject and literal body `Repair post-merge CI evidence collection.` Record the reviewed pre-merge tag and release inventories and confirm the resulting main commit and tree contain exactly the qualified delta. Observe required main CI and the Release workflow on that same commit. Each has its own 1800-second wall-clock cap from the merge operation, including queue time and any shorter remaining active window. Verify the Release Please job succeeded with no created release or PR and that the conditional release CI and publish jobs skipped. Check the exact main commit, Release workflow and before/after tag and release inventory again. If unexpected release automation appears after merge, record what actually happened, stop all further work, and return for a new decision. Never manually trigger or advance an unexpected publication. Only continue once the intended merge has landed and the observed main and no-publication checks pass.

    Start a hosted trigger only when the remaining window can support monitoring and enforcing the recorded deadlines for every run it triggers. At a deadline, keep the exact hosted run/attempt identity and available status and diagnostics. If an attributed run is still queued or running, cancel that exact run using the normal GitHub Actions cancel operation and record the terminal cancellation or unknown state if it cannot be confirmed. Mark the allowance spent even if no run record or terminal result appeared. Stop dependent work. No automatic rerun, timeout-based retry, replacement workflow dispatch or fresh window extends a started allowance.
  </action>
  <verify>
    <automated>`git status --porcelain --untracked-files=all`, `git rev-parse HEAD HEAD^{tree}`, `git diff --check "$BASE..$CANDIDATE"` with the recorded main base and repair candidate, `cmake --workflow --preset ci`, `cmake -DDIR=build/ci -P tests/cmake/check_archives.cmake`, and exact commit/run/required-check comparison using `gh pr view` and `gh run view` for the new repair PR. Record `git log v0.1.15..$BASE` with full commit messages before the merge. Use matching main commit/CI and Release job records and tag/release inventories to prove that only the repair merged and the Release workflow did not create a version.</automated>
    <fails_when>Local qualification, required current-head checks, the independent pre-merge release review, required main checks or the Release no-publication check fail, exceed their own time limits, or are ambiguous. Stop before merge if direct approval, current head/base, no-publication proof, or time budget is missing. Stop after merge if a new release PR, tag, draft, package release, or non-skipped publishing job appears, or the merged tree differs from the qualified source delta.</fails_when>
  </verify>
  <done>The verified repair is on main with required current-main CI green and Release workflow evidence showing no new release, and the original release proof still binds v0.1.15.</done>
</task>

<task type="auto">
  <name>Task 3: Produce the supplemental release observation and finish artifact checks</name>
  <files>build/phase31-reader-repair-01/observation/release-evidence.json, build/phase31-reader-repair-01/observation/provenance.json, build/phase31-reader-repair-01/release-assets/SHA256SUMS</files>
  <precondition>The owner expressly approved this evidence substitution, supplemental observation and outstanding Plan 31-03 artifact checks through the exact addendum. The merged repair passed Task 2 within the four separate deadlines. The original evidence and pinned identities still match, the scratch paths are fresh, and the 300-second observer allowance has not been used and fits in the current window.</precondition>
  <action>
    Per D-09/D-10/D-12, create a fresh detached checkout at build/phase31-reader-repair-01/tagged-source from the verified v0.1.15 source. Verify canonical paths and clean tracked/untracked status and copy only the retained title and checkout proof logs at their evidence-relative ignored paths after checking their digests. Copy the immutable pre-merge evidence into the fresh observation directory and verify it before use. Do not run the main-stage title reader after merge. Validate its retained proof ingredients against current live read-only metadata and stop on drift. Before launching the reader, save and compare the separately fetched complete workflow run list, run/attempt record, commit-associated PR response and PR detail to the table and expected timestamps. Require creation before merge and compare the exact run head/event/workflow/path/attempt/conclusion, PR head/base/merge/title and tested checkout. Confirm actual endpoints, paths, typing, title digest, permissions, argv, evidence parents and command caps. Disallow receipt, rights, reservation and reset arguments and environments.

    Save the successful attempt 2 job records from `actions/runs/44763046537/attempts/2/jobs`, the complete effective latest job set for run `44763046537`, and the corresponding required GitHub Actions check-run records. Bind each effective required job to its run ID, stable job/check IDs, original attempt and exact source, with the released head and tested checkout kept distinct. Require the rerun Windows ARM64 job and aggregate `CI required` job/check to belong to attempt 2. Require typed, valid `completed_at` evidence for those jobs/checks and every effective required job/check. Each must conclude success strictly before PR 76's independently confirmed `merged_at`. Correlate checks to Actions jobs and the exact workflow check suite by ID rather than name alone and verify the retained required title proof also completed before merge. A successful job carried forward from attempt 1 is allowed when the effective run job set identifies it on the same run and no subsequent job superseded it. Preserve its recorded attempt rather than representing it as rerun. A run-level `created_at` or `updated_at` value cannot stand in for job/check completion. Stop without invoking the reader if any required completion time or identity cannot be demonstrated. [Workflow jobs by attempt](https://docs.github.com/en/rest/actions/workflow-jobs#list-jobs-for-a-workflow-run-attempt) and [check run detail](https://docs.github.com/en/rest/checks/runs#get-a-check-run).

    Run one background hosted observation from the tagged source as cwd. Use individually quoted argv, in order, consisting of resolved CMake, -DSOURCE_DIR=absolute tagged checkout, -DMODE=hosted, -DSTAGE=release, -DREQUIRE_TITLE_PROOF=ON, -DRELEASE_EVIDENCE=absolute scratch evidence copy, -P, absolute tests/cmake/provider_receipt.cmake from a fresh detached checkout of the exact qualified resulting main commit. Require its script blob and file SHA-256 to equal the qualified repair candidate. Before launch record the executable, exact argv, cwd, release commit/tree, repair candidate and resulting main commits/trees, verifier file SHA-256, original input SHA-256 values and supervisor limit. Preserve the reader's existing 60-second per-call cap and use an outer observation cap of 300 seconds within the remaining 1800-second window. No retry after failure, mismatch, timeout or lost observation. The supplemental record must explicitly distinguish the newer mainline verifier script identity from the tagged product identity and refer to the frozen observer's original terminal failure. Do not change a response to satisfy the reader.

    On success independently compare the written schema 1 JSON and all four linked records, the exact PR head/merge/title proofs, required successful jobs, the observed checkout and log digests, release workflow run, version-only delta, non-draft metadata and tag commit. Check that candidate/main evidence and pre-merge title objects match their immutable inputs and the original input files still have their original hashes. Apply the existing Plan 31-03 archive checks to a fresh ignored release-assets directory only after this verification. Download once with the existing 180-second cap, require 18 exact nonempty archives plus SHA256SUMS, verify one matching checksum per file, and verify all 18 attestations with gh attestation verify for the exact release digest with the existing 45-second per-archive cap. Verify each of the six OS/architecture archive triplets with the tag's existing check_archives.cmake plus source/package byte comparisons. Confirm release metadata and tagged version consistency. Only start work that fits the remaining session bound. If an operation stops after starting, preserve the evidence and stop that operation without retry. A future window may resume a separately approved step that has never started, subject to the recorded limits and stops.

    Record the resulting evidence, proof-log, archive and attestation digests with the verifier/source split and the exact invocation and terminal result. Leave original package release evidence and the failed reader record intact. The addendum ends with evidence for completion of Plan 31-03 and later independent Plan 31-04 dossier preparation. Rights retrieval, receipt reservation/execution, verify-published invocation, tag mutation and package publication are outside this addendum. Mark complete only the checks actually observed.
  </action>
  <verify>
    <automated>Before and after the one supplemental observer call use `git status --porcelain --untracked-files=all`, `git rev-parse HEAD HEAD^{tree}` and `shasum -a 256` over the retained originals, script, evidence and logs. Compare schema 1 objects, exact run IDs/attempts, head/checkouts, required jobs and checks with pre-merge completion timestamps, title/proof and tag/source using Python stdlib JSON, datetime and hashes. After a successful observation, verify `SHA256SUMS`, `gh attestation verify` for each archive's subject and pinned source, the tagged `tests/cmake/check_archives.cmake` for every triplet, and `cmake -DSOURCE_DIR=. -P tests/cmake/version_consistency.cmake` in the detached checkout.</automated>
    <fails_when>Required timestamp or identity evidence is absent, ambiguous, or at or after merge, attempt 2 cannot be tied to the Windows ARM64 and aggregate required successes, a retained input or script digest differs, any live guard or bounded process fails, or a required asset/checksum/attestation/tag comparison fails.</fails_when>
  </verify>
  <done>The v0.1.15 reader observation and all 18 archive checks have independent provenance, or a bounded failure stays recorded with the receipt still unreserved.</done>
</task>

</tasks>

## Capacity and coverage

Use a maximum 1800-second active workflow window and preserve smaller configured
caps. Each full CI attempt, local, repair PR-head and resulting main, has a
separate maximum of 1800 seconds. The resulting-main Release no-publication
check also has a separate 1800-second maximum. Hosted deadlines start at the
triggering operation, count queue time, and never carry across the active window.
Each deadline is further shortened by the remaining window where applicable.
Preserve timed-out attempts as terminal, cancel an exact attributed hosted run
that is still active and stop. A later window may cover only a separately
approved step that has never started, subject to the recorded stops.

Local full CI previously took about eight minutes. The release workflow took
about 13½ minutes, with the macOS Intel CMake job doing most of the work on its
critical path. Nightly took about 14 minutes, driven by its repeated suite check.
These timings support checking inputs and controls before another hosted run.
They do not establish removable hosted coverage. Reserve 300 seconds remaining
for the one supplemental reader and respect the 180-second download and
45-second per-archive attestation caps. Retain one no-retry terminal outcome
for the supplemental reader.

| Source | Coverage in this addendum |
|---|---|
| Roadmap criteria 4 and 5, DELIVERY-01 and RECEIPT-01 | Tasks 1–3 restore the release verification input and finish independent tag/archive proof. Plan 31-04 still owns dossier, receipt and public overlay. |
| Roadmap criteria 1–3, PROVIDER-01/02/03 and BOUNDARY-01 | Same exact tag, provider/ROM/profile/guide/`.info` bytes and scope remain in Plans 31-01 through 31-04. Task 3 checks packaged bytes and binds the release. |
| 31-RESEARCH and observed post-merge failure | Existing production caller and evidence contracts are retained. Tasks 1 and 3 validate endpoint types using observed and closed-transport records. |
| Context D-01 through D-07 and D-11 | Existing source, scope, package and receipt requirements in the approved canonical plans carry forward. |
| Context D-08 through D-10 and D-12 | Tasks 1–3 use clean source and tag checkouts, bounded source and hosted verification, exact pre-merge evidence reuse, protected original reader output and full preflight. |

<output>
Record review and approval or its absence in the selected workstream STATE and
resume file, and capture the outcome in its Phase 31 evidence. The merged repair
and supplemental verification do not on their own close the milestone. Resolve
Plan 31-03's recorded blocker only when its remaining artifact checks pass. Then
use the exact provenance in Plan 31-04 preparation and preserve the separate
direct approval before the one-shot receipt.
</output>
