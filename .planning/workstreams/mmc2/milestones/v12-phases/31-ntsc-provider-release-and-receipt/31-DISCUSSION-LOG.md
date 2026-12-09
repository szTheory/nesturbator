# Phase 31: NTSC provider release and receipt - Discussion Log

> **Audit trail only.** The decisions for planning and execution are in
> [31-CONTEXT.md](31-CONTEXT.md).

**Date:** 2026-11-19  
**Phase:** 31-ntsc-provider-release-and-receipt  
**Mode:** Autonomous phase discussion under the owner's `$gsd-autonomous` request. Recommended defaults were selected; no owner decision remains open for planning.
**Areas discussed:** Published package identity, licensed gameplay scenario, MMC2 metadata contract, source and CI route, fresh receipt attempt

---

## Revalidated facts

- `git ls-remote` confirmed Nesturbator `main` at
  `bf9aacb3244ea40b2c2afb62651ef063c7452c1f`; the latest published release is
  v0.1.14 at that same commit.
- The exact release machine profile states ABI 1, behavior revision 10, state
  format 4, NTSC qualification and DABG. Its packaged human-readable provider
  and gameplay guides still describe v0.1.12 / revision 9 / format 3. The
  packaged libretro `.info` omits MMC2.
- The original checkout is on the dirty Phase 28 recovery branch and its local
  provider JSON differs materially from the release (revision 18/state format
  7). It is not a valid implementation baseline; Phase 31 needs a new clean
  worktree from freshly revalidated main.
- LibFuturo `main` remains
  `fa1908a9831354cb325f9480be0559d7c5dca687`. It does not show a relocated
  installed NES consumer, NES host or gameplay acceptance.

## Decision comparison

| Area | Recommended choice | Alternative and disposition |
|---|---|---|
| Published package identity | Publish a new patch release with coherent guides and `.info`; let Release Please set its actual version (expected v0.1.15). | A v0.1.14 receipt overlay leaves stale prose and metadata frozen inside the public archives, so it cannot satisfy the selected provider requirements. |
| Licensed gameplay | Keep the existing DABG scenario and its exact source/ROM/license/notice binding. | Reopen Nesteroids or add another game: unnecessary; its manifest-ROM source mapping remains unresolved, while DABG is already the versioned profile scenario. |
| MMC2 metadata check | Extend the existing `libretro.info_claims` and self-test controls with the supported MMC2 clause and omission/broadening mutants. | Add a separate test target/lane: duplicates the existing parser and recurring contract coverage. |
| Source and acceptance | Use a clean exact-main Phase 31 worktree, source-bound preflight, required local workflow and normal candidate/main/release gates. | Edit the dirty Phase 28 checkout: it carries incompatible provider fields and unrelated work and cannot identify the v0.1.14 baseline. |
| Publisher receipt | Create a new post-release one-shot with a fresh attempt identity, exact invocation and limits in the reviewed plan; require direct execution approval. | Reuse Plan 62/63: those attempts and their identities/authorization are terminal. |

## Bounded review synthesis

Two parallel read-only reviews challenged the release and scenario decisions.
The package review agreed that v0.1.14 alone cannot fix the immutable bundled
guides or `.info`, and recommended binding distinct candidate, resulting-main,
release-PR and tagged-release CI identities to the new receipt. It also
identified a required real-record preflight for the post-merge GitHub evidence
reader (merged runs can have an empty `pull_requests` list), exact argv/cwd/output
path validation before reserving the new attempt, and a single 60-second
no-retry DABG rights-text retrieval. The scenario review confirmed that DABG's
pinned source, ROM digest and Zlib notice support the existing boot-to-gameplay,
input-caused movement, native-pixel and PCM predicates. It found no basis for a
new runtime route or broader claim.

Adversarially, the strongest smaller alternative was to keep v0.1.14 and publish
only the receipt overlay. That avoids a second release gate but leaves both
stale provider prose and the inaccurate packaged `.info` unchanged, so it does
not meet PROVIDER-01 or PROVIDER-03. The new patch release is retained. Exact
one-shot limits and invocation are not decided here; the plan must state them
concretely before the owner approves execution.

