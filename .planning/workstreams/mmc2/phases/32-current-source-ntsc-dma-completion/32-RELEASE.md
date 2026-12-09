# Phase 32 release

**Result: `v0.1.21` is published and immutable. The exact 18 archives,
`SHA256SUMS` and the provider receipt verify against the release workflow's own
artifacts, and Task 2 verification passed.**

## Release source

The normal release-please path chose version `0.1.21` for the candidate's
`fix(dma)` squash commit. No version was inherited from PR 63 and no older
release or draft was rewritten.

| Item | Value |
|---|---|
| Release pull request | #91 `chore(main): release 0.1.21` |
| Release PR head | `97dbe9873169c0fdba3a8f8e6a84a103f0d80ebd` |
| Release PR base | `2a2ee4a08b6de38daea74f3dc3d64f76a89497fd` |
| Release commit (`release_sha`) | `846317fc72949f07cb21aab650c0bd69c1eee83a` |
| Tag | `v0.1.21` → `846317f` |
| Published | 2026-12-09T06:28:01Z, immutable |

The generated release changes are exactly six files: `version.txt` and
`.release-please-manifest.json` at `0.1.21`, the `CHANGELOG.md` 0.1.21 entry
citing #90 and `2a2ee4a`, the `include/nesturbator.h` patch macro (inside its
`clang-format off` block), the README install snippet and the libretro
`display_version`. No behavior, test, workflow or dependency change.

### Exact-head local checks

- Hygiene preset: **15/15 pass** in 38.57 s, including `hygiene.format` and the
  release-version format checks.
- No-FP preset: `abi.float_scan` passes. The local `abi.undefined_symbols` test
  still rejects Apple `stack_chk_fail`/`stack_chk_guard`; that is the documented
  macOS-only limitation and the hosted Linux lane is the authority.
- Full CI workflow with `NESTURBATOR_ACCURACYCOIN_FULL=ON` under the 1800-second
  watchdog: **exit 0, 702/702, 368.20 s**, package step complete,
  `library_version=0.1.21`, `source_dirty=0`, behavior revision 16, campaign
  124 PASS / 22 FAIL, all five targets pass, `accuracycoin.activation` passes.
- The build-input fingerprint stays `1e5bb9c8…` because the input-hash helper
  normalizes the release-version macros.

### Exact-head hosted checks

Release PR CI run `48238941707` (attempt 1) completed **success** with all 17
required jobs, including `perf` on the unchanged +1% gate; `PR title` passed.
The head had not moved before merge, and the PR merged as `846317f`.

## Publication

The Release workflow run `48242250952` (attempt 1) is bound to `846317f`:

- `release-please` created the draft release `v0.1.21` targeting `846317f`.
- The called CI ran 16 required jobs on `846317f`; `ci / perf` is skipped by
  design on a push. All passed, including the full campaign on Linux x64.
- `publish` ran the existing gates: exactly 18 archives, `SHA256SUMS`,
  attestation of the checksum file, upload to the draft, per-archive
  attestation verification, provider-receipt generation, receipt attestation
  and verification, a byte-flipped archive rejection, draft metadata
  verification, publication, and published metadata verification.

### Published assets

20 assets, all verified against workflow-derived hashes:

| Asset | SHA-256 |
|---|---|
| `SHA256SUMS` | `3651530ccef3e45c1d2a20d9007c209786ff20ddb4e2cdbb3aa1fe12816b4818` |
| `provider-ntsc-release.json` | `938c41a090a1381ebc46d340560ea4f0333bee21d578363177b8af5d0caf0a69` |

The 18 archive digests are the workflow-derived values in
`build/phase32-evidence/plan-32-06/release-workflow-hashes.json`; every
published API digest and every downloaded byte matched, and `SHA256SUMS`
covers exactly the 18 archives with no duplicate or missing entry. Asset IDs
and sizes are retained in `build/phase32-evidence/plan-32-06/release-assets.json`.

### Provider receipt identities

| Field | Value |
|---|---|
| `receipt_kind` / `schema_version` | `provider-release-asset` / 3 |
| Compatibility | ABI 1, behavior revision 16, state format 6 |
| Scenario | DABG, with the gameplay guide, input recipe and audio window |
| Inputs | DABG license, gameplay guide, profile, provider guide, ROM and third-party notices digests |
| `linked_ci.exact_candidate` | run `48235232710`, head `82d0593`, tested merge `7ab08fc` (`refs/remotes/pull/90/merge`) |
| `linked_ci.main` | run `48238893694`, head `2a2ee4a` |
| `linked_ci.release_pr` | run `48238941707`, head `97dbe98`, tested merge `0ad4dbc7` (`refs/remotes/pull/91/merge`) |
| `linked_ci.release_source` | run `48242250952`, head `846317f` |
| Distribution | `receipt_delivery=release-asset`, `rom_in_component_archives=false` |

The receipt independently confirms the candidate, main, release-PR and release
identities recorded in this plan.

## Verification

The Task 2 automated check printed:

```
release sources and exact published deliverables verified
```

It confirmed the release-PR, main and release runs and their complete required
job inventories, that the tag resolves to `846317f`, that the release is
published, non-draft, non-prerelease and immutable, and that all 20 asset
names, published digests, downloaded bytes and the 18-entry `SHA256SUMS`
mapping match the workflow-derived hashes.

## Timings

Actual local and hosted timings are in
[32-CI-TIMINGS.md](32-CI-TIMINGS.md). The release run wall was 777 s; `publish`
took 110 s. No CI timing change was made.

## Triage and worktree cleanliness

- PR #63 was closed as superseded by #90; PR #64 and the dependabot PR #78 were
  preserved as unrelated open work.
- Project-owned phase-28 worktrees carry uncommitted planning files from
  earlier phases. They were inspected, attributed and preserved; the release
  worktree was clean for every qualification run.

## Cleanup

- The isolated publication clone under `build/phase32-publication` is
  task-owned scratch and was removed after the push.
- Downloaded release assets used for verification were held in a temporary
  directory and removed; the retained evidence is the workflow-derived hash
  ledger, the receipt, the asset list and the run identities under
  `build/phase32-evidence/`.
- No test or build processes remain.

## Limitations

- AccuracyCoin results are conformance evidence, not physical-hardware proof.
- No LibFuturo package refresh, installed-consumer validation, hardware or
  title acceptance is claimed; those remain downstream-owned.
- The local no-FP undefined-symbol failure is the documented Apple
  stack-protector limitation; hosted Linux passed the same test.
