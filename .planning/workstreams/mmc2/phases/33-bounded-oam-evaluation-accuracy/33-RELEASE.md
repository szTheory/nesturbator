# Phase 33 release

**Result: `v0.1.22` is published and immutable. The exact 18 archives,
`SHA256SUMS` and the provider receipt verify against the release workflow's own
artifacts, and the plan's exact verification passed.**

## Release source

The normal release-please path selected `v0.1.22` for the Phase 33 `feat(oam)`
squash commit. No version was inherited and no older release or draft was
rewritten.

| Item | Value |
|---|---|
| Release pull request | #95 `chore(main): release 0.1.22` |
| Release PR head | `11dfe36a64a71c145d8195cd151743dc05849e19` |
| Release PR base | `1a9d7079909b38f81087fd0ff88e5cfdf29e7d91` |
| Release PR tested merge | `f7df5f4c429ba308d8badc5e0161db80f9a52ec1` |
| Release commit (`release_sha`) | `bc93e10eea639a21732eeb914ecd99bfeaadd5c0` |
| Release commit parent | `7f68c8ea8fad86898d4d79b27f9eeba94b4b7415` (allow-entry removal merge) |
| Tag | `v0.1.22` -> `bc93e10` |
| Published | 2026-12-10T04:02:59Z, immutable |
| Release PR CI | `48460713250`, attempt 1, success (17 required jobs incl. `perf`) |
| Release PR title | `48460713334`, attempt 1, success |
| Release-source run (`release_pr:` #95, `release_source_run:`) | `48465471315`, attempt 1, success |
| Implementation main (phase PR merge) | `1a9d7079909b38f81087fd0ff88e5cfdf29e7d91` |
| Candidate PR | #94 head `c74e161`, tested merge `e59a2a42` |

The generated release changes are exactly six files: `version.txt` and
`.release-please-manifest.json` at `0.1.22`, the `CHANGELOG.md` 0.1.22 entry
citing #94 and `1a9d707`, the `include/nesturbator.h` patch macro, the README
install snippet and the libretro `display_version`. No behavior, test, workflow
or dependency change.

## Publication

The Release workflow run `48465471315` (attempt 1) is bound to `bc93e10`:

- `release-please` created the draft release `v0.1.22` (12 s).
- The called CI ran 16 required jobs on `bc93e10`; `ci / perf` is skipped by
  design on a push. All passed, including `ci / build (macos-15-intel)` (703 s),
  `ci / hash-equality` (8 s) and `ci / CI required` (2 s).
- `publish` (124 s) ran the existing gates: exactly 18 archives,
  `SHA256SUMS`, checksum attestation, upload to the draft, per-archive
  attestation verification, provider-receipt generation and attestation, a
  byte-flipped archive rejection, draft metadata verification, publication, and
  published metadata verification.

Run wall from first job start to last job end: **1,680 s** (03:35:04Z to
04:03:04Z). Critical path: `ci / build (macos-15-intel)` 703 s after a queue ->
`ci / hash-equality` (8 s) -> `ci / CI required` (2 s) -> `publish` (124 s).

## Published assets

20 assets, all verified against workflow-derived hashes:

| Asset | SHA-256 |
|---|---|
| `nesturbator-0.1.22-library-linux-arm64.zip` | `89c22a7528fa387a30aed60e829ba116a25fa99710e8bf92664b2dc81459abb6` |
| `nesturbator-0.1.22-library-linux-x64.zip` | `978d60c888bc2d4f8588bd08c1f2499cc0aa96c80429ebd2bf4fd458ea71f8a0` |
| `nesturbator-0.1.22-library-macos-arm64.zip` | `4ff1a6779e7fc1baa71adcc6d5e4126bb175ea0b7706f7a69060b0bfd1bee5a3` |
| `nesturbator-0.1.22-library-macos-x64.zip` | `422ca96bc6741eab3d92a72c1f957e6a6037c4924f7a3fcf348b02587a6ce8dd` |
| `nesturbator-0.1.22-library-windows-arm64.zip` | `7a1681775c00926ae699855e93f300c59808c9a888f14408119d5f4f4d048593` |
| `nesturbator-0.1.22-library-windows-x64.zip` | `ff15dc890926164a20390383e942bcc256cc1429c0e4c5fe123e80738a5f15b1` |
| `nesturbator-0.1.22-libretro-linux-arm64.zip` | `a30d11c2cd194f3da10385c9a4ee3a1ab6bf1071b5952db58ba523fc71764f03` |
| `nesturbator-0.1.22-libretro-linux-x64.zip` | `67636579a7311c57e5d8a9c91674de8bda7bfb498c2e08c4e20d6b66aebfacb0` |
| `nesturbator-0.1.22-libretro-macos-arm64.zip` | `7316145ffd10eaf9e75adb86ce3dfc6ec44ec224f7e00c10b874fa3639c979a1` |
| `nesturbator-0.1.22-libretro-macos-x64.zip` | `ecf2f85d85921ca9d796763744fb2f210e7587602e90e6481966f0cf91387c7c` |
| `nesturbator-0.1.22-libretro-windows-arm64.zip` | `a3a568f1f5de19e104335bab9ee79809f034336306ded7fe815aeffed743f163` |
| `nesturbator-0.1.22-libretro-windows-x64.zip` | `8ab2111c00c16b4a8b82528b9c11ca48c679052e71e69c0d81617b9bdb3a4f94` |
| `nesturbator-0.1.22-runner-linux-arm64.zip` | `3b651828e12b88720ae2c055e757d7116c5f138c7bf141196a5591382abd252b` |
| `nesturbator-0.1.22-runner-linux-x64.zip` | `ce77826a33da454a77a3e6b3e18decf621b6ae4ce6745858b4fda6ba6a0d8bc2` |
| `nesturbator-0.1.22-runner-macos-arm64.zip` | `9a7c63b5f4e44b6937c85f8dd71e950edab7e9f71b6efa798e0cac1958c93df5` |
| `nesturbator-0.1.22-runner-macos-x64.zip` | `65fc3cd67ca64aa471bb4b4ddccc9e0364971140f2162d753c8824f17182050f` |
| `nesturbator-0.1.22-runner-windows-arm64.zip` | `803115edfd6996083952b69f5262ae31ae6cade0e77a2c4fc3ce3722eb0bfa01` |
| `nesturbator-0.1.22-runner-windows-x64.zip` | `5e89c0bf5a3a5c5f91049ad79d75a236c08060a02b0a47756e9f8d69c27bb30a` |
| `SHA256SUMS` | `e46dd346174ef44d03c783b156a0bbba630007081f8327a011f937cd908c2316` |
| `provider-ntsc-release.json` | `fd999f5d9ab71a38eb2363f511e5ba61797a41e82bc26608724f605dae14b0bd` |

`SHA256SUMS` covers exactly the 18 archives with no duplicate or missing
entry. Every published API digest and every downloaded byte matched the
workflow-derived expectation; the `SHA256SUMS` digest is the reconstruction
from the 18 workflow artifact digests in the publish job's `sha256sum -- *.zip`
order, and the receipt digest is the workflow's attested subject digest.

## Provider receipt identities

| Field | Value |
|---|---|
| `receipt_kind` / `schema_version` | `provider-release-asset` / 3 |
| Compatibility | ABI 1, behaviour revision 17, state format 7 |
| Scenario | DABG; source commit `5ecc60b6af3f726851bfeb1c2555388c5953e0c0`; ROM SHA-256 `eca79b9d0b546e96c1bc73099e239539fb9c7773ff10a431bb3a9cd6763208ca` |
| `linked_ci.exact_candidate` | run `48458792916`, head `c74e161`, tested merge `e59a2a42` (`refs/pull/94/merge`), 17 jobs |
| `linked_ci.main` | run `48460667430`, head `1a9d7079`, 17 jobs |
| `linked_ci.release_pr` | run `48460713250`, head `11dfe36`, tested merge `f7df5f4c` (`refs/pull/95/merge`), 17 jobs |
| `linked_ci.release_source` | run `48465471315`, head `bc93e10`, 17 jobs |
| `checksums.sha256sums_sha256` | `e46dd346174ef44d03c783b156a0bbba630007081f8327a011f937cd908c2316` |
| Distribution | `receipt_delivery=release-asset`, `rom_in_component_archives=false` |

The receipt independently confirms the candidate, main, release-PR and
release-source identities recorded in this plan.

## Verification

The plan's exact Task 2 check, run against
`build/phase33-evidence/release-expected.json` (built from the Release run's
`archives-*` artifacts, the reconstructed `SHA256SUMS` and the workflow's
attested receipt digest), printed:

```
release sources and exact published deliverables verified
```

It confirmed the release-PR, main and release runs and their complete
required-job inventories, that the tag resolves to `bc93e10`, that the release
is published, non-draft, non-prerelease and immutable, that all 20 asset names,
published digests and downloaded bytes match the workflow-derived hashes, and
that the 18-entry `SHA256SUMS` mapping and the receipt attestation verify.

**Evidence correction (2026-12-10).** The plan's verification script compared
every non-release-PR stage against `release_sha`, so its `main` ledger entry
could bind the release-source run twice and still pass. The scratch ledger now
records the real resulting-main run `48460667430` (head `1a9d7079`, 16
successful required jobs) with its own `main_sha`, and a corrected check
verified the release PR, main and release stages each against their own source
before re-verifying all 20 assets. The provider receipt already bound the
correct main run, and no published artifact changed. This is an evidence-script
defect, not a release defect; the same self-proving-oracle lesson is recorded in
the cross-project advice section of `.planning/preparation/EMULATOR-LESSONS.md`.

## Timings

Actual release-source and publication timings are in
[`33-CI-TIMINGS.md`](33-CI-TIMINGS.md). The release run wall was 1,680 s;
`publish` took 124 s. No CI timing change is made.

## Triage and cleanliness

- PR #64 (`feat(package): qualify NTSC provider package`) and PR #78
  (dependabot action bump) are unrelated and preserved open.
- The publication clone under `/tmp` and the downloaded verification assets
  under `build/phase33-evidence/release-download` are task-owned scratch and are
  removed after verification.

## Limitations

- AccuracyCoin results are conformance evidence, not physical-hardware proof.
- No LibFuturo package refresh, installed-consumer validation, hardware or
  title acceptance is claimed; those remain downstream-owned.
- The local no-FP `abi.undefined_symbols` failure is the documented Apple
  stack-protector limitation; hosted Linux passed the same test.
