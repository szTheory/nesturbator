# Phase 31 provider release and receipt reconciliation

**Checked:** 2026-12-07
**Scope:** Read-only verification of the already published Nesturbator provider release.
**Result:** The publisher-side handoff is available in immutable v0.1.20. The later receipt candidate's retained local full-workflow provenance is not established, so DELIVERY-01 remains partial for milestone closeout. No LibFuturo files, fixture bytes, package source, release assets, or prior terminal runs were changed.

## Release and asset identity

| Item | Verified identity |
|---|---|
| Earlier release | v0.1.15 is public and immutable at `9bc313fcf4e128fb1655ec2d68759f0f33a82734`; its assets contain the 18 platform archives and `SHA256SUMS`, but no `provider-ntsc-release.json`. It was not altered or backfilled. |
| Current release | v0.1.20 is published, non-draft and immutable at source `939bfbed1c72586fa101959794b60039f31754e8`; GitHub release ID `471806882`, published `2026-12-07T04:31:48Z`. |
| Asset set | 20 public assets: 18 library/runner/libretro archives, `SHA256SUMS`, and the provider receipt. The receipt lists the other 19 assets; it cannot contain its own digest without a self-reference. |
| Receipt asset | `provider-ntsc-release.json`, asset ID `843875940`, size 77,596 bytes, SHA-256 `1cc746f36378156af9a089072b8bf90c4846c04b8f77ac19dea926f0bedd8a66`. |
| LibFuturo macOS arm64 package | `nesturbator-0.1.20-library-macos-arm64.zip`, asset ID `843871141`, size 126,686 bytes, SHA-256 `a9d148778738d3946b03d9bfbfa3942ec456df709e4ce5c0607d87216994194f`. |

The live GitHub API asset list matched all 19 receipt-listed assets by asset
ID, name, size and SHA-256. The receipt's checksum entries matched all 18
archive SHA-256 values. The downloaded macOS arm64 library archive matched the
GitHub digest; its packaged provider profile, both guides, DABG license and
third-party notices each matched the corresponding digest in the receipt. The
packaged public header identifies version 0.1.20. No ROM or other protected
fixture bytes were downloaded or committed.

The exact receipt and package download hashes were independently checked in
the task-specific temporary directory: receipt
`1cc746f36378156af9a089072b8bf90c4846c04b8f77ac19dea926f0bedd8a66` and
macOS arm64 library archive
`a9d148778738d3946b03d9bfbfa3942ec456df709e4ce5c0607d87216994194f`. The
baseline manifest for the workstream records has SHA-256
`289b34810ade39231fa6fa2690bc4969cc04872081c23eaf289e876e6498c901`; all
listed baseline copies verify, and the three historical plan bodies are
byte-identical after the permitted superseded frontmatter. Existing trailing
spaces on inherited REQUIREMENTS.md lines 3–5 are present in the baseline and
were preserved unchanged.

## Receipt shape, provider inputs and scenario

