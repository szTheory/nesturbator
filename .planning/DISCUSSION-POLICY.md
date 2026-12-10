# Discussion and autonomous re-entry policy

Owner direction recorded 2026-11-10 and reaffirmed 2026-11-15. Applies to
phase discussion, recovery decisions, planning tradeoffs and technical reviews.
Read this with [verification policy](VERIFICATION-POLICY.md) and
[project rules](../AGENTS.md).

## Review the actual decisions

1. Read the selected workstream's STATE, resume file, approved context and
   current evidence. Enumerate unresolved decisions and retain settled ones.
   Match the review effort to their practical consequences.
2. Use a small parallel group of subagents with distinct questions or relevant
   responsibilities. Group related decisions so each material decision receives
   the needed breadth without spawning every possible role/decision combination.
   Use the project's model/effort routing and lightweight-review preferences.
3. Select roles from the problem. For this emulator, common roles are C/API and
   state architecture, test/evidence and CI/release engineering, security and
   clean-room/licensing, and product/consumer integration. Add rendering, audio,
   timing or performance expertise when those systems are affected. Use UX/design
   expertise for actual interface decisions. Unrelated specialties add no value.
4. Start with repository evidence and owned patterns. Research online where
   changing facts, specialized uncertainty or a material alternative warrant it;
   prefer official documentation, standards and original research. Relevant
   lessons from other products/ecosystems can inform the comparison. Keep source
   facts, inferences and unresolved uncertainty distinct, and retain links. Apply
   the project's clean-room restrictions throughout.
5. For each decision, compare the viable options: benefits, costs, concrete
   examples, failure modes, edge cases, patterns, anti-patterns and lessons.
   Apply the dependency ladder in AGENTS.md: prefer existing owned code, the
   standard library/platform and small local helpers or justified duplication;
   justify any new dependency by a demonstrated need and its tree/maintenance cost.
6. Synthesize one coherent recommended set, then challenge its assumptions and
   strongest alternative in a bounded adversarial pass. Reuse reviewers for
   follow-ups. Add another review only when a specific unresolved question could
   change the recommendation, acceptance plan or required authority. Stop at
   diminishing returns; exhaustive role enumeration is not a completion goal.
7. Record decisions, sources, rationale, rejected alternatives and evidence limits
   once in the existing phase context/discussion/research artifacts. Apply routine
   recommendations consistent with approved scope and direction. Ask the owner
   only about scope, authority, exact budgets/stops, material risk/cost, an
   irreversible consequence or unavailable human-only evidence. Present the
   concrete recommendation and consequence before that question. A technical
   research conclusion does not accept risk or renew a spent attempt.

Completion means every material decision has a supported recommendation or a
specific unresolved owner decision, with an executable verification approach.
Aim for a coherent recommendation usable in one pass; retain uncertainty honestly.

## Recover forward after a blocked route

When a route fails, preserve its failed evidence and exact stops, then diagnose
the cause and reconsider the path to the underlying project goal. Do not let a
route-local blocker end an active autonomous workflow while an independent,
authorized scope or a materially different recovery plan can move the project
forward. After repeated tooling or orchestration failures, step back and remove
the source of churn instead of layering on another nearly identical wrapper.
Put a cheap, independent consistency check before any long or one-shot work
when it can catch predictable path, identity, argument, fixture or budget
mismatches. A preflight can prevent avoidable work, but it never renews a spent
attempt, changes protected evidence, or supplies missing acceptance proof.

## Resume through autonomous mode

When the owner invokes `$gsd-autonomous`, resolve the requested workstream and
read its STATE and linked resume file before dispatching work.

If they explicitly record a pending follow-up discussion, run that discussion
once before the generic blocker handler or `has_context` shortcut. This project
override permits new decisions to be discussed even when an older CONTEXT exists.
Preserve prior decisions and failed evidence; append the follow-up rather than
deleting context or replaying settled questions. Use the bounded review above and
the owner's delegated defaults for routine choices.

Mark the pending discussion handled in both STATE and its linked resume file
when its result is recorded; update their next action and result link together.
If an owner decision remains, save the concrete question and completed research
so re-entry presents that decision without repeating the fanout. Continue through
authorized planning, implementation, verification, review and release work until
a real decision, preserved stop or required boundary. A blocked execution route
does not block authorized read-only discussion/research. A discussion, autonomous
invocation or workflow preference alone does not renew a failed run, change a
baseline, authorize another candidate, waive a gate or expand an exact budget.

For a fresh-context handoff, STATE and its resume file must contain the exact
autonomous entry command, the pending discussion or concrete owner decision,
the preserved limits, and who acts next. Internal stage commands are for the
orchestrator; the owner need not run them. Keep the user-facing handoff to one
copyable autonomous entry command. When that mode is already active, ask a
necessary owner decision directly in chat and continue after its answer; do not
require another command to dispatch the authorized next step.
