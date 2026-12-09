# Phase 31-03 post-release reader blocker

Updated 2026-11-20 16:29:56 UTC.

## Outcome

The v0.1.15 release is published from `9bc313fcf4e128fb1655ec2d68759f0f33a82734`.
Release workflow `44770737538` passed its release-commit CI and publish jobs;
Nightly workflow `44770737380` passed on the same commit. The GitHub release
contains 18 archives and `SHA256SUMS`.

The approved `MODE=hosted STAGE=release REQUIRE_TITLE_PROOF=ON` evidence reader
then stopped before it wrote final release evidence. No assets were downloaded
by this failed invocation, and no rights or receipt route was called.

## Diagnosis

The failing lookup is for PR 76's successful CI run, not for release-source CI.
Run `44763046537` attempt 2 reports:

- workflow path `.github/workflows/ci.yml`
- event `pull_request`
- head `682389e75fe248256f70e23cf98d26f044e232df`
- status/conclusion `completed/success`
- `pull_requests: []`

The GitHub run record was inspected after PR 76 merged. The reader's
`pr_live_unique_run_index` requires the requested PR number to appear in the
run's `pull_requests` array; it drops runs whose association array is empty,
then returns `run-identity-mismatch`. The relevant code is in the frozen
candidate checkout `build/phase31-provider/tests/cmake/provider_receipt.cmake`
around lines 1250–1310. The captured API observation is
`build/phase31-evidence-repair-01/release-pr-run-postmerge-observation.json`
(SHA-256 `d5bfec51a046088f3d52653eb5b749fa35a7deac0a1a0166a4899c6723ae2200`).

This is a post-merge evidence-reader limitation. It does not invalidate the
green Windows ARM64 retry, PR title proof, release-commit CI, Nightly, or
publication. The pre-merge `release-evidence.json` remains unchanged at
SHA-256 `5bb9efee974853b770211a65e0cc9e08d9ebab6877103f2569250f7bb972e5aa`.
Independent release-asset download, checksum/attestation and tagged-archive
checks remain incomplete because the reader did not reach those steps.

## Recovery boundary

Do not retry the same reader, edit or move the published tag, download assets,
or call the receipt/rights route under the old plan. Resume with
`$gsd-autonomous --ws mmc2` in a fresh 30-minute window. The assistant should
first carry out the required discussion and bounded review, then plan a
corrected evidence route that preserves the exact pre-merge title/CI proofs and
binds all post-publication records to their actual immutable identities. Any
future receipt attempt still needs direct owner approval after its exact
dossier is prepared.

At handoff, the assistant stops at the 30-minute workflow limit. The owner acts
next by starting the command above; no additional decision is needed merely to
preserve this stop.
