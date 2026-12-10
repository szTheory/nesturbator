# Verification and CI/CD efficiency policy

Owner direction recorded 2026-11-01, extended 2026-11-09 and 2026-11-10,
reaffirmed 2026-11-15, and extended 2026-11-21.
Applies to OpenGSD discussion, planning, implementation, verification, review,
shipping and release work in this project.

## Default workflow

1. During planning, identify the observable outcome and cheapest independent
   oracle. Start useful automated feedback as early as practical and resolve
   verification access and seams before implementation ends. Run cheap
   consistency checks before long runs when they can catch predictable errors.
   Prefer automated unit, seam, integration, smoke and end-to-end evidence to
   avoidable human UAT.
2. Reuse existing unit, seam, integration, smoke or end-to-end checks. Exercise
   the actual boundary when a lower-level check cannot detect the failure.
   Prefer a bounded local probe or throwaway script for one-time questions.
3. Inspect test selection, fixture closure, source/build identity and resource
   limits before execution. Retain explicit stops and no-retry constraints.
4. Run useful authorized checks and review their output before handing off.
   Automated evidence and bounded agent review of source/documentation can
   discharge technical questions; an agent review is identified as such.
5. Add a maintained CI check only for a recurring failure with independent
   expected behavior, useful detection beyond existing coverage, deterministic
   execution, and justified runtime/maintenance cost. Place it in an existing
   target or lane when practical. Record why a local check stays local.
6. Record the result, evidence, limits and disposition once. Preserve unique
   regression coverage and reuse still-current evidence. Reopen only for an
   attributable source/contract change, new failure, missing evidence or newly
   necessary owner decision, rather than a stale checklist or generic flag.
7. For discussions and technical reviews, apply the bounded subagent research
   and synthesis in [discussion policy](DISCUSSION-POLICY.md). Record the
   recommendation and disposition once instead of reopening settled questions.

Automation must supply useful feedback. A throwaway probe or one-time review is
appropriate when it answers the current question. Keep CI additions subject to
the recurring-value criteria above; complete automation does not require a new
maintained test, dependency, lane or dashboard for every concern.

The target is zero avoidable human UAT. Hand a check to the owner only when
its remaining uncertainty needs unavailable physical/sensory access, an owner
preference, materially new authority/cost/risk, or an irreversible choice. State
the specific unavailable evidence and practical consequence. Historical
`human_judgment` labels alone do not make an owner checkpoint necessary: first
reassess them against this policy and record an explicit superseding disposition.

## Before consuming a constrained acceptance attempt

Inspect selected tests, fixture dependencies, protected input fingerprints and
baseline bindings before freezing source or launching a one-shot/full workflow.
Compare the planned delta with those input sets, including test registrations,
build manifests and evidence-producing helpers. Resolve a predictable identity
rejection and any required authority before spending the acceptance allowance.
This cheap preflight supplements the required acceptance; it cannot re-anchor
evidence, loosen an assertion or renew a stopped run.

## Local test attempts, sanity checks, and retests

Owner direction recorded 2026-11-21: do not ask for per-attempt approval for
local tests or necessary local retests within an already authorized task. After
a failure, preserve its logs and exact result, diagnose the cause, make the
smallest scoped correction, and run the necessary bounded local retest even if
an earlier local invocation or plan-level attempt count was consumed. Keep the
original failure visible; never rewrite it as a pass. Preserve configured
per-test, child, fixture, resource and 30-minute workflow caps.

Before a scarce or long test, run the cheapest independent checks that can
catch predictable candidate, command, selection, fixture, fingerprint or
budget mismatches. For nontrivial failures, use a small parallel fan-out with
distinct questions such as source/behavior diagnosis, test/evidence coverage,
and scope/limit review. Synthesize findings against the raw logs and source
before changing code. After a retest, check the exact candidate, output,
markers, elapsed time and cleanup; use bounded independent review when it
answers a remaining question. Avoid repeated broad diagnostics after one
focused check establishes the cause. Bound a multi-attempt recovery with a
finite attempt count or shared window. After a repeated failure, step back and
reassess instead of repeating the same check unchanged.

