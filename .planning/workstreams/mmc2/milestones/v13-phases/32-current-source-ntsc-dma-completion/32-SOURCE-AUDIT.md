# Phase 32 source coverage and execution graph

Research was explicitly skipped. No research artifact or package installation is required. Existing hardware, conformance and engineering preparation references are carried into all plans.

| Source | Item | Plans | Status |
|---|---|---|---|
| GOAL | Five current-source NTSC DMA behaviors, deterministic save/load, preserved accuracy/docs, exact qualification | 01–06 | COVERED |
| REQ | DMA-05 all five targets, complete same-pin report and non-target dispositions | 01, 02, 03, 04, 05 | COVERED |
| REQ | DMA-06 separate source-backed cycle evidence and owned wrong models | 01, 02, 03, 05 | COVERED |
| REQ | DMA-07 protected PASS keys, deterministic outputs and performance | 01, 03, 04, 05, 06 | COVERED |
| REQ | DMA-08 continuation, derived compatibility and ABI/no-converter policy | 01, 02, 03, 05 | COVERED |
| REQ | TUNE-11 measured local/hosted critical path; no unmeasured CI edit | 05, 06 | COVERED |
| REQ | DOC-01 README, header and release-facing compatibility guidance | 01, 02, 03, 05, 06 | COVERED |
| REQ | QUAL-01 exact local/candidate/main/release/package identities and gates | 04, 05, 06 | COVERED |
| RESEARCH | Owner skipped research; existing preparation timing/conformance/build constraints | Contract; 01–06 | COVERED |
| CONTEXT | D-01 fixed pin/exact baseline/targets/protected rows | 04, 05 | COVERED |
| CONTEXT | D-02 owner-approved candidate path and immutable historical records | 04, 05 | COVERED |
| CONTEXT | D-03 current-source re-derivation; no stale PR transfer | 01, 02 | COVERED |
| CONTEXT | D-04 derived output/state identities, ABI 1, no converter | 01, 02, 03 | COVERED |
| CONTEXT | D-05 protected bytes/admitted route/non-ROM controls | 01–05 | COVERED |
| CONTEXT | D-06 hardware/test/core evidence separation | 01–05 | COVERED |
| CONTEXT | D-07 existing gates, full opt-in, limits and measured-only timing | 04–06 | COVERED |
| CONTEXT | Autonomous seam/test-placement/timing choices | 01–03, 05, 06 | COVERED |

D-NN are audit aliases for unnumbered committed context decisions, not newly imposed decisions. The execution contract contains the complete mapping. Deferred scopes remain excluded.

## Dependency graph

| Plan / wave | Needs | Creates | Checkpoint |
|---|---|---|---|
| 32-01 / 1 | Approval of exact reviewed set; fresh clean main; pinned preparation references | Write-landing tracer and OAM-overlap slice, source/layout entry evidence | None inside authorized execution |
| 32-02 / 2 | 32-01 cycle seam | Explicit pending-state contract, continuation and abort corrections | Only material new scope, if discovered |
| 32-03 / 3 | 32-02 state/abort model | Split-decode conflict correction and compatibility guidance | Only material new scope, if discovered |
| 32-04 / 4 | Final source/state conventions | Strict candidate acceptance inside existing checks | None; acceptance separation already approved |
| 32-05 / 5 | All source/tests/docs/acceptance complete | Exact-source local proof, row dispositions and timings | Unexplained non-target changes block qualification |
| 32-06 / 6 | Passing exact-source local proof and internal review | Candidate/main/release identity and artifact evidence | Historical/terminal hosted stops remain |

Plans are intentionally sequential: bus/APU/header/test files overlap and acceptance consumes final source. No same-wave ownership conflict exists. Each plan has two tasks, each naming no more than five modified files. The leading phase task is a production-path tracer with a failing-first owned cycle test. All behavior-producing tasks have explicit test behavior and automated verification.

## Required approval before execution

The owner must approve the final independently reviewed plan set's exact digests, scope, limits and material risks. Existing authorization approves planning and the candidate-path design, not unknown future execution contents. Once the exact set is approved, routine local checks and bounded fixes do not need repeated approval. No physical UAT is planned. Research, product checks, campaigns and release work were not performed during planning.

