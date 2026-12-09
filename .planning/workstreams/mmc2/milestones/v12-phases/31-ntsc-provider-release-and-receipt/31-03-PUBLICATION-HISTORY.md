---
phase: 31-ntsc-provider-release-and-receipt
plan: "03"
type: execute
wave: 3
depends_on: ["31-02"]
files_modified:
  - tests/cmake/provider_receipt.cmake
  - docs/releases.md
autonomous: true
requirements: [PROVIDER-01, PROVIDER-02, PROVIDER-03, DELIVERY-01, RECEIPT-01, BOUNDARY-01]
estimate:
  tokens: 28500
  raw_tokens: 28500
  tasks: 3
  confidence: low
must_haves:
  truths:
    - "Explicit Phase 31 local and hosted routes reach the existing validators with the pinned Phase 31 ancestry, and hosted candidate/main retains strict title proof. Existing reset routes still require their original identity."
    - "One clean exact-source candidate passes the unchanged full workflow with its required campaigns and all three package outputs."
    - "The normal enabled pre-push hook runs in a dedicated Git directory whose complete local-only history is the reviewed candidate's outgoing commits."
    - "The candidate, resulting main, Release Please PR and tagged release each have their own exact checked source identity and required CI evidence."
    - "The new non-draft patch contains the corrected guides and bounded metadata, with all expected archive contents, checksums and exact-source attestations verified."
  artifacts:
    - {path: "tests/cmake/provider_receipt.cmake", provides: "Explicit guarded dispatch and offline controls in the existing provider.receipt.controls"}
    - {path: "docs/releases.md", provides: "Internal commands and constraints for the Phase 31 verification modes"}
    - {path: "build/phase31-evidence-repair-01/local-acceptance.json", provides: "Generated acceptance identity outside the source worktree"}
    - {path: "build/phase31-evidence-repair-01/release-evidence.json", provides: "Source-bound linked candidate, main, release PR and release source evidence"}
    - {path: "build/phase31-evidence-repair-01/release-assets/SHA256SUMS", provides: "Public release checksum manifest kept with all archived proof"}
  key_links:
    - {from: "tests/cmake/provider_receipt.cmake", to: "CMakePresets.json", via: "Phase 31 local mode calls the existing acceptance producer and unchanged ci workflow"}
    - {from: "tests/cmake/provider_receipt.cmake", to: "build/phase31-evidence-repair-01/release-evidence.json", via: "Phase 31 hosted candidate and main call the existing strict source, CI and title evidence validators"}
    - {from: "build/phase31-evidence-repair-01/release-evidence.json", to: ".github/workflows/release.yml", via: "Observed Release Please source/tag and exact same-head job records"}
---

<objective>
Qualify the exact Phase 31 provider candidate, deliver it through the protected release path and retain the published evidence needed for a separately approved receipt.
</objective>

<execution_context>
@~/.codex/gsd-core/workflows/execute-plan.md
@~/.codex/gsd-core/templates/summary.md
</execution_context>

<context>
@AGENTS.md
@.planning/VERIFICATION-POLICY.md
@.planning/DISCUSSION-POLICY.md
@.planning/workstreams/mmc2/ROADMAP.md
@.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-CONTEXT.md
@.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-DISCUSSION-LOG.md
@.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-RESEARCH.md
@.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-01-SUMMARY.md
@.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-02-SUMMARY.md
@.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-03-BLOCKER.md

Dependency graph: 31-02 supplies the product edits, source binding and offline reader proof. The dispatch repair and its focused control precede local qualification, followed by the normal hosted delivery and publication. This plan supplies the actual Release Please output and immutable evidence to 31-04. Use the absolute PLANNING_ROOT recorded from the original checkout. SOURCE is the absolute isolated candidate worktree selected in 31-01, BRANCH is its existing `phase/31-ntsc-provider-release-and-receipt`, and BASE is the pinned Phase 31 commit `bf9aacb3244ea40b2c2afb62651ef063c7452c1f`. EVIDENCE is the resolved absolute `$PLANNING_ROOT/build/phase31-evidence-repair-01`, outside SOURCE. Require the new leaf absent including dangling symlinks before allocating it under its canonical owned parent. Preserve the failed `$PLANNING_ROOT/build/phase31-evidence` as evidence and keep it out of every Phase 31 plan 03 invocation and input. Record actual paths, commands, inputs and evidence digests in the summary. Launch long runs in the background under owned process supervision.