Before pushing a candidate to hosted CI, run every applicable local check that
the project can reproduce on that exact commit: focused checks, the accepted
full local workflow, and existing archive/provider checks when in scope. Use
an available `act` replay only when it covers a supported remaining workflow
path at reasonable setup cost. Record hosted-only gaps and keep required
hosted checks as release gates. A local pass increases confidence; it does not
replace those checks.

This standing local-test authority does not restart a separately terminal
hosted CI run, canceled remote campaign, or unrelated historical attempt, and
does not authorize new source scope, a push, merge, release or external run.
Those boundaries keep their exact identities and require their existing
authority.

## Docker resource hygiene

Name Docker resources created for verification with a clear project/task
prefix, for example `nesturbator-phase31-receipt-recovery`; label them with
project and task metadata when supported. After the task, remove only the
containers, images, volumes and networks created for it and verify they are
gone. Do not use generic names or broad prune commands that can remove
unrelated resources.

## Authority and evidence limits

Automation does not create permission, certify undocumented past approval,
establish hardware correctness from hashes, or accept unknown risk. Consult
existing authority for the action being considered; preserve a stop automatically
when no new action is required. Acknowledging a preserved boundary is not UAT.
If a necessary new action lacks authority, complete its concrete reviewable
preparation and ask only about that action. Retain attribution uncertainty as a
limitation; do not invent a historical authorization or erase a real failure.

Existing required acceptance stays intact. A cheap probe supplements rather
than replaces full CI, platform equality, performance or other approved gates.
Evidence reused for unchanged behavior stays bound to its original candidate.

## Evaluate CI and release efficiency

Whenever CI/CD is running or has completed, inspect available run/job/step
timing and failures read-only during other useful work or at completion. Use
recorded metadata when a fresh fetch adds no value. Identify the actual critical
path, repeated work, setup overhead, avoidable reruns and duplicate triggers;
distinguish elapsed time, summed job runtime and billing estimates.

Prefer removing unnecessary work and reusing current results before adding
caches, dependencies or concurrency. Preserve every unique assertion, required
platform, failure diagnostic, artifact/provenance check, resource bound and
publication gate. Implement low-risk improvements within the authorized scope;
record a concrete measured opportunity when it requires separate scope. A
completed review may correctly find no immediate safe change.

Before an expensive hosted run, use the cheapest independent source-bound
preflight and focused check that can catch predictable setup or logic mistakes.
When the remaining question is whether a portable workflow/job is wired
correctly, use an already available `act` installation to replay only that
event/job if its runner image and local dependencies are ready. Check the image
and expected pull/startup cost first; do not turn `act` into a mandatory extra
lane or pull a large image when a focused command answers the question faster.
The local replay is diagnostic feedback, not proof of hosted behavior. `act`
uses container images that can differ from GitHub's managed runners and does
not implement every runner feature, including some permissions, timeouts,
concurrency and OIDC behavior. It cannot replace required hosted platform
coverage, protected checks, remote API evidence, release attestations or
publication verification. Keep the real workflow as the authority for those
gates, and preserve all prior stop/retry limits.