The release asset is schema version 3 with `receipt_kind` set to
`provider-release-asset`. It binds tag `v0.1.20`, source commit
`939bfbed1c72586fa101959794b60039f31754e8`, the release PR and candidate
identities, package/manifest digests, profile and guide digests, and the
provider-only scope. The exact downloaded receipt is available at
[`provider-ntsc-release.json`](https://github.com/szTheory/nesturbator/releases/download/v0.1.20/provider-ntsc-release.json).

Provider configuration is profile SHA-256
`042d515fb42071339e01a5de977f7fc1e7b50895710ee9ba957562d47a0c762a`, provider
guide SHA-256 `95ac6dd7a629dd2e7655a3d98da6be189095b2b3d06d437d6e09948beebbd8e7`,
and gameplay guide SHA-256
`048cfb776de36383ad56b89296db75fc62c9cc926aa33791f5b9bee50996f3fc`. These
values were also recomputed directly from the published library ZIP.

The admitted scenario is DABG, source commit
`5ecc60b6af3f726851bfeb1c2555388c5953e0c0`, ROM identity
`eca79b9d0b546e96c1bc73099e239539fb9c7773ff10a431bb3a9cd6763208ca`, under
the Zlib license. The receipt binds the license text, manifest entry and
third-party notice digests. Permitted uses are any-purpose, commercial use,
alteration and redistribution, subject to preserving origin/authorship,
marking altered source, retaining the unmodified source notice, and carrying
the notice with downstream ROM distribution. The release package contains the
verbatim license and third-party notices.

The receipt records the bounded positive predicates: source-mapped game state,
right-input-caused progress, visible native-pixel response and non-silent
gameplay PCM. It also binds the input recipe, the no-input/refused-load
continuation control and the registered `install.gameplay`, `provider.profile`
and `provider.receipt.controls` checks. The packaged `.info` states MMC2 only
as NES 2.0 mapper 9/submapper 0 with the profile's 128 KiB PRG/CHR ROM and
trainer/RAM/four-screen limits. The source-bound metadata controls cover both
omission and unsupported broadening.

## CI and release identities

The receipt's `linked_ci` carries real GitHub run IDs and attempt numbers:

| Receipt role | PR/source | Run / attempt | Result |
|---|---|---:|---|
| `exact_candidate` | PR #79, head `5a1c028958d04bb4813a0ca0e32ddbe5b4e54f0c`, merge `4b27ada709cd63da157dbd84679462d75c284aa1` | `47706078755` / 1 | CI completed successfully. |
| `main` | resulting main `4b27ada709cd63da157dbd84679462d75c284aa1` | `47718850181` / 1 | CI completed successfully. |
| `release_pr` | PR #88, head `602892c9e19989cb8516898d8342a12d1742ed83`, tested merge `44e384f2e57a1f28b1bb6855dfd42bf99aa95770` | `47746577390` / 1 | CI completed successfully. |
| `release_source` | v0.1.20 source `939bfbed1c72586fa101959794b60039f31754e8` | `47748491756` / 1 | The receipt captured this same Release workflow as in progress while it generated the receipt. Live GitHub state is completed successfully; all listed required jobs passed, with only policy-allowed `ci / perf` skipped. |

PR #87 (`fix(provider): add verification receipt metadata`) is also an
ancestor of v0.1.20 and its CI required and PR-title checks passed on head
`e2fef1550f04898bfdcb03a9ed2d1cf0060c7edb` (runs `47745459760` and
`47745459648`, attempt 1). It supplements the release verification changes;
it is not a `linked_ci` member in the release receipt. The receipt does not
have a separate top-level `attempt` object. No such object or manual overlay
approval is claimed.

The publisher-side release workflow checks, archives, attestations and upload
completed successfully. The same-source live Release run confirms the
`release_source` run/attempt link ended green. The release receipt is a
publisher artifact and does not claim that LibFuturo has installed the package
or passed its NES-host, gameplay or Playstead acceptance.

## Requirement evidence matrix

| Requirement | Status | Evidence |
|---|---|---|
| PROVIDER-01 | Pass | Exact v0.1.20 release and source identity; packaged provider profile and guide digests above; library archive downloaded and hash-verified. |
| PROVIDER-02 | Pass | Receipt-bound DABG source/ROM, license and notice identities, permitted-use/restriction terms, and positive/control scenario predicates above; package includes notices. |
| PROVIDER-03 | Pass | v0.1.20 libretro package archive is release-verified; source `.info` has the bounded MMC2 clause; `info_claims.cmake` covers MMC2 omission and unsupported broadening; exact source CI/release checks passed. |
| DELIVERY-01 | Partial — owner decision needed | Candidate PR #79, resulting-main, PR #87 verification metadata, Release PR #88 and tagged v0.1.20 source identities/checks all passed. Retained local full-workflow records bind PR #77 candidate `5a0fea61da895aa19c6de6cc3da772aba531671c` and earlier PR #75 candidate `cf70498ec7766ee5ccbf1523b269bf5597b70b61`; neither is the later receipt candidate PR #79 head `5a1c028958d04bb4813a0ca0e32ddbe5b4e54f0c`. No retained local full-workflow record for PR #79 was found. All public release archives have verified identities. See [31-VERIFICATION.md](31-VERIFICATION.md#remaining-decision). |
| RECEIPT-01 | Pass under D-30 | Immutable v0.1.20 carries the generated receipt asset; its 19 asset records, 18 archive checksums, profile/guides, DABG rights/notices and `linked_ci` identities match the live release and successful workflow records. This is the owner-requested normal release-asset route. It does not claim a separate post-publication invocation, top-level receipt attempt object or manual-overlay approval. |
| BOUNDARY-01 | Pass | Receipt/release scope is Nesturbator provider evidence. LibFuturo installed-consumer, NES-host, gameplay and Playstead acceptance remain downstream-owned; no broader mapper/hardware claim is made. |

## CI timing and cost review

Required tagged-release CI passed. On Release run `47748491756`, the longest
jobs were Windows x64 build at 571 seconds, macOS x64 build at 540 seconds,
macOS session-controls at 457 seconds, and Windows arm64 build at 407 seconds.
The Windows and macOS x64 workflows spent 513 and 503 seconds in their full
`cmake --workflow --preset ci-msvc` / `ci-build` steps. macOS
`retroarch.session.controls` took 438 seconds inside its session-controls job.
The publish job took 108 seconds total; archive verification took 68 seconds
and receipt generation 14 seconds.

No safe coverage-preserving CI reduction was identified. The expensive time is
in the full platform workflows and required session controls, which provide
the release's acceptance evidence. Those jobs already run in parallel.
Increasing test concurrency is not a safe quick win given the optional
same-port Nightly failure described below. Do not remove a required lane,
campaign, archive verification or control to shorten this release path. The
separate Nightly run `47748491965` has a terminal same-port
`retroarch.session.controls` failure; it is outside required release CI and
must not be restarted. The available assertion does not establish the exact
failed predicate; any timing-harness explanation remains an inference, not a
verified root cause. Release CI passed the corresponding session check.

## Disposition

The old v0.1.15 reader/archive recovery and manual-overlay routes are superseded
for the current provider goal. Their plans, terminal outcomes, unused
allowances and D-11 approval boundary remain preserved as historical evidence.
There is no need to generate a second v0.1.20 receipt or publish another
product version for this planning closeout. No LibFuturo checkout or source
copy is required: LibFuturo can pin the release package URL and SHA-256 above.

## Closeout decision (2026-12-07)

The owner accepted the recommended `override_closeout`: earlier source-bound
local provider qualification plus the exact successful hosted candidate,
resulting-main and release checks is sufficient to close v12 despite the
missing retained local full-workflow result for PR #79. DELIVERY-01 remains
partial, and the raw Phase 31 verification remains `human_needed`; this
decision does not claim a local workflow on PR #79 or change the evidence
record. The remaining consumer task is LibFuturo's update and qualification of
its v0.1.15 package pin against the v0.1.20 receipt-bearing release.