Execution admission per D-12 requires independent review and direct owner approval of the exact revised Plan 31-03 contents and SHA-256 before source edits, qualification, hosted reads or release actions. The existing approval covers preparing the plan. Record the reviewed digest and the matching approval before dispatch. Material changes return to review before execution. No rights lookup, receipt-mode invocation or receipt reservation is in this plan.
</context>

<tasks>

<task type="tracer" tdd="true">
  <name>Task 1: Route Phase 31 verification through the existing guarded validators</name>
  <files>tests/cmake/provider_receipt.cmake, docs/releases.md</files>
  <precondition>The exact revised plan digest is independently reviewed and directly approved, and the isolated SOURCE is clean at PLAN02_COMMIT (136bd3a897a460201bb208a583298dc34091c360).</precondition>
  <behavior>
    - `MODE=phase31-local` on the admitted ancestry reaches the existing local missing-ACCEPTANCE check before a work directory or child workflow can start.
    - `MODE=phase31-hosted` with each of `STAGE=candidate` and `STAGE=main`, exact ancestry, `REQUIRE_TITLE_PROOF=ON` and a nonexistent RELEASE_EVIDENCE path reaches the existing missing-file check before any hosted request.
    - Legacy `MODE=local` with a dummy ACCEPTANCE path and legacy `MODE=hosted STAGE=candidate` or `STAGE=main` with a dummy evidence path fail in `pr_reset_load()` with `reset identity requires RESET_BASE` before any write, child workflow or hosted request.
    - Both new modes reject legacy reset flags even when set empty or OFF. Local rejects any supplied STAGE. Hosted rejects a missing or unsupported STAGE, including release, and an omitted, OFF or malformed title-proof value. Unrelated or unavailable ancestry fails before the existing validators.
  </behavior>
  <action>
    Per D-08/D-09/D-12, add the control cases first to the existing `pr_receipt_controls()`. Use bounded subprocess checks matching the exact first-error diagnostic and asserting that no work, acceptance output, release evidence or reset state was created. Reuse Git fixture patterns and CMake-owned scratch. The required hosted matrix has shallow checkouts. To exercise successful ancestry and the actual dispatch with no history fetch, make a scratch copy of the script, assert a single literal replacement of the pinned Phase 31 base with the owned Git fixture's full base, and test a fixture descendant and an unrelated commit. Keep the production script's base constant and production CLI free of test overrides. Install a fail-on-any-request fixture transport through the existing GitHub API facades in that scratch copy before dispatch, and treat a transport call as a failed control. Keep the current legacy usage control, all earlier controls, existing CTest registration and its 15-second timeout.

    Add explicit dispatch branches for `MODE=phase31-local` and `MODE=phase31-hosted`, each calling its existing production validator directly. On either route fail on any defined `RESET_*` variable, including `RESET_KIND`, `RESET_BASE`, `RESET_ROUTE` and `RESET_OBSERVE_CHILD`. Apply the stage and title admission rules from the cases above before resolving evidence or doing hosted I/O. Require SOURCE_DIR to resolve to the actual Git checkout root and verify the pinned BASE is an ancestor of its exact HEAD with bounded read-only Git commands. Reuse `pr_candidate_source_ancestry()` with the full resolved commit values and fail closed if ancestry cannot be established. On the hosted route use `pr_title_requirement()` and require its affirmative result. After these checks, call `pr_local_acceptance()` or `pr_hosted_stage("${STAGE}")`. Extend the mode usage diagnostic. Preserve the existing `pr_reset_observe()` dispatch, its reservation/terminal behavior and legacy child path, all validator checks and time limits, and the existing `MODE=hosted STAGE=release`.

    In `docs/releases.md` document these as internal Phase 31 verification commands. Show the local arguments from Task 2 plus distinct candidate and main invocations from Task 3, their pinned ancestry requirement and the hosted title flag. Keep the historical command examples and describe the existing release stage separately. Commit only these two paths in SOURCE. Review the two-file diff against the controls and offline boundaries before freezing the candidate.
  </action>
  <verify>
    <automated>From SOURCE run `cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON` then `ctest --test-dir build/ci -R '^provider\.receipt\.controls$' --no-tests=error --output-on-failure`. After commit run `git diff --check "$PLAN02_COMMIT..HEAD"` and inspect that committed range for the two allowed paths. Confirm the production guard pins BASE and the actual candidate satisfies `git merge-base --is-ancestor "$BASE" HEAD`.</automated>
    <fails_when>A control fails or reaches a side effect, the protected legacy path changes, strict hosted checks can be bypassed, an existing CTest registration or cap changes, or either edited path is missing from the final candidate.</fails_when>
  </verify>
  <done>Both documented Phase 31 route modes reach the existing validators only after their guard. The existing CTest check proves the new dispatch as well as the original reset stop.</done>
