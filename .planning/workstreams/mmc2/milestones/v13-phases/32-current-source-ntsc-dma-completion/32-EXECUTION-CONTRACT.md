# Phase 32 execution contract

All six plans inherit this contract. Planning is not execution approval. Before starting any task, the orchestrator must retain the owner's approval of the exact independently reviewed plan set, with its SHA-256 digests, scope, limits and material risks. Do not request per-test approval after that decision. A materially changed plan returns for review.

## Decision traceability

The committed CONTEXT uses unnumbered bullets. These local aliases identify those bullets without changing CONTEXT.

| Alias | Locked decision | Implementation |
|---|---|---|
| D-01 | Fixed AccuracyCoin pin, exact release-source baseline; five failed targets and protected passes | 32-04, 32-05 |
| D-02 | Separate fresh candidate acceptance; immutable history; classify all rows and disposition non-target changes | 32-04, 32-05 |
| D-03 | Re-derive on current source; no wholesale PR 63 port or inherited format/result | 32-01, 32-02 |
| D-04 | ABI 1; behavior revision follows output; format follows serialized bytes/meaning; no converter | 32-01, 32-02, 32-03 |
| D-05 | Preserve protected bytes/provenance; admitted fixture route; owned non-ROM wrong-model controls | 32-01 through 32-05 |
| D-06 | Distinguish hardware sources, accepted test outcomes and observed core behavior | 32-01 through 32-05 |
| D-07 | Existing API/jobs/tests/gates/caps; explicit full campaign; timing changes require measured safe saving | 32-04 through 32-06 |

Autonomous context choices are retained: begin at bus/APU cycle seams; prefer existing core.apu and bus.unit tests; inspect actual timings rather than forecasting from historical runs. Research was explicitly skipped; no RESEARCH.md is required and no new dependency or framework is selected. Discovery is Level 0: owned C/CMake code and existing harnesses only. Graph context is disabled; no agent skills were configured. Estimate calibration returned factor 1, zero samples, confidence low.

## Entry and immutable inputs

Before implementation, query live main, fetch its exact commit and record the full SHA, source-tree identity and clean status. Create a clean isolated phase worktree at that commit; preserve all other worktrees and user files. Planning commits can be carried as planning-only artifacts. Record any mainline difference from the opening source 939bfbed1c72586fa101959794b60039f31754e8; reassess materially changed scope before editing. Inspect actual include/nesturbator.h, src/internal.h and src/state.c before selecting compatibility values. Opening observations are ABI 1, behavior revision 10 and state format 4; they are not final version instructions.

Keep tests/accuracy/input-binding-v1.json, tests/accuracy/baseline-metadata.txt, tests/accuracy/scoreboard.txt, retained old-pin evidence, migration mappings, original report bytes and fixture manifest/provenance unchanged. The historical fingerprint/checker functions keep their strict semantics. New candidate acceptance is a separate route within existing checks, not relabeling history. If historical checker source is reorganized, retain an exact historical validator copy and authenticate its original bytes; do not make current source pretend to match historical hashes.

Fixture pin: 6bee919529289c555803b612b8c9e4f7eaaeeabb; ROM SHA-256: 8ac8904a3cf26fbdfa6be501e414d45886ff4478d30dee8e58fa436cf5fd5adc; inventory SHA-256: 7d022800d01ad81159109bf7457af94ab6f80e4a682fce716ec476f7c454a4a5. Use only the existing admitted fixture route. Do not commit ROM bytes, create a substitute ROM, change campaign navigation or fetch a new pin.

The current-source historical comparator is release run 47748491756, artifact 16029610994, archive digest 265ed011202821e17f8daf9cee931c9740ebd9d54af8aa2330355e83e404e1bb, full report digest 56ebd01adb97b3916fde36f8739602284d951a1fd00d84285bb4ef441fb463a3, clean source 939bfbed1c72586fa101959794b60039f31754e8. Retrieve and authenticate its saved report/metadata through read-only artifact access when needed; never rerun it. It contains 119 PASS / 27 FAIL, 146 scored rows and five DRAW entries. Older binding metadata describes a different historical observation; keep those identities distinct.

## Implementation and verification bounds

Only DMA Landing on Write, DMC DMA + OAM DMA, DMC DMA Bus Conflicts, Explicit DMA Abort and Implicit DMA Abort are correction targets. No unrelated AccuracyCoin correction, OAM/sprite evaluation rewrite, PAL/Dendy, public API, dependency, CI lane, scheduler rewrite, general optimization or consumer qualification.

