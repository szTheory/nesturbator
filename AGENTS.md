# nesturbator

## Workflow handoffs

- Speak to the owner in everyday English. Avoid unexplained GSD terms and
  bureaucratic phrases such as “owner grant” or “evidence route.” Say what
  happened, what project rule applies, and what action follows. Do not ask the
  owner to supply technical details that can be determined from the repository.
  If a real approval stop remains, name the exact operation the current plan
  does not cover and why.

- For planning, implementation, verification, CI monitoring, shipping and
  release work, read and apply
  [verification and CI/CD policy](.planning/VERIFICATION-POLICY.md). Resolve
  technical checks through useful automation or bounded agent review before
  considering human UAT. Prefer cheap consistency checks before long runs when
  they catch predictable failures; one-off throwaway verification is useful
  when it answers a real question. Maintain CI checks only when recurring
  detection earns their cost. Whenever CI or release workflows run or finish,
  inspect job/step timings and failures for safe iteration and cost improvements.
  Use targeted local `act` replay when it can check a supported workflow path
  before hosted CI; the policy describes its limits and when a cheaper check is
  a better fit.

- At a GSD stopping point, end with one exact, copyable next OpenGSD command
  and a plain-language sentence explaining what it does. State whether the
  user can clear context before running it. In autonomous mode, use the single
  autonomous entry for a fresh session; the agent drives internal discuss,
  plan, execute, verify and release steps without making the owner run them.
- When work is blocked, say whether it will continue automatically, what is
  blocked and why, what action is needed, who acts next, and what that action
  authorizes. Avoid vague handoffs such as “when ready.”
- Before handing off, update `.planning/STATE.md` with the actual outcome and
  next command. When a fresh session needs additional context, link a concise
  resume file there. For a selected workstream, use its STATE and resume instead
  of the root STATE. Read both before resuming work.
- Before every `$gsd-plan-phase N`, always run `$gsd-discuss-phase N` first,
  including the first phase of a new milestone. Discussion captures phase
  decisions in context for planning; do not skip directly to planning.
- Keep detailed evidence in linked artifacts. Continue authorized work within
  the current step; stop at the required phase or milestone boundary.
- Give disposable output a per-task temporary directory. Before pausing or
  finishing, close task-owned test processes, keep required evidence, and
  remove obsolete scratch files, test reports, traces, caches created for the
  task, and disposable resources. Verify cleanup. Preserve user files, active
  services, and shared caches.
- Treat a blocker as local to the route it blocks. When a package, release,
  consumer, or measurement gate stops one path, check the current product
  roadmap, seeds, and evidence for independent emulator work and recommend the
  strongest justified next scope. Do not leave the project waiting on an
  upstream or adopter event when a supported core capability can proceed.
- Always state the recommendation explicitly before presenting alternatives
  or asking the owner to choose, and say when you are applying it.
- When the owner invokes `$gsd-autonomous`, continue through the remaining
  authorized workflow steps without asking for per-step acknowledgments. Carry
  forward decisions already recorded in context and use the owner's selected
  direction as the default. Stop only for a real blocker, unavailable
  human-only evidence, a materially new authority/cost/risk decision, or a
  required phase/milestone boundary. Preserve all exact limits, no-retry stops,
  and evidence gates; autonomy never waives them.
- For phase decisions, recovery discussions and technical reviews, read and
  apply [discussion policy](.planning/DISCUSSION-POLICY.md): bounded parallel
  subagent review across relevant roles, primary-source research, adversarial
  synthesis and automatic handling of routine choices. On autonomous re-entry,
  follow a pending discussion recorded in the selected workstream's STATE and
  resume file before context-exists shortcuts or execution-blocker routing.
- Release PRs may be merged and published automatically once all required CI
  checks on the current head are green. At each milestone closeout with a
  release-worthy change, the owner authorizes the normal release path: triage
  related PRs, push/open the required PR, verify its required CI and main CI,
  merge when green, publish the package, and verify its artifacts. Check that
  project-owned worktrees are clean before release; preserve unrelated dirty
  work and resolve its ownership instead of discarding it. Record the released
  version and exact source identity. This authority does not restart an
  interrupted CI or campaign run; keep that stop until separately authorized.

A NES emulator core in C. This repository ships three things: a C library, a
headless command-line runner, and a libretro adapter. RetroArch or another host
provides the window.

Project state lives in `.planning/`, a private git submodule
(`szTheory/nesturbator-planning`). Initialize it with
`scripts/setup-planning.sh` (maintainer access only); CI checks out the public
repository without it. Reference material with sources is indexed in
`.planning/preparation/README.md`; open the file it points to before designing
or building a subsystem.

## Rules

1. **Own code.** All emulation and test code is written here. `libretro.h` is
   the only vendored file. The core library links only the C memory functions.