</task>

<task type="auto">
  <name>Task 2: Freeze and qualify one exact local candidate</name>
  <files></files>
  <action>
    Per D-02/D-04/D-08/D-09/D-12, independently review the combined diff against the union of the 31-01/31-02 allowlists and the two-file repair, profile/runtime facts, clean-room boundary, version markers, archive allowlists and scope. Require committed clean candidate, and record BASE, exact commit FROZEN_COMMIT and tree FROZEN_TREE. Retain the exact receipt input manifest from pr_local_manifest's sorted Git-tracked selector and check it includes every edited product input. Resolve current CMake/CTest, system build tools, git and gh without adding packages. Trace the linked CI and title reader API calls and evidence nesting before candidate freeze, preserving endpoint, event, attempt, checkout and job identity. Check the exact main observation and immutable evidence needed by 31-04 against its documented retained-proof route. The original shared-worktree hook's hygiene scan passed. Its formatter scanned 578 local-only commits and rejected historical C/C++ snapshots from unrelated branches. The four original Phase 31 commits had no C/C++ changes. Preserve that finding and check the repaired candidate's outgoing commits against the dedicated push procedure in Task 3. No rights probe is part of this preparation.

    Confirm the candidate is configured by `cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON`. Inspect `ctest --test-dir build/ci --show-only=json-v1` and cache source/selection and fixture closure. Require exactly the current required libretro/profile/receipt checks, install.gameplay, accuracycoin.campaign, accuracycoin.activation, protected observation and regression fixtures plus every unchanged CI preset test. Use the passing focused `provider.receipt.controls` from Task 1, the small existing focused checks from 31-01/02, `cmake -DSOURCE_DIR=. -P tests/cmake/version_consistency.cmake`, `git diff --check "$BASE..$FROZEN_COMMIT"` and the existing protected-input admission controls. Inspect fixture availability and the expected campaign report/baseline hashes before running. Confirm no full-campaign fixture is pulled into an ostensibly cheap check. Avoid repeated focus checks when their exact source-bound evidence already covers the final input.

    Run the Phase 31 local acceptance producer, omitting STAGE and every historical reset/observer flag. Use argv `cmake -DSOURCE_DIR=$SOURCE -DMODE=phase31-local -DBINARY_DIR=$SOURCE/build/ci -DACCEPTANCE=$EVIDENCE/local-acceptance.json -DACCEPTANCE_MARKDOWN=$EVIDENCE/local-acceptance.md -DWORK=$EVIDENCE/local-work -P $SOURCE/tests/cmake/provider_receipt.cmake`, as individually quoted arguments, with cwd SOURCE. Confirm that WORK and both outputs are still absent including dangling symlinks before spawning. Its inner command is exactly `cmake --workflow --preset ci`, four build/test jobs and the existing 1500-second child cap. Enforce a process-tree wall-clock cap of 1800 seconds with a parent supervisor and preserve each stricter configured cap. Retain the configured/actual test selection, terminal exit/log, fresh gameplay report/controls, activation and fresh campaign metadata/report, three locally checked packages, accuracy input fingerprint and bounds. Compare clean source, commit, tree and both manifest/fingerprint bindings before and after. Preserve and diagnose a failure before any bounded in-scope remedy/retest on a new owned evidence path. Preserve any explicit stop. Historical Phase 29, D-39 and Phase 28 campaign limits never supply Phase 31 authority.
  </action>
  <verify>
    <automated>The Phase 31 local command above exits zero within both time bounds and records the unchanged `cmake --workflow --preset ci` command. Run `cmake -DDIR=build/ci -P tests/cmake/check_archives.cmake` only if the producer's recorded archive check is missing and inspect the acceptance JSON and captured fresh test/workflow evidence for each required verdict and source digest.</automated>
    <fails_when>Any preflight guard fails, FULL is off, evidence/report/fixtures are missing or stale, either time budget is exceeded, an expected check is absent or failed, packaged contents differ, source identity drifts, or the producer returns nonzero.</fails_when>
  </verify>
  <done>The three deliverables and required campaigns have current evidence from the same clean frozen candidate. Only that candidate is eligible for release.</done>
