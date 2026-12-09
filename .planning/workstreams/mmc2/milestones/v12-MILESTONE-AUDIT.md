---
milestone: v12
audited: 2026-12-07T06:13:19Z
status: gaps_found
closeout_type: override_closeout
newly_acknowledged_artifacts: 5
carried_forward_acknowledgements: 2
scores:
  requirements: 5/6
  phases: 0/1
  integration: 5/6
  flows: 2/2
gaps:
  requirements:
    - id: DELIVERY-01
      status: partial
      phase: "31"
      claimed_by_plans: ["31-03-PLAN.md", "31-11-PLAN.md"]
      completed_by_plans: ["31-11-SUMMARY.md"]
      verification_status: human_needed
      evidence: "Retained source-bound local full workflows name earlier candidate commits 5a0fea61da895aa19c6de6cc3da772aba531671c and cf70498ec7766ee5ccbf1523b269bf5597b70b61, not receipt candidate PR 79 head 5a1c028958d04bb4813a0ca0e32ddbe5b4e54f0c. Exact hosted candidate/main/release gates and public release artifacts passed."
  integration: []
  flows: []
tech_debt:
  - phase: 31
    items:
      - "Optional Nightly run 47748491965 has a terminal same-port session-controls failure outside required Release CI; it was not restarted."
      - "No safe coverage-preserving CI reduction was identified; the measured long platform and session-control jobs already run in parallel."
nyquist:
  overall: inactive
  compliant_phases: []
  partial_phases: []
  not_validated_phases: []
  missing_phases: []
---

# v12 Milestone Audit: Version-bound NTSC provider handoff

## Result

The publisher-side Nesturbator handoff is present in immutable v0.1.20. The
release-bound receipt, package identities, provider profile, DABG scenario,
rights/notices, and required hosted CI identities have been independently
reconciled. The receipt asset is usable by LibFuturo; no shared Nesturbator
checkout is required.

The owner accepted a documented closeout override for DELIVERY-01. Retained
local full-workflow records identify earlier candidates, not PR #79's receipt
candidate; the exact candidate, main, release PR and tagged-release hosted
checks passed. This remains a process-evidence gap, not a demonstrated product
or release defect. The override permits archiving v12 without changing the
raw Phase 31 `human_needed` verification or claiming that a local workflow ran
on PR #79. See [Phase 31 verification](v12-phases/31-ntsc-provider-release-and-receipt/31-VERIFICATION.md#remaining-decision)
and the [release reconciliation](v12-phases/31-ntsc-provider-release-and-receipt/31-11-RECONCILIATION.md#ci-and-release-identities).

## Requirements coverage

| Requirement | Status | Evidence |
|---|---|---|
| PROVIDER-01 | Satisfied | v0.1.20 package profile and guides match their receipt-bound digests and exact release identity. |
| PROVIDER-02 | Satisfied | DABG source/ROM, Zlib terms and notices are bound; the released consumer checks meaningful state, responsive movement, visible output and non-silent PCM with controls. |
| PROVIDER-03 | Satisfied | Packaged `.info` carries the bounded mapper 9/submapper 0 claim; registered tests reject omission and unsupported broadening. |
| RECEIPT-01 | Satisfied under D-30 | Immutable v0.1.20 carries the release-generated receipt, 19 verified asset records, 18 archive checksums and four live successful linked run/attempt records. |
| DELIVERY-01 | Partial | Hosted delivery and release evidence pass. No retained local full-workflow record names PR #79 head `5a1c028...`; the earlier local records are bound to different candidate identities. |
| BOUNDARY-01 | Satisfied | Release and receipt claim Nesturbator provider evidence only; LibFuturo host/gameplay and Playstead acceptance remain downstream-owned. |

## Phase status

| Phase | Status | Verification |
|---|---|---|
| 31 — NTSC provider release and receipt | Archived under accepted closeout override | Raw result remains `human_needed`, 6/7 observable truths, 5/6 requirements complete |

All ten indexed plans have summaries. Plans 31-04, 31-09 and 31-10 are
superseded for this goal; earlier terminal outcomes remain historical.

## Integration and end-to-end flows

The integration review found the publisher path wired with no Nesturbator-side
cross-phase break. One phase is in scope, so there is no cross-phase dependency
to qualify.

| Flow | Status | Evidence |
|---|---|---|
| Run the admitted DABG provider scenario through the installed public C consumer, with positive and negative controls | Passed | Registered `install.gameplay` and exact release Linux job `146395826413`; 699/699 tests passed in that hosted job. |
| Deliver the qualified provider contract through CI, immutable release assets and the receipt | Passed | Candidate/main/release hosted runs, exact tag/source, archive checksums and receipt asset identities match live GitHub state. |

The cross-project handoff is available, but LibFuturo remains consumer-owned.
Its current macOS Phase 12 still pins v0.1.15 and has not yet updated to the
v0.1.20 release URL/SHA or completed player qualification. This is not a
Nesturbator acceptance requirement. No LibFuturo files were changed.

## Deferred and preserved items

- The optional Nightly run `47748491965` failed in same-port
  `retroarch.session.controls`; it is outside required Release CI and remains
  terminal. Do not restart it.
- Release CI timing showed Windows x64 at 571 seconds, macOS x64 at 540 seconds,
  macOS session controls at 457 seconds and Windows ARM64 at 407 seconds. Those
  jobs already run in parallel; no safe coverage-preserving cut was found.
- v0.1.15 remains immutable and unchanged without a receipt. No additional
  product release is needed to resolve this closeout decision.

## Owner decision and closeout override

On 2026-12-07, the owner accepted the recommended override: the earlier
qualified local provider candidate plus exact hosted candidate/main/release
checks are sufficient to close the milestone while leaving DELIVERY-01
partial. The raw verifier report remains unchanged. Five open audit items were
acknowledged as deferred (DELIVERY-01, `entry-review-inhibition`, and the three
pending testing TODOs); two acknowledgements from v11 remain carried forward.
The CLI audit writer recorded these dispositions without changing source
artifact statuses or contents. No new release or LibFuturo checkout is needed
to honor this decision.