2. **Three deliverables.** Library, runner, libretro adapter. No window,
   audio-device or input-device code.
3. **Clean tree.** No ROM or BIOS bytes except test ROMs listed in
   `tests/roms/manifest.txt`. No personal paths, email addresses or names.
   Commits use the GitHub noreply identity. `scripts/hygiene.sh` checks this on
   every commit and push.
4. **Clean room.** Implement from hardware documentation and from test
   behaviour. Do not open GPL or LGPL emulator source, and keep no copy of it in
   the workspace; reference emulators run only as released binaries.
5. **Deterministic core.** Integer-only. All state lives in the instance. The
   same inputs give the same frame and audio hashes on every platform.
6. **Tested and documented together.** Every behaviour change lands with a test
   run by `cmake --workflow --preset ci`, and the README and the public header's
   comments are updated in the same change. Checks are automated; none waits on
   a person.
7. **One step at a time.** By default, run one GSD step per command, then stop
   and report what finished and what comes next. An explicit `$gsd-autonomous`
   invocation is the owner's authorization to orchestrate the remaining steps
   in the current milestone, subject to every stop and gate in this file. For
   `$gsd-execute-phase`, omit `--wave` by
   default so the scheduler runs the full phase work its current readiness
   gates permit. If a predecessor must first produce a summary, resume with the
   same unfiltered command after that gate passes; use a wave filter only when
   the owner requests staged execution or a real gate requires that slice.
   Before dispatch, compare `phase-plan-index`'s incomplete/ready plans and
   computed waves with STATE and ROADMAP. Resolve stale completion records or
   unexpected plans first; a blocked canonical summary does not close completed
   recovery work, and `--wave` is not a workaround for that mismatch.
   Inside a step, proceed without asking for routine confirmations. Work on a
   phase branch; merge by pull request with a Conventional Commit title.
   After milestone setup, the next phase command is `$gsd-discuss-phase N`,
   followed by `$gsd-plan-phase N` after discussion completes.

8. **Rolling direction.** Before each new-milestone and complete-milestone
   step, read `.planning/PRODUCT-ROADMAP.md` alongside project state, the
   latest audit, seeds and release evidence. Within that same step, reconcile
   delivered and partial outcomes, preserve unresolved debt, refresh all four
   horizons and promotion triggers, and record why ordering changed or stayed.
   Also check LibFuturo's current roadmap, provider contract and consumer
   evidence against Nesturbator's released capabilities. Prefer a current
   checkout or a fresh owner-supplied report; never treat an older sibling plan
   or profile as the current target. If LibFuturo has no high-value
   Nesturbator gap, continue general emulator work and weave consumer checks
   into relevant mapper, accuracy or region milestones instead of inventing a
   standalone migration milestone. Record what changed and what remains
   consumer-owned in the product roadmap and
   [integration context](docs/coordination/milestone-context-2026-11-03.md).
   Present the preferred next scope and important alternatives. Commit the
   refreshed product roadmap with the step's artifacts. Only approved scope
   is Immediate/committed; future direction remains proposed. At closeout,
   archive the agreed direction with the milestone. Do not run another
   lifecycle command to perform this upkeep.
   At every new milestone, without being asked, pick the strongest candidate
   and pressure-test its scope with bounded parallel subagents (the discussion
   policy) before discussion of its first phase. Cover scope, risks and blind
   spots; leave phase design to discuss and plan.

## Private planning store

`.planning/` is a private submodule. The public repository tracks only the
submodule pointer and `.gitmodules`.

- Planning changes are committed by `scripts/planning-sync.sh` from the
  `pre-commit` and `pre-push` hooks; do not hand-commit `.planning` paths.
  GSD runs with `commit_docs: false`.
- The pre-push hook pushes the private planning repository before the public
  push.
- CI never initializes the submodule. Code, tests and the release path must not
  read `.planning`; deliberately public release evidence lives under `docs/`.
- Owner-specific notes about the local ROM or library inventory, personal
  paths, logs or this machine go in the ignored `/.local/` directory or outside
  the repository, never in a tracked file.
- The public history still contains planning content from before the submodule
  migration. Removing it from history is a separate, explicit rewrite decision.

## Style

Small modules, plain control flow, fixed-width integer types. A hardware comment
says what the hardware does and cites its source. To decide how to do something,
follow the ladder at ponytail.dev: remove the need, reuse what is here, use the
standard library, use the platform, and only then write the minimum new code.

Prefer a small owned helper or justified local duplication to another
dependency. Add a dependency only when existing code, the standard library
and the platform cannot handle a demonstrated need simply; keep its tree
small and its abstraction local. The ownership and clean-room rules apply.

## Personal playtesting