## Automated discussion choices

- **Published package identity:** `[auto]` publish one patch with corrections; no behavior/API/state change.
- **Licensed gameplay scenario:** `[auto]` retain DABG; no new game or ROM.
- **MMC2 metadata contract:** `[auto]` extend existing parser/tests; do not add a second test lane.
- **Source and CI route:** `[auto]` use a clean worktree from revalidated main and preserve Phase 28 dirty work.
- **Fresh receipt attempt:** `[auto]` new identity and exact reviewed route; wait for direct plan approval before the one-shot.

## Deferred Ideas

- LibFuturo installed-consumer, host and gameplay acceptance remains consumer-owned.
- Conditional RM-015 accuracy investigation and smaller scoped maintenance remain future alternatives after the provider handoff.
- Existing acknowledged project audit artifacts, performance stops, interrupted campaigns, and other terminal receipt attempts remain unchanged.

---

The command above was the next step at the end of the original discussion; the
runtime failure recorded in the resume file superseded it before planning.

## `provider.receipt.controls` runtime recovery — 2026-11-20

| Option | Description | Selected |
|--------|-------------|----------|
| Keep one CTest and optimize its test-only setup | Preserve the registration, all controls and the 15-second timeout; remove duplicate reader-control setup and repeated full-fixture parsing | ✓ |
| Split the controls into multiple CTest entries | Keep 15 seconds on each new entry, but restart the clock and increase aggregate allowed time | |
| Increase the timeout or remove controls | Could make the current job pass sooner, but violates the recorded cap or coverage | |

The owner requested broad, role-based review and automatic application of the
strongest coherent recommendation. The review covered CMake/test performance,
CI/evidence recovery, and an adversarial clean-room/failure-mode pass. Splitting
the test was rejected because it would give subtests separate 15-second clocks.

The selected recovery keeps the full valid receipt for positive and late-stage
archive/checksum/attestation controls, while using compact inputs only for
negative cases that still pass all preceding guards and independently reach
their intended error. The wrong-checkout child should exercise the production
release-stage guard without rerunning the entire reader suite. It must require
an actual nonzero child exit and the expected rejection, preserve the evidence
digest, and keep the closed transport. Mark the single existing CTest
`RUN_SERIAL` as a scheduling safeguard, then inspect its cost in full-workflow
timings.