</task>

<task type="auto">
  <name>Task 3: Deliver the reviewed exact candidate and verify its published patch</name>
  <files></files>
  <precondition>Task 2 has passing local acceptance bound to FROZEN_COMMIT, FROZEN_TREE and the accepted manifest. The candidate is still clean and its recorded exact base and compatibility review still apply.</precondition>
  <action>
    Per D-01/D-08/D-09/D-12, triage relevant open PRs and verify fresh live main, exact outgoing branch and worktree ownership before pushing. The isolated worktree and any candidate/release evidence worktrees must be clean. Record that the dirty Phase 28 paths belong to unrelated work and preserve them. Unresolved overlap with release source blocks release.

    Set PUSH_REPO to the fresh non-symlink `$EVIDENCE/push-repo` and initialize it with its own Git directory and worktree. Configure origin to the verified authenticated szTheory/nesturbator remote. Fetch current real remote branches into `refs/remotes/origin/*`. Import only the exact Phase 31 branch from SOURCE with `git -C "$PUSH_REPO" fetch --no-tags "$SOURCE" "refs/heads/$BRANCH:refs/heads/$BRANCH"` and check it out. Require it to be the only local branch and its HEAD and tree to match FROZEN_COMMIT and FROZEN_TREE. Require clean porcelain including untracked files, confirmed same real origin, and no ref overrides or grafts. Enable the tracked repository hook with the documented repository-local `git -C "$PUSH_REPO" config --local core.hooksPath .githooks`. Verify the effective path and executable `.githooks/pre-push`, and verify that the hook and its hygiene/format helper bytes match the frozen candidate.

    Just before push refresh the remote refs and repeat the read-only inventory. Compare the sorted hook selection `git -C "$PUSH_REPO" rev-list --branches --not --remotes` against the sorted verified candidate range `git -C "$PUSH_REPO" rev-list "$BASE..$FROZEN_COMMIT"` and the outgoing commits from the reviewed branch using the freshly fetched origin refs. Require equal sets, current origin/main at the reviewed base and no unexpected existing destination branch. Inspect each selected commit with the formatter's actual path filter and confirm no outgoing C/C++ paths. Preserve the ref/commit and path evidence. An unexpected set, source/tree identity or live-main movement blocks the planned push pending diagnosis and review. Push only the verified branch with `git -C "$PUSH_REPO" push --set-upstream origin "refs/heads/$BRANCH:refs/heads/$BRANCH"` with the normal hook enabled and no force or bypass. Retain the hook output and compare the live remote branch SHA to FROZEN_COMMIT. Keep all unrelated branches and worktrees intact.

    Open the PR once after internal review and its fixes are incorporated. Immediately before open verify the fresh live base and exact pushed head. Use release-triggering title `fix(release): align the NTSC provider package and MMC2 metadata` and exact provider-only scope. Use the normal authenticated repository route and protected squash merge. Preserve release/version authority with Release Please. Freeze candidate source and proof, including exact PR head, actual tested synthetic merge from checkout logs, live required rules, successful CI required and current PR title checks, required review, and any required accompanying checks. Observe the correct run ID, attempt and required job conclusions. A pending check is a wait. A wrong SHA, duplicate or ambiguous run, loss of title proof or failure is a stop for diagnosis.

    Draft schema_version 1 RELEASE_EVIDENCE at `$EVIDENCE/release-evidence.json` with object parents local_candidate, candidate, main, release, linked_ci and linked_title. Populate local_candidate.commit/tree_sha/input_manifest_sha256 from local acceptance and candidate.pr_number/head_sha from live PR identity. Use `cmake -DSOURCE_DIR=$SOURCE -DMODE=phase31-hosted -DSTAGE=candidate -DREQUIRE_TITLE_PROOF=ON -DRELEASE_EVIDENCE=$RELEASE_EVIDENCE -P $SOURCE/tests/cmake/provider_receipt.cmake`, with individually quoted arguments and cwd SOURCE, to populate exact candidate CI, title and tested merge. Confirm data types and that the actual writer can set each descendant before running it. Preserve the pre/post evidence and actual log bytes at their exact SOURCE-relative paths, including build/phase28-normal/title-logs (the existing ordinary title log path in the new isolated checkout) and build/provider-ci-checkouts. Use no old checkout or log. Immediately before squash merge refresh live exact head/base, required checks, recorded title and mergeability. Use the match-head option. Record the resulting implementation main and its source diff relative to the verified candidate tree.

    Discover the generated Release Please PR promptly after the candidate merge, identify it by bot/branch, candidate resulting-main base and allowed version-only diff, and arrange to capture its exact open head, synthetic tested merge and green current title proof before it can merge. If automation could merge before evidence is secured or before the resulting-main gate/cleanliness checks, suspend auto-merge on that exact generated PR through the ordinary release controls until those prerequisites and exact-head CI are met, then perform the same protected squash merge. Leave the release PR's source/head/title unchanged. Use `cmake -DSOURCE_DIR=$SOURCE -DMODE=phase31-hosted -DSTAGE=main -DREQUIRE_TITLE_PROOF=ON -DRELEASE_EVIDENCE=$RELEASE_EVIDENCE -P $SOURCE/tests/cmake/provider_receipt.cmake`, with individually quoted arguments and cwd SOURCE, only after resulting-main CI is green and while the release PR still supplies its exact at-merge title evidence. Capture main push CI and the generated PR identity/title proof. Where the observer first needs later green main CI, capture the open release PR identity/title proof promptly in owned scratch while it is available, then complete main observation without re-running CI. Preserve required Nightly checks for the actual policy and exact heads. All observation uses the Phase 31 evidence tree alone.

    Per D-01/D-09, let Release Please determine the actual patch version. Before merge recheck the generated PR's exact base/head, green required/title CI, source-only version delta and tagged-release prerequisites. Record exact PR CI attempt, merge-tested SHA and title proof, then complete normal protected release merge/publication. Require the called full CI in Release on the exact tagged push commit, the normal publication job, its release asset/attestation checks, and the applicable release-main checks. A skipped redundant ordinary CI run on a generated release commit is handled under docs/releases.md's current release-commit CI ownership. Keep the standing 30-minute ceiling and each stricter job cap; inspect success and useful timing without triggering duplicate runs. Diagnose a failure before any authorized retry and preserve already recorded original outcomes.

    After publication run the existing `MODE=hosted STAGE=release` with REQUIRE_TITLE_PROOF=ON, the same SOURCE_DIR and absolute RELEASE_EVIDENCE path. Verify the observed non-draft tag/source, forward version-only delta and linked release PR/source records. Download current public release assets into `$EVIDENCE/release-assets` using authenticated gh with the existing 180-second download cap. Verify exact 18 archives plus SHA256SUMS, sizes and one checksum per archive. Run `gh attestation verify` on each archive with `--repo szTheory/nesturbator --source-digest` the exact release-source SHA and `--format json` under the existing 45-second per-archive cap, matching the subject archive digest. Retain the verification results. Group each OS/architecture's three archives and run the tagged source's existing check_archives.cmake against every group, using untracked scratch and verifying compared packaged guide/profile/notice/.info bytes against the tag. Verify tagged version consistency and immutable version/source identities. Scope the release summary to the provider side per D-03/D-05/D-06. Use a fresh detached, clean tagged-source checkout at `$PLANNING_ROOT/build/phase31-tagged`, free of prior receipt output. Transfer only this run's ignored relative proof logs into equivalent paths there, hash each against retained evidence, and recheck clean porcelain.

    Handoff per D-10/D-11: record the new resolved evidence root, exact result of the successful Phase 31 main observation, post-merge record and log hashes, and final release evidence digest. Verify the final release evidence preserves the validated main record and its linked hashes. Retain these so 31-04 can use its existing retained-main-proof branch after comparing live record integrity. If exact main proof is missing or changes, stop the handoff for reconciliation of the reader and evidence. Record measured CI timings with a safe efficiency disposition. The live publisher receipt and rights fetch belong to 31-04.
  </action>
  <verify>
    <automated>Compare the hook scope and candidate tree with the saved pre-push checks and verify the pushed ref. Use `gh pr view --json number,headRefOid,baseRefName,mergeCommit,statusCheckRollup` and GitHub Actions run/jobs metadata for the exact PR and resulting-main heads. Compare to candidate/main entries and checkout/title log hashes in release-evidence.json. Compare `git -C "$TAGGED" rev-parse HEAD` and `git ls-remote origin` for the exact observed tag against release-evidence.json. Use `gh release view` for the matching non-draft inventory and completed Release workflow metadata, `shasum -a 256 -c SHA256SUMS` from the owned download directory, the pinned exact-source attestations and the tagged archive checker for each trio.</automated>
    <fails_when>Hook scope contains unrelated commits, local and live candidate heads disagree, required exact-head checks or review are absent/failed/ambiguous, the candidate merge tree differs substantively, main push evidence fails strict reader validation, or the held-open release PR lacks the required distinct tested merge and current title proof. Also fail if tag/tested source mismatches, version/delta is incoherent, a required release job fails or is absent, an asset/attestation/archived contract is missing or mismatched, the retained proof changes, or the tagged checkout is dirty.</fails_when>
  </verify>
  <done>The provider correction and published patch have all required package, CI and source evidence. The receipt preflight can use the exact released inputs and retained main observation. No live receipt attempt has occurred.</done>