See the [`act` runner notes](https://nektosact.com/usage/runners.html) and
[unsupported functionality](https://nektosact.com/not_supported.html) before
relying on a replay. For a failure caused by remote API data or lifecycle state,
prefer saved genuine responses and closed-transport controls; `act` cannot
recreate a changed GitHub API record by itself.

An efficiency review does not itself trigger CI, restart a stopped campaign,
push, merge or publish. Shipping/release steps still use their existing authority
and exact-current-head gates. This policy does not start another lifecycle step.

## Milestone release cadence

For each milestone that delivers a release-worthy change, treat release as a
closeout gate rather than deferred cleanup:

1. Run the accepted local workflow within its existing time and resource limits;
   diagnose failures before any bounded retry.
2. Triage related open PRs and verify the exact candidate's required CI. After
   merge, confirm the required main-branch CI is green on the resulting head.
3. Check that project-owned worktrees are clean. Preserve unrelated user work;
   if it leaves the release tree dirty, establish ownership and resolve that
   before publishing rather than discarding it.
4. Publish the package from the verified source and confirm the expected
   archives, checksums and version/source identity. Record the release evidence
   and next action in project state.

This is standing owner authority for the normal milestone release path, including
its required hosted checks, pushes, PRs, merge and publication once their gates
pass. A milestone without a package-worthy change still completes its CI, PR
triage and cleanliness checks and records why no package was published. This
cadence never restarts a stopped or interrupted CI/acceptance campaign, changes
its limits, or upgrades unknown historical outcomes into evidence.

## Applied precedent

[Phase 24 disposition](milestones/v7-phases/24-correct-remaining-ntsc-dma-behavior/24-AUTOMATION-DISPOSITION.md)
replaces a redundant three-item UAT checkpoint with preserved operational
authority limits, source/documentation review and existing native-state checks.
It records why no new permanent CI suite or workflow run was needed. Future
verification should reuse that disposition under the same conditions.

## Generated narrative gate preflight

Phase28 D45's local workflow passed, but its next handoff call failed because
the required remaining-release checklist had not been appended. Before an
actual one-shot gate consumes generated Markdown/JSON, read its exact field
and text predicates and statically check the concrete generated artifact,
including case and required pending obligations. Complete truthful narrative
preparation within the already approved evidence scope before the call.
Preserve earlier versions when they are bound to a failed observation. This
preflight starts no live gate and never permits retrying a failed one; a
terminal failure still needs its explicit authority disposition.

## Remote observer API preflight

Before freezing or admitting a constrained candidate whose later gates read a
remote API, statically trace each concrete read-only endpoint through its actual
argument values and check that transport against the current official contract.
Where useful, make bounded read-only metadata probes before consuming any live
gate; preserve exact API head, tested checkout, workflow filename versus full
path, event, attempt and job semantics. Synthetic record/schema controls alone
do not establish that a real endpoint can retrieve those records. A known query
defect should be resolved before freezing the evaluator or spending candidate
CI; do not invoke a one-shot observer merely to reproduce a predictable404.
This adds no workflow trigger, acceptance allowance, recurring CI lane or human
checkpoint. Read-only preparation cannot repair a frozen evaluator or renew a
spent route; any necessary exception still names its exact implementation and
preserved assertions. Phase28's reviewed observer-copy proposal records the
concrete precedent without silently treating it as approved.

## Generated evidence writer preflight

Before a constrained gate writes generated JSON, check both the fields it
reads and the parent objects of every field it will write, across the remaining
planned stages. Reuse the owned record shape and actual setter contract rather
than constructing a partial ad hoc skeleton. Verify draft object types and
all-other-values equality before any live mutation. CMake JSON SET does not
automatically create missing intermediate objects: Phase28's main observer
failed after passing CI because assistant-prepared evidence omitted `main:{}`.
A bounded static draft check stays local and does not consume or replace a
one-shot observer, authorize a ledger rearm, or create a recurring CI lane.

## Explicit output-root preflight

D46's receipt control passed, but its supervisor used a relative CTest
--output-junit path with --test-dir and then hashed a different checkout-root
location. The retained actual report was below the configured test directory.
Before spending a constrained command, resolve each artifact-writing option
against the tool's actual working/output directory, not only Python's cwd.
Prefer absolute exclusively owned output paths for CTest JUnit/log options.
Compare producer argv and consumer expected path statically, and include the
real file in the saved digest inventory. Do not invoke a spent command to
probe its output location; preserve existing misplaced evidence and obtain
any required explicit recovery disposition. This adds no new CI lane or retry.

## Interpreter-bound command preflight

Before a constrained Python supervisor or recovery compares saved argv using
sys.executable, resolve the exact launcher and compare its executable string
with every saved command/process record. Reconstruct the full expected argv
under that interpreter before invoking the one-shot program; matching source
hashes and AST parsing alone do not validate an interpreter-dependent contract.
D47 showed that checking `sys.executable` after startup is too late to pin the
program a parent launched. Where the parent can inspect its own environment,
resolve the first matching executable in its `PATH`, verify its canonical path
and binary digest before spawn, launch that resolved path directly, and save a
path hash when raw machine paths must stay private. Do not try later PATH
entries after a digest mismatch. Keep isolated interpreter startup and an
in-process identity recheck as additional checks, not substitutes for the
parent check.
D47 spent its sole recovery invocation before mutation because the current
default Python differed from the saved Xcode Python. Preserve that failed
parent record and no-retry stop; selecting the historical interpreter afterward
is a new invocation requiring an explicit exception, not an automatic correction.
Keep raw machine paths ignored; tracked evidence describes their roles. This
adds no test, recurring CI lane, install or renewed allowance.

## Operation-specific command budgets and Git hooks

Before wrapping an authorized operation in a timeout, match the bound to that
operation's actual contract and include mandatory hook work. Do not borrow an
admission/metadata timeout for normal Git transfer. Inspect hook scope and
outgoing local history cheaply first. D46's push wrapper imposed180seconds
while unchanged pre-push hygiene scanned407 unpublished commits across local
branches, including full trees and per-ROM manifest checks; the parent timed
out before transfer. Successful local qualification was retained, but the exact
no-retry route stopped. Preserve the failure and old admission; no retry or cap
renewal follows merely because the timeout was assistant-imposed.

Parent supervisors for Git operations must reserve one actual command outcome,
record argv/cwd/PID/deadline/streams/exit, and own an attributable process group
so a timeout cannot leave a hook group running unnoticed. Diagnose/collect that
group only; no whole-machine restart or unrelated cleanup. Assess history-scan
duplication separately after ownership/source gates permit it; do not bypass
hygiene, alter frozen hooks or add caching/concurrency during a constrained
route. A new explicitly approved same-head retry must keep all assertions and
CI/workflow limits.

## Monotonic clock domains in supervision

Keep each deadline/duration within its producer's clock domain. Do not subtract
a saved monotonic timestamp using another interpreter or process context; older
macOS Python runtimes and newer runtimes can expose different epochs. Use the
producer's saved elapsed duration and actual terminal result for acceptance,
and UTC timestamps for cross-process progress display. An incorrect ad hoc
monitor subtraction does not establish an actual timeout or renew an allowance.
D49's pinned launcher and outer supervisor each retain their own unchanged
1800second limits; the progress helper was corrected without touching either
operation or its records.

## Branch inventory before source freeze and push

Before freezing a source route that later pushes from a shared repository,
compare the unchanged pre-push selector with the intended branch's actual
outgoing history. Record the cached remote-ref boundary and any unrelated
local branches selected by the hook. Do this with read-only revision/object
inspection, before consuming a one-shot push; do not run a hook as a probe.
D49's longer timeout exposed a real formatting rejection in unrelated local
history. More runtime alone could not fix that scope mismatch.

Where a formatter deduplicates blob/path entries, a reported representative
commit outside candidate ancestry is insufficient attribution. Compare rejected
blob/path objects with both the current candidate tree and outgoing changes.
Keep incomplete remote ancestry explicitly uncertain. A transport or permanent
hook-scope change is a separate policy/source decision when the approved route
forbids it; fake remote refs, no-verify, ref deletion, or rewriting unrelated work
are not remedies. This lesson adds no hook change, live gate, retry or CI lane.

## Re-entry when the same decision is pending

When an autonomous run is waiting on a saved owner decision, a repeat entry
only restores that decision. State plainly that re-running the command will
not unblock it. In the active conversation, take a direct answer without
requiring another command, acknowledgment or exact phrase. Present a resume
command only as optional fresh-session recovery, never as the action that
resolves an unchanged blocker. Reuse completed investigation/reviews; do not
create another plan or fanout merely because the entry was repeated.

Repeated approvals are a signal to inspect workflow friction and group routine
authorized fixes/retests, rather than accumulating new ceremony. Preserve
explicit no-retry/resource/source boundaries: a question about looping is not
approval of the still-pending new transport or push. Record the concrete
remaining choice once, who acts next, and whether anything is actually running.

## Receipt-control runtime and pair-preserving optimization

PR68's sole Intel failure was provider.receipt.controls15.19seconds/15cap,
inside a615.97second CTest workflow. Retained section stamps placed12.178
seconds in receipt/rights work, but did not time individual operations. Inspect
those retained boundaries before changing a limit or blaming runner contention.
Whole-document JSON reads inside nested archive/checksum loops were redundant
after complete validation of the same name/digest records. Prefer smaller
collection values and same-invocation validated lookup over a new dependency,
persistent cache, concurrency change or larger timeout. Source inspection
establishes redundant work; only authorized fresh validation establishes margin.

CMake list delimiters can split raw JSON names. Keep name/digest association
with a representation preserving each original entry exactly; include distinct
per-name digests with reordered checksums, swapped digests, and a separator-plus-
duplicate corruption case. Identical fake digests cannot detect a mispaired
lookup. Preserve every negative control/reason and the original cap.

When an actual qualification failure needs a new source decision, consolidate
the proposed fix, finite prefreeze local refinement, fresh qualification and
normal gated release scope in one reviewable choice. Do not ask separately for
routine implementation/test/review actions already approved. Any new allowance
needs explicit scope approval; this lesson does not waive an old one-shot stop,
start a test/capture/CI run, change source or renew a spent window.

## Check dependent command outcomes before mutation

A successful tool await does not mean the subprocess returned0. In an
orchestrated batch, inspect the actual exit code of every prerequisite before
issuing a dependent mutation; abort that dispatch on nonzero. D51's push-report
assembler raised AttributeError because a digest helper expected Path but got
the interpreter string, and the parent incorrectly continued to the authorized
push. Normalize file arguments explicitly and gate the next tool call.

Preserve that support failure without rewriting it. The actual push supervisor
independently validated interpreter/launcher/input/source/prerequisite identity
before mutation, and its actual terminal/group/stream/remote proof was separately
verified before PR creation; those concrete facts, rather than an assumed
fallback, support the observed push result. This does not waive a failed
identity assertion, test, CI, observer or other explicit acceptance stop.

## Review the complete release event sequence before freezing

D51 candidate CI/observer passed and PR69 merged, but ordinary Release Please
updated both the release branch and PR metadata. Two same-head CI runs were
created in the same second; one was automatically cancelled by the configured
PR concurrency group. The approved unique-run gate correctly stopped the route.
The ref/metadata changes and CI configuration support synchronize/edited as the
cause; absent webhook payloads, retain that attribution as an inference.

Before a future constrained release, inspect all normal generation events,
metadata/title enforcement and cancellation groups, including the release PR
rather than only the implementation PR. Avoid expensive source verification
on body-only edits; preserve enforced live-title validation. Match every live
required context before a protected merge. Any workflow/protection change must
be within that task's explicit approved scope.

Never treat REST array order or a higher run ID as acceptance identity. Enumerate
all exact source/workflow/event/PR matches, then apply explicit deterministic
lineage/ambiguity rules; a cancelled row before a good row exposes a reader
problem, not permission to ignore the former. Keep unique source/check/assertion
coverage and preserve failed/cancelled records.

Monitor labels are summaries. Read actual job conclusions and timestamps before
calling an outcome a test failure: D51's parent cancelled main after the release
stop, then its monitor generically labelled cancelled jobs as failed and the
required rollup failed. That is failed qualification after cancellation, not
an observed emulator assertion failure.

When repeated exceptions themselves cause friction, evaluate the existing
ordinary source-bound verification paths and one explicit bounded future repair/
retest policy. Prefer a coherent end-to-end approval to another chain of local
evaluator/ledger exceptions. This review never renews an old exact no-retry
allowance; preserve each existing terminal stop until separately authorized.


## Workflow policy-test closure before source admission

D52's complete local ci workflow passed700 tests, but hosted hygiene separately
failed because the new title timeout lacked a measured-run comment and the
existing release policy test still expected the old title job. The local ci
preset does not run the separate hygiene preset. Do not treat a complete ci
pass as evidence that changed workflow policy predicates were exercised.

Before freezing a workflow trigger/job/dependency change, inspect every
registered policy check that reads those files, including other configured
presets. Compare concrete source fragments and mandatory timeout/pin comments
cheaply before consuming a constrained local or hosted attempt. Include each
necessary companion test path in the reviewable source scope from the start;
a named-file allowlist must not be silently expanded or worked around by fake
comments, obsolete dependencies, skipped guards or weakened expectations.

Align a maintained policy test with an already approved assertion transition,
preserving all other guards and negative controls. Reuse current run/job
metadata for a required measurement comment and keep the cap unchanged. This
lesson starts no check, adds no CI lane/dependency, renews no attempt and does
not authorize a source path that was explicitly excluded from an approved
allowlist. If an exact-file omission needs a scope decision, prepare the
minimal patch once and accept a direct chat answer; do not ask the owner to
repeat the autonomous command or reopen settled analysis.


## Separate PR-list and single-PR contracts; budget short feedback

The D52 read-only main preflight showed that GitHub's REST pull-request list
contains `merged_at` and omits the detail endpoint's `merged` Boolean. Validate
the actual endpoint-specific field/type set before source qualification, using
a saved genuine response and an independent same-file control. Keep the live
single-PR merge/head/title checks separate. Missing data must not silently
default to an acceptable state or be invented by a transport shim.

The first new positive control also exposed an existing quoted-regex escape
error in the release prefix. Prefer literal matching or parenthesis character
classes when no regex grouping is needed. A short red/green feedback cycle is
normal implementation work; when proposing exact future budgets, give cheap
focused checks a small finite diagnosed-retest pool rather than a sole live
invocation that turns every fixture correction into another owner question.
Keep expensive workflows independently bounded; never repeat a passing focused
check for margin. Existing exact ceilings remain binding until expressly
amended, and a reserved failed check must never be reclassified as unconsumed
development work. The pending focused-retest proposal records the concrete
exception; this lesson grants no test, retry, budget increase or source change.


## Exercise repeated metadata events before title-reader freeze

A successful single title run does not establish the normal source-update then
metadata-edit sequence. D52 split expensive CI correctly, but the exact Checks
API filter=latest/app query retained two successful title suites. Treat latest
as a documented API filter, not a singleton guarantee. Before freezing a reader,
use saved genuine repeated-event responses and compare full workflow/run/suite/
check/job/log contracts, including two metadata events created in one second.

For lightweight title events, a proposed repair can order complete exact runs
by the documented workflow-local run_number, separate from opaque run IDs.
Validate unique workflow identity and run numbers, then require the selected
newest run/check/job/live-title log; newer pending/failed/stale proof blocks and
never falls back to old green. This proposal does not change the strict unique
full-CI run rule or itself authorize source repair or more attempts.

GitHub's pull_request GITHUB_SHA is the merge-branch commit; the PR head has its
own field. Preserve and validate both identities instead of equating them in a
parent wrapper. Qualify final helper corrections with the next actual approved
full-local source proof when one is already necessary, avoiding unnecessary
post-qualification journal bridges. Keep previously bound records immutable.

The parent cancelled remaining unmergeable-source CI after the read-only defect
was proven; all jobs were later confirmed terminal inside the original window.
Cancellation is failed qualification, not an observed emulator assertion failure.
A low-cost preflight that discovers a defect does not renew spent local or CI
budgets. Prepare one concrete repair and finite refinement/qualification pool
before requesting the required scope decision; do not ask for step acknowledgments.

Primary contracts: [Checks API](https://docs.github.com/en/rest/checks/runs#list-check-runs-for-a-git-reference),
[workflow variables](https://docs.github.com/en/actions/reference/workflows-and-actions/variables),
[pull-request event](https://docs.github.com/en/actions/reference/workflows-and-actions/events-that-trigger-workflows#pull_request).


## Cover the complete reader pipeline, including index zero

D52's live title mode selected the correct newest workflow suite, then failed
because a downstream list containing the sole array index0 was tested as a
Boolean. CMake treats0asfalse. Use explicit list lengths or empty-string checks
for indices; pure selector/parser controls do not exercise their full caller.
The genuine failed live result remains the regression's red evidence.

Keep representative real endpoint shapes and exercise the complete proof
function through closed selftest-only transport fixtures before spending the
final full source qualification. Cover index0and1, independent run/job/check
IDs, newer pending/failed checks, stale suite/log/title and replacement events
during the final reread. Fixture transports must be unavailable to ordinary
acceptance modes, fail unknown endpoints rather than contact the network, write
only owned scratch and restore the live transport before returning. Structural
fixtures never become hosted or publication proof.

Use the existing finite diagnosed feedback pool for a discovered same-reader
correction; never repeat a passing control for margin or invent another budget.
A successful source-independent metadata availability check does not substitute
for the actual checked-in live proof. This lesson creates no extra acceptance,
retry or window, and does not reclassify any failed or cancelled source.

Primary semantics: [CMake if](https://cmake.org/cmake/help/latest/command/if.html).

## Retain byte-bound logs through binary files

D52's complete title-proof control passed locally but failed on both Windows
architectures because `file(WRITE)` translated LF to CRLF after the captured
string was hashed. For evidence that binds downloaded bytes, prefer direct
process output into a binary file, file hashing and byte-preserving copying;
read text separately for parsing. Keep immutable-log and digest assertions.
Distinguish an existing stripped/decoded text contract from original stdout.

Inspect the minimum supported tool version as well as current documentation
before freezing a portability repair. `file(CONFIGURE)` with a newline style
opens a binary stream but appends a newline after its template: it is not a
general byte writer. Independent review rejected that proposed repair before
application or any acceptance run. Cover the actual file-retention caller in
existing controls and preserve all registered timeouts and platform gates.

When a finite allowance is exhausted, complete diagnosis and a concrete
unapplied, reviewed repair before requesting one new bounded decision. Do not
turn general task approval into a counter reset. Update Current Position, Next
Action and Session Continuity together; mark older chronological notes as
history so re-entry cannot restart a stale running step.

Primary contracts: [CMake 3.25 process file output](https://cmake.org/cmake/help/v3.25/command/execute_process.html),
[CMake 3.25 configure implementation](https://github.com/Kitware/CMake/blob/v3.25.0/Source/cmFileCommand.cxx#L3081-L3108),
[Microsoft text/binary output](https://learn.microsoft.com/en-us/cpp/standard-library/binary-output-files?view=msvc-170).

## Exercise metadata across the complete release lifecycle

The v0.1.13 release passed all CI and published normally, but the release
observer failed because the exact run's pull_requests array became empty after
merge. Before freezing a live evidence reader, test each later lifecycle state
it will encounter, including merged/closed PRs and deleted branch refs. Reuse
current genuine already-merged records for bounded read-only endpoint checks;
an open-PR positive control does not establish postmerge retrieval.

GitHub's commit-associated-PR endpoint can still supply a current merged-PR
relationship. Treat it as its own typed endpoint contract: the list has
merged_at and omits the single-PR detail endpoint's merged Boolean. Pin actual
run/head/attempt/workflow, saved authenticated premerge association, current
merged PR/head/source/title and actual tested checkout separately. Never invent
a missing workflow-run association or modify a live response to pass a guard.
Keep unique-run/duplicate/ambiguity and every source/job/artifact assertion.

Cheap static checks of genuine stored shapes caught additional proposal errors
before any qualification attempt: own timestamp output used fractional UTC
+00:00, and workflow association repository objects provided id/name/url rather
than full_name. Prefer pinning/reusing the already-qualified evidence over
another ad hoc parser of the same data. Exercise the full changed caller with
closed transports and negative controls before spending constrained live proof.

A frozen tag's reader remains unchanged. A separately proposed companion reader
must be disclosed as supplemental and cannot masquerade as a passed original
checker. This lesson supplies no evaluator-copy permission, control allowance,
retry, source change, new release or waiver of the original package/native/
rights/final gates. Preserve the postpublication stop until its actual exception
is explicitly decided. See the selected Phase28 postmerge failure and proposal.

Primary contracts: [workflow runs](https://docs.github.com/en/rest/actions/workflow-runs#get-a-workflow-run)
and [PRs associated with a commit](https://docs.github.com/en/rest/commits/commits#list-pull-requests-associated-with-a-commit).


## Check optional arguments and seal control ownership

D52 supplemental release2 passed its closed ten-argument PR-reader control but
failed live at the original nine-argument Release/source caller. A CMake formal
parameter is not optional merely because the function body checks DEFINED.
For optional trailing input, keep the mandatory formals and read ARGV# only
after checking ARGC. Before freezing a changed shared function signature,
enumerate every caller and exercise each admitted arity through the real
function, including the unchanged strict path. Reuse captured fixtures and one
closed process; do not add a new fixture service or live probe for arity.

An offline control source was also edited after its run while its author still
considered preparation active. The parent recovered exactly the recorded bytes;
the changed copy and incident remain preserved. Before freezing, explicitly
close mutable ownership for all control authors. Retain the exact source and
fixture bytes before each invocation, alongside hashes, argv, interpreter and
process records. Hashes identify missing bytes but cannot recover them. These
small snapshots reduce recovery work and avoid rereading large evidence trees.

The original and supplemental failed records remain terminal. A passed offline
control does not waive an exhausted live allowance. These lessons authorize no
retry, new source/package, CI or budget increase.

Primary contract: [CMake3.25 function arguments](https://cmake.org/cmake/help/v3.25/command/function.html).

## Preserve JSON types through writers; keep current state concise

Release4's metadata observer passed run/transport controls, then failed when
CMake JSON GET decoded false as OFF and a writer passed OFF to JSON SET.
Validate actual field types and serialize Boolean literals explicitly. A
validator positive case does not exercise its caller's metadata assembly:
closed controls should reach the actual final writer and parse its output,
including non-draft, draft and wrong-type inputs. Reuse unchanged transport
proof instead of repeating passing checks for margin. This lesson grants no
source change, control call, live retry or budget extension.

Keep selected STATE focused on the current outcome, concrete stop, next actor
and exact command. Preserve long chronological state byte-for-byte in a linked
history file. Concise current state reduces contradictory re-entry decisions
and repeated review of superseded approvals. Historical approval never renews
a spent allowance; a fresh direct decision does not require another command.

Primary contract: [CMake3.25 JSON GET/SET](https://cmake.org/cmake/help/v3.25/command/string.html#json).

## Preflight owned process-launch handshakes before one-shot work

Before reserving a constrained qualification window that uses an owned pipe or
fork/exec protocol, cheaply compare each message's producer and consumer byte
counts and token. Then run a bounded harmless child-launch smoke with the
pinned interpreter and the same descriptor, signal-mask, session/process-group
and watchdog setup. Require exit 0, terminal process groups and unchanged
protected state before reservation. The smoke must not run emulator controls or
other acceptance work. Keep it in local preflight unless it meets the separate
criteria for a recurring CI check. This catches protocol mistakes and local
process-launch restrictions before they spend a one-shot budget; it never
renews a failed attempt. D56's watchdog wrote `b"go"` while its child read one
byte and compared it with the two-byte token, so the watchdog exited 126 and
the first control never started.

## Preserve complete output coverage through parent finalization

Release5's CMake metadata child passed, but retry bookkeeping replaced the output
hash map after a global promotion, dropping its target entry before promotion
receipt validation. Extend the existing map when adding later snapshots; preserve
hashes for outputs outside the attempt directory, including published/final
receipts. Test the actual successful parent finalization and promotion-journal
path using closed files, not only child success or stage predicates. Keep parent
CLI failure distinct from a successful child/persisted result. A saved-only
recovery may be feasible from immutable promotion/source/target/archive hashes,
but it needs its explicit post-result evidence policy; never rewrite the result
or rerun a valid live check to hide a bookkeeping failure. This lesson grants no
source change, retry, certificate, journal append or new budget.