Official CMake documentation confirms `execute_process(TIMEOUT ...)` reports a
timeout as a string in `RESULT_VARIABLE`, so a timeout must not satisfy an
expected-failure assertion: [execute_process](https://cmake.org/cmake/help/v3.25/command/execute_process.html).
The official [`RUN_SERIAL` property](https://cmake.org/cmake/help/latest/prop_test/RUN_SERIAL.html)
confirms the target will not overlap other CTest tests.

This discussion authorizes recovery planning only. The exact revised plan must
be independently reviewed and directly approved before source edits or another
hosted check. Run 44805689334 remains terminal and spent; do not retry it, merge
on failed required CI, or begin receipt/rights work.

Next: directly approve the exact reviewed recovery plan with
`$gsd-autonomous --ws mmc2`; no source or CI action starts before that approval.


## Post-merge proof-log recovery — 2026-11-21

The owner chose to update the existing context, continue with replanning after
this discussion, cover both recovery areas in order, and write the context
after the decisions were settled.

The owner selected both parts of the recovery discussion, in order: look for
the exact pinned bytes first, then define a reviewed route if they cannot be
found. The owner selected a separate reviewed evidence route using current
logs as new evidence with new digests and independent identity checks. The
owner also chose to keep changed or recovered captures in a separate
supplemental record, leaving the original release evidence and hashes
untouched.

| Option | Description | Selected |
|--------|-------------|----------|
| Keep the strict stop until byte-identical copies are found | Preserves the current proof contract but leaves the reader blocked if the originals are unavailable. | |
| Search for exact copies first; if unavailable, prepare a separate reviewed route | Preserves original pins while allowing a clearly labeled new observation to be planned with independent identities and new digests. | ✓ |
| Replace the old hashes with current response hashes | Would rewrite the original historical proof and conflate a new response with the old captured bytes. | |

The current checkout response parses to the expected tested merge SHA, but its
raw digest differs from the frozen value. The two retained title-log paths are
also absent. GitHub's official job-log docs describe a plain-text download and
an expiring URL; the retention docs describe configured retention. They do
not promise byte-identical responses on later downloads. Accordingly, any
new response is a fresh observation, not restoration. See the official
[job-log API](https://docs.github.com/en/rest/actions/workflow-jobs) and
[retention guidance](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/enabling-features-for-a-repository/managing-github-actions-settings-for-a-repository).

### Review synthesis

The read-only review group recommended a bounded exact-copy search first, then
a separately reviewed supplemental record if the search fails. The fallback
must preserve the old release evidence and failed observation, bind each
checkout/title log to its exact run, attempt, job, check, PR and commit
identities, and stop on any mismatch or ambiguity. The strongest alternative
is to retain the strict stop indefinitely; that remains appropriate if a new
capture cannot establish the same required identities. A new digest does not
restore the old pin and does not, by itself, authorize the reader.

The earlier PR 76 run-association substitution is already approved and was not
reopened. The 30-minute window expired before the reader or archive download
started. Run `44805689334` remains terminal. This discussion authorizes
planning only; reader, archive, receipt, rights and publication actions remain
outside this step.

### the agent's Discretion — this follow-up

- Use a separate supplemental record for newly captured bytes, with the
  original release-evidence JSON and all original hashes preserved.

### Deferred Ideas — this follow-up

- None. The discussion stayed within Phase 31's release-evidence handoff.


## CTest discovery interpreter recovery — 2026-11-20

Observed local evidence: both retained and current discovery contain 702 tests.
After normalizing source/build roots, every property and command matches except
the Python executable in hygiene.push_format.controls; the receipt test adds
only the planned RUN_SERIAL TRUE property. The baseline candidate used
/usr/bin/python3 (Python 3.9.6); the fresh clone selected
/opt/homebrew/bin/python3 (Python 3.14.4). CMake stores the selection in
NESTURBATOR_PYTHON, which tests/retroarch/CMakeLists.txt selects with
find_program.

Options:
1. Configure the owned candidate with the exact baseline interpreter and make
   one new discovery capture. This preserves the strict command comparison and
   avoids changing source or installing tools. Selected.
2. Treat any python3 executable as equivalent. Rejected because the selected
   runtime versions differ and the plan requires command identity.
3. Keep Python 3.14.4 and proceed. Rejected because the explicit discovery
   guard would remain unsatisfied.

The recovery plan changes only the candidate clone's NESTURBATOR_PYTHON cache
value and runs configure plus CTest discovery once under a 60-second combined
limit. It does not run tests, builds, push, hosted CI, merge, reader, or asset
checks. The original plan's spent timeout and all existing caps remain
unchanged. A failed fresh comparison is terminal.

The recovery plan requires direct approval after independent review because
the original exact plan explicitly stops when CTest commands differ. No
source change, new test, retry allowance, CI allowance, release action, or
receipt/rights authority is added by this discussion.


## Focused receipt assertion failure — 2026-11-21

The first focused invocation of the updated `provider.receipt.controls` test
failed in 1.248 seconds with CTest exit 8. The child returned numeric exit `1`
and produced the intended `checkout-source-mismatch` with actual checkout
`aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa` and expected merge
`82848618e4c5d0fbe376e39bfdd0886533848be3`. The failure was in the parent
assertion: CMake line-wrapped the diagnostic, but the test matched the full
sentence contiguously. The complete output, process record and marker are
preserved in `build/phase31-receipt-controls-01/`.

| Option | Decision | Reason |
|--------|----------|--------|
| Collapse whitespace in child output, then match the exact diagnostic and both hashes | Recommended | Handles CMake formatting while preserving the exact semantic guard. |
| Accept any nonzero result or generic mismatch prefix | Rejected | Could let an unrelated or earlier failure satisfy the child control. |
| Change production diagnostic formatting | Rejected | The checkout guard emitted the correct message; no production change is needed. |

Official CMake 3.25 [`message`](https://cmake.org/cmake/help/v3.25/command/message.html)
documentation describes line wrapping for non-indented warning/error text;
[`string`](https://cmake.org/cmake/help/v3.25/command/string.html) documents
whitespace escapes for `\t`, `\r` and `\n` in regexes. Normalize whitespace
only for the expected-output comparison. Preserve the numeric nonzero result,
precise actual/expected hashes, child timeout, closed transport, marker,
unchanged-input SHA and cleanup assertions.

The approved Plan 31-03 allowed one focused receipt-control attempt and says a
failed/consumed attempt remains spent. Stop before the fingerprint check,
workflow, push or hosted run. Prepare a separate exact plan for a one-line
assertion fix, clean changed candidate, fresh configure/discovery preflight,
and one new focused attempt on the changed source. The original failed attempt
and PR run `44805689334` remain terminal. If the new focused attempt passes,
continue only the unspent Plan 31-03 fingerprint, local workflow, push and
single changed-head CI allowances. Do not add hosted, release, receipt or
rights authority.

## Owner update to local test authority — 2026-11-21

The owner then approved the exact reviewed assertion-recovery plan and
explicitly directed that bounded local tests and diagnosed retests within an
authorized task do not need per-attempt approval. Apply the cheapest useful
consistency checks before long runs; use a small, role-specific parallel
diagnosis/review after nontrivial failures; inspect exact candidate, logs,
markers, timing and cleanup afterward. Before a CI push, complete the supported
local checks on the exact commit. Use identifiable project/task Docker resource
names and clean up only resources created by the task.

The plan was updated and independently reviewed at SHA-256
`48609cd04537786223a151bf9dec66ee81fcbe61f8cebe639adcfa211ecc3476`. It
allows up to three `provider.receipt.controls` invocations total (including
the spent original), up to two attempts for each other local check, and up to
two full local workflows; each failure is retained and any retest requires a
distinct diagnosis, scoped fix and cheap preflight. Exact test/child/resource
caps remain. This does not authorize another hosted run: `44805689334` remains
terminal, with only the one changed-head CI attempt still available.

## Retained proof-log inventory recovery — 2026-11-21

The owner invoked the pending discussion and supplied the prior terminal
handoff. The existing context and the earlier selection of bounded exact
recovery followed by separate supplemental evidence carry forward. D-17 through
D-19 record routine planning decisions under the project discussion policy.

| Approach | Consequence | Disposition |
|---|---|---|
| Check exact paths only | Cheapest lookup. A renamed retained copy could escape it. | Use as the first step. |
| Check exact paths, then declared raw-log stores | Covers plausibly renamed files and limits the claim to stores with a documented link to the three pins. | Selected. |
| Walk whole source and build trees with a narrower filename filter | Still admits unbounded noncandidate traversal and makes any claim of completeness depend on naming guesses. | Rejected. |
| Treat the halted scan as a miss and proceed to current responses | Risks substituting evidence when local recovery has never finished. | Rejected. |

Independent reviews considered the inventory mechanics, release proof and
phase handoff. The strongest challenge to the selected route is an exact copy
held outside the declared stores. Planning must trace each pin to its original
writer and saved capture paths before it claims coverage. An unexplained
provenance gap, inaccessible required location or exhausted budget is
inconclusive. Use synthetic controls for selection, cap short-circuit,
traversal outcomes and timing before real evidence is admitted.

An exact hash permits byte recovery. A distinct response can support a new
observation only through independently corroborated identity and matching
parsed claims. The earlier PR 76 association exception applies to its
approved CI run alone. Reuse retained, attributable captures when possible
within the reviewed scope, and preserve every previously spent request and
failed observation. The [GitHub job-log endpoint](https://docs.github.com/en/rest/actions/workflow-jobs#download-job-logs-for-a-workflow-run)
supplies a temporary link to plain-text logs. Its contract does not establish
byte identity across downloads.

The published package and recorded CI remain the delivery baseline. No
additional CI, product changes, or unrelated testing work was selected.
Planning will use a fresh attempt identity. Real evidence preparation needs
direct approval of the exact reviewed plan, followed by separate approval of
the exact reader and archive dossier. Receipt, rights and overlay have their
existing separate gate. This discussion started none of those operations.

## Attempt-local synthetic preflight recovery — 2026-11-21

The owner invoked the recovery discussion from the 31-06 handoff. The
existing release and evidence goals carry forward. D-20 through D-22 record
the routine planning choices delegated by project policy.

Read-only review matched both result hashes and the terminal record to the
[31-06 summary](31-06-SUMMARY.md). The original launcher and the inventory
journal disagreed about the canonical Python path. The retest resolved that
disagreement and passed every inventory case. Its result still failed because
the control derived its capability-probe directory from the shared inventory
script root. The retest result and case files already used a separate output
directory. Exclusive directory creation exposed the shared-path mistake.
[Python `Path.mkdir` contract](https://docs.python.org/3.14/library/pathlib.html#pathlib.Path.mkdir)

| Approach | Consequence | Disposition |
|---|---|---|
| Derive all mutable control paths from each invocation's result directory and preflight both concrete invocations | Preserves the evaluator and the successful inventory cases, while testing the full capability and inventory result together. | Selected. |
| Use a new full scratch tree and copied launcher/scripts for every invocation | Also isolates the probe, but duplicates pinned inputs and makes the initial/retest equivalence harder to check. | Keep the common scripts and isolate only mutable outputs. |
| Delete or reopen the first probe directory for the retest | Discards diagnostic evidence or lets stale fixtures interfere with the retest. | Rejected. |
| Carry the case passes directly into real evidence preparation | Leaves no successful end-to-end preflight with both the capability and inventory checks under the same invocation. | Rejected. |
| Pause with the published package and incomplete proof | Preserves the release but leaves delivery verification and the provider receipt incomplete. | Keep all execution stopped while the fresh plan is drafted and reviewed. |

Independent reviews covered the saved harness, proof requirements and
execution boundaries. The preflight must follow both real argument sets
through the launcher, probe and result reader. A first-attempt artifact should
stay in place during the retest path check. A shared or occupied output must
fail before an inventory child starts. The saved outer supervisor sets one
deadline, but the control starts its own 120-second clock. The control and
inventory also spawn independent process groups. The saved inventory timeout
case covered its own descendants. Before a new session, trace the outer
deadline through both invocations and use a cheap disposable check to prove
that an outer timeout terminates the owned child groups and leaves a terminal
record.
[Python subprocess session contract](https://docs.python.org/3.14/library/subprocess.html#subprocess.Popen)

The task index has no ready plan. A new plan should depend on the completed
31-02 prerequisite for preparation. Reconcile the index, roadmap and STATE
before dispatch. Keep 31-04 blocked until verified delivery evidence and a
reviewed dependency update exist. Preserve the byte-first
policy and the separate approval for any reader and archive dossier, followed
by the existing receipt, rights and overlay gates. The published package and
recorded CI are the baseline. The discussion used saved synthetic evidence and
made no synthetic invocation or live delivery check.

## Private launcher directory recovery after 31-07

The owner invoked the pending recovery discussion from the 31-07 handoff.
The project discussion policy delegates routine planning choices. D-23 through
D-25 record those choices. The next approval applies to the exact plan after
independent review.

Read-only inspection matched the four saved preflight hashes in the
[31-07 summary](31-07-SUMMARY.md). The attempt directory was `0700` and
`owned-launches` was `0755`. The shared launcher called `mkdir` recursively
with mode `0700` on the per-launch leaf. Python applies that mode to the leaf
and uses default permissions for missing parents. The child rejected the
intermediate directory before its capability probe and inventory. The saved
process records show that the child was reaped and its group exited.
[Python `Path.mkdir` contract](https://docs.python.org/3.14/library/pathlib.html#pathlib.Path.mkdir)

| Approach | Consequence | Disposition |
|---|---|---|
| Create and validate the private parent explicitly in the shared producer | Fixes the observed mismatch and makes the same path contract apply to each launch role. Needs a check of real launch callers, both attempts and nested work. | Selected for a fresh reviewed plan. |
| Consolidate nested launch stages or replace the harness | Could reduce orchestration, but changes command coverage, deadline propagation and ownership of child cleanup. | Revisit only if review establishes that the existing launch path cannot be used safely. |
| Use the saved partial setup and case results as the current proof | The earlier case results are bound to an older harness. No fresh whole session has passed, and recovery of the three pinned logs is unresolved. | Use the saved results for diagnosis. |
| Pause provider recovery and pursue separate emulator work | A bounded native-versus-host scene comparison could advance RM-015 when it establishes a reproducible core fault. Scoped maintenance is the fallback. Delivery proof and receipt would remain open. | Separate phase decision. |

Three independent read-only reviews covered the launcher contract, evidence
requirements and recovery scope. The strongest objection to a permissions-only
fix is that 31-06 passed the inventory cases before an adjacent path collision
stopped the session. Review every caller's directory creation and admission
order, including the existing stdout and stderr parent creation. If callers
already provide canonical private directories, use them directly. Check the
actual positive and rejected admissions before the next formal run. Keep the
existing launch ownership, deadline and cleanup behavior. The next plan should
bound cheap local development feedback so a correctable setup problem can be
found before a formal one-shot starts.

The selected inventory and byte-first evidence rules still apply. A complete
scoped miss is required before admitting an eligible supplemental observation.
The index shows zero ready plans. Add the recovery plan after 31-02 and leave
the 31-04 dependency blocked until delivery proof supports a reviewed update.
The previously listed testing todos remain unrelated to this recovery.
The discussion used saved evidence and did not start a harness or release
operation. See the [workstream state](../../STATE.md) for the planning handoff.

## Disposable control-root recovery — 2026-11-21

**Areas discussed:** Disposable admission fixture and recovery scope

The owner chose to update the existing context and continue with a replan.
They asked for broad, primary-source-informed review across relevant roles and
then instructed the orchestrator to follow the recommendations.

The saved failure shows `development.py` creating a separate `control-output`
root but not placing the four source files required by the actual
`validate_control_admission` reader there. The inventory parent/worker case
passed, and the failed control child and both recorded scopes report verified
cleanup. The source package did not drift. The terminal result still failed;
the actual control admission did not pass.

| Option | Description | Selected |
|--------|-------------|----------|
| Seed exact pinned files and check the materialized root | Put only `inventory.py`, `control.py`, `supervisor.py`, and `owned-launch.py` into the private mock root from the hash-verified package; verify type, owner, link status and digest before dispatch; then exercise the actual reader. | ✓ |
| Static file-name check or placeholders | A manifest can say the names are expected while the files are absent; dummy files can pass a shallow reader check without representing the pinned package. | |
| Copy the full package or rewrite launch wrappers | Broadens the fixture and changes unrelated launch contracts, deadlines, argv/cwd checks, and cleanup coverage without fixing the narrow omission more directly. | |

**User's choice:** Follow the recommended source-seeded fixture and preflight,
preserve actual reader coverage, keep wrapper edits local, and prepare a new
reviewed plan.

Three independent read-only reviews covered source/behavior, test/evidence,
and scope/limits. The adversarial review rejected a static declaration as a
substitute for checking the materialized destination and rejected dummy files.
The test review also identified coverage still missing: initial/retest
admission, preparation launch wrappers, security rejection cases, saved
verification, formal preflight, synthetic session and the later writer and
evidence stages. The result says the wrong-owner fixture was not representable
without privilege and that the predicate remains unverified.

The saved checker result reports 0.592 seconds and `deadline_met: true`, while
STATE and the resume say the overall 60-second authorization is spent. Keep the
stop binding and preserve the records. The next plan must state the supervising
window clock separately from child/script elapsed time. A fresh exact plan,
independent review, and direct approval are required before any new timed work.
This discussion started no script, test, network request, source change, or
delivery operation. Python 3.14's [official `shutil` documentation](https://docs.python.org/3.14/library/shutil.html)
informed the file-copy tradeoffs: per-file content copy has destination and
symlink semantics that must be checked; recursive `copytree` is broader than
this fixture needs.

## the agent's Discretion — this follow-up

- Use existing Python standard-library file operations; add no dependency,
  maintained CI lane, or generic fixture framework.
- Share the required source-file tuple between the seeder and reader when that
  is a small local change, and keep an independent reviewed four-name check so
  a shared omission cannot pass itself.
- Preserve all existing per-child, stage, cleanup and delivery gates. The exact
  caps belong in the fresh plan and remain subject to independent review and
  direct approval.

## Deferred Ideas — this follow-up

None. The discussion stayed within Phase 31 recovery scope.

## Plan 31-09 continuation — 2026-11-21

**Areas discussed:** Private source correction; continuation scope and gates

The owner directed the orchestrator to follow the strongest coherent
recommendations. Three read-only reviews covered source recovery,
scope/resource limits, and adversarial evidence/security concerns.

### Private source correction

| Option | Description | Selected |
|--------|-------------|----------|
| Patch the failed scratch in place | Lowest setup cost, but changes the saved failure artifact and risks mixing the correction with unverified staging. | |
| Reconstruct the whole staged package from Plan 31-08 inputs | Clean source lineage, but repeats planned edits and can introduce omissions or unrelated drift. | |
| Preserve the failure and create a fresh private copy | Verify the saved pins and scoped diff, correct only the three newline literals in a fresh copy, and reconstruct from pinned Plan 31-08 sources if verification fails. | ✓ |

The reviews recommended an independent disposable preflight that calls the
actual staged JSON writer and checks output bytes for LF, successful JSON
round trips, expected fields, and marker content. Static parsing passed before
and therefore is not enough. Marker hashes derived from the same malformed
literal are not an independent check. Python's official
[string escape reference](https://docs.python.org/3.14/reference/lexical_analysis.html#escape-sequences)
defines `\\n` as a backslash followed by `n` and `\n` as ASCII LF; the
[JSON documentation](https://docs.python.org/3.14/library/json.html#json.loads)
supports parsing the disposable output. Use the standard library; add no
dependency or maintained test lane.

**Owner's choice:** Follow the recommended source-preserving repair with a
byte-level disposable preflight. Keep the malformed scratch unchanged and stop
if the saved pins or scoped diff do not verify.

### Continuation scope and gates

| Option | Description | Selected |
|--------|-------------|----------|
| Resume under the old Plan 31-09 approval | The 20-second checker was not invoked, but the overall 30-minute window expired and the newline-generation defect was outside the reviewed source bytes. | |
| Keep the route halted | Preserves all stops but leaves the committed delivery proof incomplete. | |
| Prepare one fresh continuation plan | Cover the correction and every unstarted Plan 31-09 gate under a new bounded window, after independent review and direct approval. | ✓ |

One continuation fits the existing 30-minute cap if it keeps the reviewed
ordering and limits: one 20-second development invocation, one 20-second
formal preflight, one initial-only 120-second synthetic session with no
retest, one 20-second writer preflight, then one conditional 900-second
preparation window with its 120-second inventory subwindow. Keep the existing
4,096-visit, 1,024-candidate, 512 MiB, request-count, per-command and
row-specific GET limits. Any failed or late gate stops later stages. The
20-second checker remains unspent but is not permission under the expired
window; the new exact plan must explicitly admit any use. Keep the old plan and
review as historical evidence, reconcile the selected STATE and plan index
before dispatch, and do not silently edit the reviewed plan in place.

The result remains a reviewable delivery dossier only. Reader/archive needs
separate review and direct approval of that exact dossier. Receipt, rights,
overlay and 31-04 remain separately gated. No test, source change, timed work,
external request or delivery action started in this discussion.

**Owner's choice:** Follow the fresh, bounded continuation recommendation;
leave all previous terminal attempts unchanged and preserve the separate
dossier and receipt gates.

## the agent's Discretion — Plan 31-09 continuation

- Use a fresh private staging copy and existing Python standard-library code.
- Keep the verification preflight local and one-off; do not create a CI lane
  or add dependencies for this generated script.
- Preserve every existing cap, request eligibility rule, terminal result and
  downstream approval boundary.

## Deferred Ideas — Plan 31-09 continuation

None. The discussion stayed within Phase 31 recovery scope.

## Published receipt reconciliation — 2026-12-07

**Areas reviewed:** Phase acceptance and stale recovery plans; release and CI
evidence; Nesturbator/LibFuturo ownership boundary.

The owner asked to continue the v12 milestone toward a clean stopping point.
Immutable v0.1.20 is already published at exact source
`939bfbed1c72586fa101959794b60039f31754e8` with a release-bound provider
receipt. Its exact-source Release workflow passed required CI, archive checks,
receipt generation, attestation and published metadata verification. The
immutable v0.1.15 release and the v0.1.16-v0.1.19 drafts were not changed.

Three independent read-only reviews covered phase scope, release/CI proof and
the downstream ownership boundary. They found that the phase goal is met by
v0.1.20; the old 31-09/31-10 route sought v0.1.15-specific reader/archive
evidence and is no longer required by the current success criteria. Its expired
window, terminal failures, separate dossier gates and unused allowance remain
preserved. The optional Nightly same-port failure is outside required release
CI and must remain terminal. The receipt proves Nesturbator publication only;
LibFuturo's package installation, host and gameplay acceptance are separate.

| Route | Consequence | Disposition |
|---|---|---|
| Continue the old 31-09/31-10 v0.1.15 recovery | Re-enters a route whose execution window expired and whose evidence is no longer required to show a current published release with a receipt. | Superseded for Phase 31; preserve all artifacts and stops. |
| Reconcile acceptance against immutable v0.1.20, then verify and audit | Uses the already-passing exact-source publication evidence, updates stale status records, and keeps consumer acceptance out of this provider phase. | Selected; no new package release or CI run unless a concrete gap is found. |
| Keep v12 open for LibFuturo host/gameplay acceptance | Would make Nesturbator wait on tests that Phase 31 explicitly assigns to the consumer. | Not selected; record as consumer-owned follow-up. |

No owner preference question remained. The recommendation is to plan a
read-only phase reconciliation and verification, preserve the Nightly failure,
then run the normal milestone audit. No source change, new local test, hosted
run, receipt attempt, or release publication was authorized by this discussion.

## Receipt path clarification — 2026-12-07

**Owner direction:** Continue autonomously through the v12 milestone and cut a
release after required main CI is green and the release is ready. This follows
the earlier request that the *next release* carry the provider receipt; the
immutable v0.1.20 release already does so.

The normal release workflow produced and published the receipt asset. The
receipt carries candidate, main, release-PR and release-source run IDs and
attempt numbers in `linked_ci`; it does not contain a separate top-level
receipt `attempt` object. The release-source run was recorded as in progress
while the workflow generated its own receipt, then completed successfully on
GitHub. The owner approved the normal release route, not the old manual
post-publication overlay invocation. No manual one-shot or its separate
approval record will be claimed.

| Option | Description | Selected |
|---|---|---|
| Keep requiring the manual D-11 overlay | Leaves the provider blocker open even though the requested next release now carries the complete publisher-side receipt; would need an unnecessary new release or backfill. | |
| Reconcile Phase 31 to the explicitly requested release-asset receipt | Uses the normal release identity and actual CI run/attempt references; preserves manual-overlay stops as historical. | ✓ |
| Treat provider publication as LibFuturo acceptance | Exceeds the receipt's scope and the recorded ownership boundary. | |

**Decision:** Update RECEIPT-01 and Phase 31 criterion 5 to require a fresh
receipt generated and published with the exact normal release and bound to
real run/attempt identities. Preserve D-11 and every old stop for any separate
manual overlay. Do not alter immutable v0.1.15, create a second product
release, or claim LibFuturo consumer acceptance during this read-only closeout.