</task>

</tasks>

<verification>
Stage evidence in owned external scratch and record exact identities and gates in the selected workstream. Do not substitute one examined head for another. Never trigger a receipt fetch in this plan.

Source coverage across Phase 31:

| Source | Item | Plans |
| --- | --- | --- |
| ROADMAP | Published NTSC provider contract, licensed DABG scenario and bounded MMC2 metadata tied to an exact release and receipt | 31-01 through 31-04 |
| REQUIREMENTS | PROVIDER-01, PROVIDER-02, PROVIDER-03 | 31-01/02 implement, 31-03 qualifies and publishes, 31-04 binds guide/scenario evidence |
| REQUIREMENTS | DELIVERY-01, RECEIPT-01, BOUNDARY-01 | 31-03 delivers the exact patch and handoff, 31-04 owns the separately approved provider receipt |
| RESEARCH | Exact-main isolation, owned profile and metadata validators, required gameplay and campaign bounds, strict real reader identity, exact release chain and external evidence path | 31-01/02 establish checks and source, 31-03 qualifies and delivers |
| RESEARCH | Post-merge evidence shape, tagged and source-bound receipt, pinned one-shot rights lookup and terminal limits | 31-02 provides controls, 31-03 retains the required records, 31-04 runs at its own approval boundary |
| CONTEXT | D-01, D-02, D-03, D-04, D-05, D-06, D-07 | 31-01/02 implement, 31-03 verifies and publishes, 31-04 binds the exact receipt scope |
| CONTEXT | D-08, D-09, D-12 | 31-03 Tasks 1–3 |
| CONTEXT | D-10, D-11 | 31-03 Task 3 retains evidence, 31-04 owns invocation and approval |
</verification>

<success_criteria>
A qualified patch is publicly available with all three deliverables for all supported release platforms and exact provenance. Saved acceptance, CI and asset records can reach the tagged preflight unchanged.
</success_criteria>

<output>
Create `.planning/workstreams/mmc2/phases/31-ntsc-provider-release-and-receipt/31-03-SUMMARY.md` in the selected planning checkout with a provider-only release result and evidence pointers.
</output>