At milestone boundaries or before personal host setup, read
[playtesting lessons](.planning/playtesting/LESSONS.md). Steam Deck with ES-DE
and RetroArch is a useful daily-feedback route before deeper Playstead work.
Use existing library entries and persistent save locations for personal play.
A test collection should reference those entries, with per-game core selection,
so the same games and progress remain usable for daily play. Preserve other
cores' incompatible state files in their normal core-specific storage. Record
brief user observations as scoped smoke evidence; higher-confidence device
and performance testing can follow when the owner wants it.
Before recommending play, read the
[scene-first guidance](.planning/playtesting/LESSONS.md#scene-first-checkpoint-lessons).
Give the scene, known original quirks, visible expected/failure behavior,
verified access method and likely effort; mark uncertain comparisons. Record title and exact-scene results separately as dated evidence
alongside CI; verify current cheat/state support before proposing shortcuts.
Before converting gameplay findings into CI, read the
[regression direction](.planning/playtesting/AUTOMATION.md). Prefer small owned
fixtures with independent oracles and preserve unique regression coverage.
Keep connection details, identifiers, personal paths and raw private artifacts
outside Git; record only sanitized lessons and scoped observations.

## Standing engineering authority

Task approval includes required local verification, fixes and bounded retests.
Apply an approved compatibility policy without asking again for each saved
field or version bump. Runtime alone is not an approval gate. Preserve explicit
external/hosted stops and resource limits; ask only for a materially new
consequence.

Owner direction added 2026-11-21: Do not ask for per-attempt approval for
local tests or necessary local retests in an already authorized task. After a
failure, diagnose it, preserve the original result, make the scoped fix, and
run the required bounded retest even if an earlier local invocation failed or
its plan-level attempt count was consumed. Before a scarce or long check, run
the cheapest useful consistency checks first. For a nontrivial failure, use a
small fan-out of independent reviewers for source/behavior, test/evidence, and
scope/limits; after a retest, independently inspect the result and timing. Keep
the configured per-test, child, resource, and 30-minute workflow caps. This
local authority does not restart a separately terminal hosted CI run, canceled
remote campaign, or unrelated historical attempt; it does not authorize new
source scope, hosted runs, pushes, merges, or releases by itself.
Bound any multi-attempt recovery with a finite attempt count or shared window;
after a repeated failure, step back and reassess instead of repeating the same
check unchanged.

Before pushing a candidate to CI, run all applicable local checks that the
project can reproduce on that exact commit, including focused checks, the
accepted full local workflow, and existing package/provider checks when in
scope. Use `act` only when its supported local path answers a useful remaining
question. Record unsupported hosted-only parts and local evidence. A local pass
does not replace required hosted checks.

When using Docker, name images, containers, volumes, and networks with a clear
project/task prefix such as `nesturbator-phase31-receipt-recovery`, and label
owned resources when supported. After the task, remove only resources created
for it and verify cleanup. Do not use generic names or broad prune commands that
could remove unrelated resources.

The owner grants standing authority for local CMake configure, build, test and
workflow commands, including full CI and its configured acceptance campaigns;
do not ask for per-run approval. Plan-level gates that request separate owner
authorization for local CMake CI are satisfied by this standing authority.
The owner also grants standing authority for automated local ACT/Cachegrind
captures explicitly scoped by an approved plan; do not ask for separate
per-capture authorization. Preserve each plan's exact time/resource limits,
one-shot and no-retry stops for those captures. This authority does not add an
unplanned capture, authorize out-of-scope profiling, install tools or pull
images, or expand into candidate, hosted, or release work.

When an exact reviewed plan has been presented with its digests, scope, limits
and material risks, the owner's subsequent command to execute that plan counts
as direct approval for that exact reviewed scope; do not ask for a redundant
end-of-step confirmation. A generic `$gsd-autonomous` command issued before the
plan and its concrete limits exist authorizes orchestration of the workflow but
does not approve unknown future plan contents. Stop only if the plan changes
materially or a new authority, cost or risk decision appears.

Before a scarce or long check, look for the cheapest independent consistency
check that can catch predictable setup mismatches. Run that check before the
one-shot when it is within the approved scope. After a failed guard, preserve
the result and stop under its existing limit; a fix and cheap preflight belong
in a fresh reviewed scope, and never renew the failed attempt. Avoid repeated
diagnostics or broad test additions when one focused check answers the question.

Bound each full workflow to a 30-minute wall-clock limit, preserving stricter
per-test, fixture and resource caps already configured. After a failure,
diagnose it before rerunning; a necessary local retry within the same scope and
limit does not need another approval. The milestone-release authority above
covers its required hosted checks, pushes, PRs, merges and publication. Stop and
report if a run would exceed the limit or expand beyond that release scope.
