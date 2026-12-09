# Phase 31 Plan 02: Offline receipt controls and fresh bindings

**Status:** Complete  
**Base:** `bf9aacb3244ea40b2c2afb62651ef063c7452c1f`  
**Worktree:** `build/phase31-provider`

## Delivered

- Routed the production GitHub Actions reader through small transport facades. The existing receipt control temporarily replaces them with closed fixtures that reject any unexpected API path, then restores the live transport.
- Exercised the real run-record producer and validator on a successful resulting-main push with `pull_requests: []`, including exact run ID, attempt, head, checkout, workflow path, event, required check and all required jobs. The control also exercises a PR run with its exact PR association and tested-checkout log.
- Added production-reader negatives for wrong workflow path, head and event, duplicate exact runs, wrong PR association, and missing or failed required jobs. Existing title, duplicate, release-record and receipt controls remain in the registered control.
- Added provider-guide SHA-256 to local acceptance. The fresh published path accepts the paired `PUBLISH_ATTEMPT_ID` and `REVIEWED_INVOCATION_SHA256` only with `REQUIRE_TITLE_PROOF=ON`, validates the exact provider guide before the rights fetch, and binds both values plus a provider-only NTSC/DABG scope into the receipt. Legacy callers keep their previous published receipt shape when the pair is absent.
- Added offline valid, mismatched and malformed controls for the attempt tuple, guide digest and receipt scope. Published preflight now checks acceptance/release evidence, output absence including symlinks and fresh bindings before the single existing rights fetch.
- Updated release guidance with the library archive's guide, profile and license paths; package version discovery from the installed header and pkg-config file; and the exact-tag source path for the separate receipt overlay.

The change is limited to `tests/cmake/provider_receipt.cmake` and `docs/releases.md`. No CTest registration or timeout changed.

## Verification

- `provider.receipt.controls` passed in 2.47 seconds, below its existing 15-second timeout.
- The focused provider/profile and release-policy selection passed 8/8 in 3.01 seconds.
- `git diff --check bf9aacb3244ea40b2c2afb62651ef063c7452c1f..HEAD` passed; the product worktree is clean.
- The run-record tests use closed synthetic API and log responses. No upstream rights fetch, full workflow, hosted CI, PR or release ran in this plan.

## Commit

- `136bd3a` — `fix(receipt): bind fresh NTSC provider evidence`

Plan 31-03 is next. It owns one clean-candidate qualification and the normal PR, CI and release gates; no receipt attempt occurs there.