Tests use owned C data and independently stated cycle expectations; never copy protected ROM bytes. Cite NES-HARDWARE-CPU-APU section 2.2 and its pinned HWC.01/HWC.25 sources, with AccuracyCoin expectations labeled separately. Do not assume the five behaviors have one cause. In the phase evidence record, give each distinct correction its source citation, phase/address/cycle expectation, observed result and wrong-model rejection.

Every behavior commit contains its test and paired README/public-header explanation. If one task prepares serialization fields, retain the state-format change, its tests and explanation in the same commit. Do not expose a new public mid-cycle API. Existing public frame calls stay synchronous; save/load controls reach actual existing internal pending-state cutpoints and prove public continuation from the restored machine.

Run commands from the isolated checkout root. Configure/build before any listed CTest command. All commands are bounded by the existing configured caps; focused selections must select the intended tests, not merely return success with no tests. Preserve fixture dependencies. Background local apps/tests by default. Use task-owned build/phase32-evidence directories; retain logs, exact command/environment, timestamps, test inventory, source and report/package digests, failures and timing summaries. Remove obsolete scratch and terminate task-owned processes before handoff; preserve admitted fixtures/shared caches.

Full local qualification explicitly starts with cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON, then cmake --workflow --preset ci under a verified process-group watchdog with 1800 seconds wall time. The subsequent preset configure preserves the cache option; verify actual cache/test registration before running. Do not substitute an environment variable for the CMake cache option.

Preserve 32 cold-boot frames, five frames per navigation step, two attributed-start frames, 1800 execution frames, 41503 campaign frames; 15 seconds/page, 10 seconds collection, 370 seconds campaign CTest. Preserve protected-observation 30-second child and 760-second outer caps and all stricter configured tests/resources. Full-workflow cap includes its configure/build/test/package path. No extension on timeout. Before a long check inspect closure, fixture hashes, source identity, registration and budget. Local recovery: preserve failure, diagnose, apply a scoped repair, then at most two corrective full-workflow retests, each separately capped at 1800 seconds; repeated failure requires reassessment. This finite local recovery does not renew any historical or separately terminal attempt.

## Qualification and release

All protected PASS keys, including DMA + $4015 Read, Misaligned OAM DMA and INC $4014, must remain PASS. Compare every non-target status/raw/frame change against the authenticated baseline. Record a source-backed disposition; unexplained changes or unrelated defects block qualification. Changes to protected PASS results cannot be waived by totals. Keep 146 scored rows complete, unique and terminal, and five DRAW rows separate. A report/parser control is not an emulator campaign.

Retain exact commit and input-tree bindings for local candidate, PR head and actual tested merge checkout, resulting main, release PR and published release commit. Different identities need their own required checks; no inference from PR-head success to main/release success. Before every pushed candidate, run applicable exact-commit local focused/full/package/provider checks. Do not borrow PR 63 or v12 local-workflow results.

Required hosted checks remain unchanged, including six-platform hash equality, sanitizer/integer-only checks, session controls and the existing +1% Cachegrind performance gate. Keep allow files unchanged. No unplanned local profiling or tool/image installation. A local ACT replay is optional only if an already available supported path answers a remaining concrete question; never a replacement for hosted checks.

Measure local stages and actual hosted job/step timings and critical path. The selected implementation is a measured review with no CI timing edits. Report safe opportunities only with candidate-specific evidence; if an edit is justified, prepare an exact bounded addendum for review, preserving all jobs/gates/caps. Do not start a new measurement campaign merely to produce a timing change.

The normal milestone release path is authorized only after approval of this exact reviewed set: internal review/fixes, exact-source local checks, push/open candidate PR, required head checks, merge, required main checks, normal release PR and its exact-source local/hosted checks, publish after passing exact-release CI, verify archives/digests/attestation/provider receipt. Preserve project-owned worktree ownership; do not discard unrelated dirty work. Do not restart terminal historical CI, campaign, profiling, recovery or Nightly attempts. A newly terminal hosted failure is diagnosed and reported without an automatic rerun.

## Material risks

DMA arbitration and register side effects can regress previously passing cases. New pending-state meaning can invalidate old save states; the approved no-converter refusal policy applies only when the actual layout/meaning requires a format change. Candidate acceptance separation can accidentally weaken historical validation or accept stale results; closed negative controls precede campaign spending. Cross-platform/performance or unrelated-row differences may block shipping despite five target passes. These are evidence gates, not permission to reduce scope.

