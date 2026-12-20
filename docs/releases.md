# Release archives and process

For agent-led CI/CD timing review and verification automation, apply the project
[verification policy](../.planning/VERIFICATION-POLICY.md), preserving all release
validation and publication gates.

This guide is maintained in the source repository. It is not included in the
downloaded ZIPs. For behavior tied to a particular release, read this guide
from the matching source tag or commit, for example
`https://github.com/szTheory/nesturbator/blob/<tag>/docs/releases.md`.

## Historical D-44 package handoff route

The D-44 route kept the historical AccuracyCoin identity
d4802809ff41 explicitly marked dirty. Its pinned 56-path historical input map
is separate from the current receipt-checker hashes; reconstructing that map
does not independently authenticate the historical dirty tree. No identity
here proves hardware behavior. The compatibility profile remains ABI 1,
behavior revision 9, state format 3 and ordinary-loader NTSC.

At that maintenance snapshot, local acceptance, the configured AccuracyCoin
campaign and publication were pending. Later source-bound outcomes are retained
in their dated phase records; that snapshot did not establish a release.
The source-bound one-shot instructions and their evidence rules are kept in
the D-44 workstream planning records, not in this consumer guide. The ignored
route driver is private to its prepared worktree and is neither shipped nor
available in a fresh checkout. Consumers should use the public CMake package
checks below and, when published, the package receipt.

## Historical D-42 package-only reset identity

The following D-42 material preserves its original route, base and commands.
Do not replay its one-shot commands for D-44.

This route starts from the approved NTSC source without emulator-source or
build-flag changes. The receipt enumerates the actual complete tracked input
set; it does not reuse an older path count or a capture identity. Its exclusive
route ledger permits one full local workflow, one exact-candidate required CI
and one resulting-main CI, stopping on an acceptance failure without retry.
The existing release-PR and reusable release-source gates remain required.
The ledger is an ignored local record, never a package asset. The profile is
ABI 1, behavior 9, state format 3 and ordinary-loader NTSC only. No capture,
APU optimization or additional regional capability is part of this release.

## Archive components

`cmake --workflow --preset ci` creates three ZIP archives for the configured
build target in `build/ci/packages/`. CPack installs one archive per component
with no enclosing top-level directory. Release targets use OS values `linux`,
`macos` and `windows`, and architecture values `x64` and `arm64`.

| Archive | Contents at the ZIP root |
|---|---|
| `nesturbator-VERSION-libretro-OS-ARCH.zip` | `cores/nesturbator_libretro.{so,dylib,dll}`, `info/nesturbator_libretro.info`, `LICENSE`, `THIRD-PARTY-NOTICES.md` |
| `nesturbator-VERSION-runner-OS-ARCH.zip` | `bin/nesturbator-run` (`.exe` on Windows), `LICENSE` |
| `nesturbator-VERSION-library-OS-ARCH.zip` | `include/nesturbator.h`, the static library and relocatable package files under `lib/`, `docs/provider-ntsc.md`, `docs/nrom-gameplay.md`, `docs/provider-ntsc.json`, `docs/licenses/DABG-ZLIB-LICENSE.txt`, `LICENSE`, `THIRD-PARTY-NOTICES.md` |

The install components and archive names are defined in
[`cmake/packaging.cmake`](../cmake/packaging.cmake). The source build writes
the current build-machine archives; it does not establish that all six release
targets have been built or run on their target hosts.

Run the archive inventory check against a completed source build:

```sh
cmake -DDIR=build/ci -P tests/cmake/check_archives.cmake
```

The checker requires exactly the three current-version archives, expected
component directories and exact component contents. It validates raw ZIP
member names before CMake's line-oriented listing, rejecting unsupported ZIP
layouts, semicolons, ASCII control characters and duplicate names. Each
required pattern must match exactly once; raw names must agree with the
listed names, so Unicode path aliases cannot substitute for an allowed name.
The packaged libretro metadata must match the source metadata and its checked
support claim. Existing negative controls also exercise archive metadata and
inventory rejection. The library archive carries the provider and gameplay
guides, machine profile, third-party notice and matching unmodified DABG license
at the paths shown above. The archive omits the ROM bytes.

Unzip the libretro archive into RetroArch's data directory to place its core
and information file in `cores` and `info`. The player-facing installation
instructions, including the marked Apple Silicon command, remain in the
[README](../README.md).

## Apple Silicon install-line check

The README install block sets the version immediately before the download
pipeline. Keeping one version on its own marked line lets Release Please update
the tag and archive filename through the configured README marker. The guide
does not repeat a current release version.

The macOS-only build-tree check uses the exact README extraction operands
against the archive produced by the configured build:

```sh
cmake -DREADME=README.md -DPACKAGES=build/ci/packages -DOUT=build/ci/install-line -P tests/cmake/check_install_line.cmake
```

It pipes the source-built ZIP into macOS tar using the README's flags,
destination and member list, and requires exactly
`cores/nesturbator_libretro.dylib` and
`info/nesturbator_libretro.info`. It also checks that the version line matches
`version.txt` and that both the release tag and archive filename come from
the version variable. This check does not fetch a published release. It runs
on macOS, including the macOS arm64 CI leg.

The cross-platform `release.one_version_per_line` test checks every marked
Release Please file, naming any line that contains more than one version.
Its independent fixture verifies detection of a two-version marked line.

## Identifying a loaded build

The displayed core name and semantic version are useful for an initial check,
but they do not identify the exact source or binary. Establish the module path
used by the active launch and hash that module. When the current frontend log
records the loaded path, retain that line with the host version and launch
route. RetroArch's current CLI guide also shows explicit selection with
`retroarch -L <core-path> <content>`; a launcher such as ES-DE may choose a
different configured path. If neither the active command nor its log shows
which module was loaded, report the exact build as unknown. See Libretro's
[Starting a Game](https://docs.libretro.com/guides/starting-a-game/),
[CLI](https://docs.libretro.com/guides/cli-intro/) and
[logging](https://docs.libretro.com/guides/generating-retroarch-logs/) guides.

Keep these three identities separate:

| Build source | Identity evidence |
|---|---|
| Published release | Release tag, exact archive name, archive SHA-256 from that release's `SHA256SUMS`, and GitHub artifact attestation. Extract the module from that verified archive and compare its SHA-256 with the loaded module. |
| CI development artifact | GitHub Actions workflow run, source commit, artifact name and downloaded module digest. A CI artifact is not a published release and does not inherit its tag or release provenance. |
| Pinned local build | Exact source commit, CMake configuration/compiler and built module digest. A local version string alone does not bind the binary to a commit. |

For a published ZIP, compare its digest with the matching `SHA256SUMS` entry
and verify its attestation before treating it as a release artifact:

```sh
gh attestation verify FILE --repo szTheory/nesturbator
```

The attestation covers the archive; its checksum does not directly hash the
extracted module. Hash both the loaded module and the corresponding
`cores/nesturbator_libretro` member extracted from the same archive. Use
`shasum -a 256` on macOS, `sha256sum` on Linux, or
`Get-FileHash -Algorithm SHA256` in PowerShell. The names in RetroArch's core
list and `.info` file are not substitutes for this path-and-digest comparison.

For a CI artifact, retain the run page and source commit, then compare the
loaded module against the module from that exact downloaded artifact. For a
local build, record `git rev-parse HEAD`, the selected build configuration and
the digest of the module you actually load. If the exact path, bytes or source
identity cannot be tied together, leave the result unknown rather than
attributing current-checkout capabilities to it.

On macOS, Gatekeeper may restrict downloaded, quarantined plug-ins. Apple
documents that applications on macOS 10.15 and later can load quarantined
plug-ins only when they are notarized, or after the user explicitly approves
them. Verify the archive source and digest before acting on a system warning;
this repository guide makes no signing or notarization claim for a particular
binary. See Apple's [notarization guidance](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution).

The release list and each release's archive assets are maintained on the
[public GitHub releases page](https://github.com/szTheory/nesturbator/releases).
Current availability is time-dependent; do not reuse an earlier lookup as a
current release observation.

## Finding the NTSC provider contract and receipt

Use the same release tag for the downloaded library archive and the source
checkout. The installed header's `NESTURBATOR_VERSION_MAJOR`,
`NESTURBATOR_VERSION_MINOR` and `NESTURBATOR_VERSION_PATCH` macros, and the
`Version` field in `lib/pkgconfig/nesturbator.pc`, identify the package version.
Confirm that version against the published Release Please tag and release
metadata; do not infer an archive version from the current `main` branch.

The library archive contains `docs/provider-ntsc.md`, `docs/nrom-gameplay.md`
and `docs/provider-ntsc.json`. It also carries `THIRD-PARTY-NOTICES.md` at its
root and the unchanged DABG license at
`docs/licenses/DABG-ZLIB-LICENSE.txt`. The source manifest and original license
remain under `tests/roms/` in the matching tag. Verify the archive checksums
and attestations as described above before using these files as release
evidence.

The publisher receipt is the `provider-ntsc-release.json` asset attached to
the exact GitHub release. The workflow generates and attests it while the
release is still a draft, then uploads it before publication makes the release
immutable. The receipt binds the tag and source commit to the release's 18
package assets and `SHA256SUMS`, including their GitHub asset IDs, sizes and
SHA-256 digests. It also binds the profile and guides, DABG scenario and pinned
source/ROM identity, Zlib rights and notice digests, plus complete passing CI
records for the exact profile candidate PR, its resulting-main commit, the
Release Please PR and the release-source run. Candidate and Release Please
records retain the actual `refs/remotes/pull/<number>/merge` checkout SHA, CI
run attempt, job IDs and job timings; the successful attempt and its jobs must
complete before the PR merge. The Release Please record also binds the exact
version-bump PR head and merge commit. The release-source record retains the
real Release attempt and its passing platform-build and `CI required` job IDs.
The workflow verifies all 20 uploaded draft asset names and digests before it
makes the release immutable. The receipt does not contain its own digest;
obtain and pin that digest from the release asset metadata. LibFuturo
installed-consumer, NES-host, gameplay and Playstead acceptance remain
downstream-owned.

## Version markers and release policy

Release Please updates the version numbers in the public header, the
libretro information file, and the README. The README's inline marker is
owned by `release-please-config.json`; keep its `extra-files` entry because
the Apple Silicon install command derives its tag and archive filename from
that version. Do not add a second current-version literal to this guide.

The three public-header version macros are inside a narrow
`clang-format off/on` region so a numeric change such as patch 9 to 10 does
not move their inline `x-release-please-*` markers. `release.version_format`
checks the guard, markers and numeric-only mutations in CI;
`hygiene.release_version_format` formats full mutated headers with
clang-format 18. `release.one_version_per_line` scans every path configured
in `release-please-config.json`: Release Please updates only the first version
on each marked line. Its independent fixture confirms that two versions on a
marked line are rejected. The one-time `release-as` setting must also be
removed after it is used, or future release requests can reuse the pinned
version; `release.no_release_as` checks this.

Release Please reads Conventional Commit titles on `main`, opens or updates a
release pull request and auto-merges it after the required CI check passes.
The version is derived from commit titles: before 1.0, a `feat:` raises the
patch number. The pinned configuration uses the simple release type,
`bump-minor-pre-major` and `bump-patch-for-minor-pre-major`, a draft release
and immediate tag creation. Its nonbehavioral policy keeps ordinary
`docs`/`chore` commits from opening release pull requests while preserving
behavior-changing and breaking commits. `release.nonbehavioral_policy`
checks that policy and the exact CI/publish gate conditions.

The release workflow runs on a push to protected `main`. A GitHub App token
is minted only after that push and is limited to Release Please and release
pull-request auto-merge. Manually selected refs and extra private-key token
consumers fail `release.credentials_policy`. After the release pull request
merges, the workflow runs a `preflight` that requires the tag format, the
pushed commit, `main` ancestry, `version.txt` and exactly one draft release,
then the full CI workflow on the exact release commit. Publishing depends on
that CI result. A final `Release required` job fails the run unless every job
succeeded, or the only skips are `ci` and `publish` on a push that created no
release. An interrupted publication is finished by the separate `Release
recovery` entry below.

## Finishing an interrupted release

Use `Release recovery` when the original `Release` run failed after its draft
already held the exact 18 archives, `SHA256SUMS` and the attested
`provider-ntsc-release.json`. The dispatch ref must be the release tag:

```sh
gh workflow run release-recovery.yml --ref vX.Y.Z -f tag=vX.Y.Z -f rehearse=true
gh workflow run release-recovery.yml --ref vX.Y.Z -f tag=vX.Y.Z -f rehearse=false
```

The first command is a rehearsal: it verifies the release and publishes
nothing. The second publishes only if every check passes. Recovery preflights
the tag, the checked-out commit, `main` ancestry, `version.txt` and the single
draft; verifies the exact 20-name inventory and the API digests; downloads the
assets; checks `SHA256SUMS`; binds the receipt's `.release.tag` and
`.release.source_commit`; verifies every archive's and the receipt's
attestation against the release commit; then publishes and verifies the
immutable 20-asset set. It uses only the repository token: it mints no App
token and never attests or regenerates the receipt.

Recovery cannot add a missing asset or receipt. A draft that lacks any of the
20 assets must be finished by re-running the failed jobs of the original
`Release` run, because the receipt is bound to that run's id, attempt, name,
path and `push` event. A tag whose commit predates this workflow cannot
dispatch it, so those drafts also use the original run.

## Release commit CI ownership

The generated `chore(main): release ...` merge push skips the redundant
ordinary `CI` workflow jobs before they allocate runners. Release invokes the
same reusable CI workflow on that exact commit, and GitHub exposes the caller
workflow name as `Release` while retaining the push event. The caller therefore
still runs the complete six-platform validation and produces its archive and
hash artifacts; its existing CI dependency and publication checks remain in
force. Release pull requests and ordinary CI events keep their validation.
Nightly continues to run on the main push, including the generated release
merge commit.

## Internal Phase 31 verification routes

Use these commands only from the isolated Phase 31 candidate checkout. SOURCE
must resolve to its Git repository root, and HEAD must descend from pinned
provider base bf9aacb3244ea40b2c2afb62651ef063c7452c1f. The checker resolves
the full base and HEAD with bounded Git reads before dispatch. phase31-local
rejects STAGE and every legacy reset variable, then invokes the existing local
acceptance producer:

    cmake "-DSOURCE_DIR=$SOURCE" \
      -DMODE=phase31-local \
      "-DBINARY_DIR=$SOURCE/build/ci" \
      "-DACCEPTANCE=$EVIDENCE/local-acceptance.json" \
      "-DACCEPTANCE_MARKDOWN=$EVIDENCE/local-acceptance.md" \
      "-DWORK=$EVIDENCE/local-work" \
      -P "$SOURCE/tests/cmake/provider_receipt.cmake"

Hosted candidate and resulting-main observations use separate STAGE values,
require the same pinned ancestry and require REQUIRE_TITLE_PROOF=ON. They
reuse the existing hosted evidence validator and do not start a workflow:

    cmake "-DSOURCE_DIR=$SOURCE" \
      -DMODE=phase31-hosted -DSTAGE=candidate -DREQUIRE_TITLE_PROOF=ON \
      "-DRELEASE_EVIDENCE=$EVIDENCE/release-evidence.json" \
      -P "$SOURCE/tests/cmake/provider_receipt.cmake"
    cmake "-DSOURCE_DIR=$SOURCE" \
      -DMODE=phase31-hosted -DSTAGE=main -DREQUIRE_TITLE_PROOF=ON \
      "-DRELEASE_EVIDENCE=$EVIDENCE/release-evidence.json" \
      -P "$SOURCE/tests/cmake/provider_receipt.cmake"

For the published release reader only, a completed `pull_request` CI run can
have a typed but empty `pull_requests` array after its PR has merged. The
fallback applies only to `MODE=hosted STAGE=release` with
`REQUIRE_TITLE_PROOF=ON`. The reader selects the exact run, loads its effective
job list, and confirms the run's attempt and head did not change while reading
those jobs. It checks the exact commit's associated PR list at
`commits/{head_sha}/pulls` and matches one complete, unique entry against the
current merged PR detail, the recorded implementation-main base, the tested
head and merge, and the retained at-merge title digest. The run's `created_at`
must be a valid UTC timestamp strictly before that PR's `merged_at`. Lists
that may be truncated, malformed entries, duplicate matches, or any identity
or title drift stop evidence writing. The reader stores the commit-associated
list and merged PR detail as separate, byte-bound
`linked_ci.release_pr_linkage` inputs to the resulting evidence record; it does
not insert a guessed PR number into the workflow-run response. Candidate CI
still requires its direct PR association, and push-stage run selection is
unchanged.

After publication, use the established MODE=hosted STAGE=release reader for
the tagged source, release PR, archives and attestations. That route remains
separate from the Phase 31 candidate/main modes. Historical hosted commands
below remain tied to their original reset rules.

## PR title checks in the normal release path

Title evidence selects the unique newest run by GitHub's workflow-local
`run_number`, then matches its exact check suite, job and retained live-title
log. Repeated metadata events may leave several checks on one head, even in
the same second. A pending, failed or stale newest title run blocks the merge;
older green checks cannot substitute. Full source CI still rejects duplicate
exact-head runs.

The separate `PR title` workflow validates the live title on every open,
synchronize, reopen and edit event. Full CI remains tied to source events, so
editing a title does not start or cancel the CI run. `main` still
requires the title check.

Before the candidate PR and Release Please PR merge, the source observer binds
the live title digest to the exact PR head and the current required title
check. It finds the matching workflow by that check's suite ID and records the
successful workflow attempt, job, check run and raw job log. A cancelled
sibling workflow without the current required check does not supersede the
selected run; missing, multiple, pending or failed current checks block the
proof. After merge, hosted and published checks validate the saved proof and
its retained log. They do not replace the title that was recorded at merge if
someone edits closed-PR metadata later.

The new normal published-package flow passes
`-DREQUIRE_TITLE_PROOF=ON` to both `MODE=published` and
`MODE=verify-published`. That opt-in requires candidate and release-PR title
proofs in hosted release evidence and in the published receipt. It preserves
the old receipt structure for historical evidence and legacy callers that do
not opt in. The title proof does not change emulator behavior, compatibility
metadata, archive contents or the source CI requirements.

## Historical D-42 hosted release evidence

The D-42 commands below preserve the prior route and its recorded base. They
are not commands for the current D-44 handoff.

The package qualification receipt checker can read current GitHub evidence
without starting a workflow. Run it against the clean source checkout with a
tracked release evidence record. The reset source must already be frozen and
its local stage passed. Before the first candidate push/PR trigger, reserve
`MODE=reset-admit STAGE=candidate`; before protected merge, reserve
`MODE=reset-admit STAGE=main`, with the same RESET_BASE/RESET_ROUTE and the
source-bound ACCEPTANCE and RELEASE_EVIDENCE paths. Admission records intent
before a remote trigger; the following hosted commands observe the completed
run and finalize that intent. They do not launch or retry CI:

```sh
cmake -DSOURCE_DIR=. -DMODE=hosted -DSTAGE=candidate \
  -DRESET_BASE=b25146c6efaac41c58f60555f59f0fe79a90ca68 \
  -DRESET_ROUTE=build/phase28-d42/route.json \
  -DRELEASE_EVIDENCE=.planning/workstreams/libfuturo-nes-gameplay-handoff/phases/28-qualified-nes-gameplay-package/28-RESET-RELEASE-EVIDENCE.json \
  -P tests/cmake/provider_receipt.cmake
cmake -DSOURCE_DIR=. -DMODE=hosted -DSTAGE=main \
  -DRESET_BASE=b25146c6efaac41c58f60555f59f0fe79a90ca68 \
  -DRESET_ROUTE=build/phase28-d42/route.json \
  -DRELEASE_EVIDENCE=.planning/workstreams/libfuturo-nes-gameplay-handoff/phases/28-qualified-nes-gameplay-package/28-RESET-RELEASE-EVIDENCE.json \
  -P tests/cmake/provider_receipt.cmake
cmake -DSOURCE_DIR=. -DMODE=hosted -DSTAGE=release \
  -DRELEASE_EVIDENCE=.planning/workstreams/libfuturo-nes-gameplay-handoff/phases/28-qualified-nes-gameplay-package/28-RESET-RELEASE-EVIDENCE.json \
  -P tests/cmake/provider_receipt.cmake
```

The stages check the active main ruleset, exact PR heads, current test merges,
workflow identity, event, PR association, completed job results and required
rollup. Candidate and release PR test merges are recorded separately from their
PR heads and final merge commits. Resulting implementation-main CI belongs to
the candidate PR's squash merge. The Release/push caller owns full CI on its
own release-source commit; its successful reusable `ci / CI required` job and
real platform jobs are required evidence. Skipped ordinary CI jobs on a
generated release push cannot stand in for either main or release-source
execution.

The normal publisher uses `MODE=release-asset` from a checkout of the exact
Release Please tag. After the six-platform CI succeeds and the 18 package
archives plus sums are attached to the draft, it identifies the merged PR that
last changed the provider profile and reads that exact candidate run plus its
resulting-main CI run. Those two runs are Linux only, so it requires their
complete passing Linux job sets, accepts the macOS and Windows jobs as skipped,
and never treats them as proof for those platforms; every macOS and Windows job
must have passed in the Release run itself. It
records the observed candidate checkout from the CI job log. The publisher then
reads the live Release run and release asset records, checks package bytes
against the draft asset IDs and checksums, validates the profile, DABG fixture
provenance and required notices, and writes only
`dist/provider-ntsc-release.json`. The preceding release step
verifies each archive attestation; the workflow separately attests and uploads
the receipt before making the release public. The final API check requires the
exact 20 assets, their GitHub digests and an immutable release. It never writes
a receipt into the tag or a component archive. Schema-2 `MODE=published` source
overlays are retained only for historical phase evidence and are not the
delivery path for future releases.

The offline `hygiene.ci_release_push_policy` and its `.selftest` verify this
workflow routing, the Release publication gates, and the Nightly trigger;
`hygiene.release_workflow_policy` and its `.selftest` verify the preflight,
the fail-closed rollup and the secret-free recovery entry. They establish the
checked source configuration only; hosted execution and published assets
require their own GitHub run evidence.

The publish job downloads the six-platform build artifacts and requires the
exact 18 archives: library, runner and libretro components for Linux, macOS
and Windows on x64 and arm64. It writes `SHA256SUMS` in `sha256sum -a 256`
format, attests the checksums, uploads those 19 files to the draft and verifies
each archive's attestation before generating the receipt. It also flips a byte
in a copy and requires that copy's attestation verification to fail. The
receipt gets a separate build-provenance attestation and is uploaded as the
20th release asset. Only after these checks does the job publish the release;
the final API check verifies the tag, all asset names and digests, and release
immutability. `release.nonbehavioral_policy` checks that only the gated
publish job can make the release public.

To verify a downloaded release asset against the repository's attestation:

```sh
gh attestation verify FILE --repo szTheory/nesturbator
```

## Historical source-overlay receipt path

The following D-42 and D-44 commands are retained as historical evidence.
Future releases use the `MODE=release-asset` flow above; do not run the
post-publication overlay path for a new release.

The provider profile stays candidate-only until the normal shipping step checks
the exact public release. Run the receipt driver from a clean checkout at the
commit resolved by the observed Release Please tag, with the accepted candidate
identity available in that checkout:

```sh
cmake -DSOURCE_DIR=. -DMODE=published \
  -DACCEPTANCE=.planning/workstreams/libfuturo-nes-gameplay-handoff/phases/28-qualified-nes-gameplay-package/28-RESET-IDENTITY.json \
  -DTAG=ACTUAL_RELEASE_PLEASE_TAG \
  -DWORK=build/phase28-published \
  -P tests/cmake/provider_receipt.cmake
```

Replace `ACTUAL_RELEASE_PLEASE_TAG` with the tag returned by Release Please.
The driver resolves that tag to a commit and requires `SOURCE_DIR` to be a
clean checkout at the same commit. It uses bounded, noninteractive, read-only
`gh` calls to inspect the non-draft release, download its assets, and run
`gh attestation verify FILE --repo szTheory/nesturbator --source-digest
EXACT_SOURCE_SHA --format json` on each archive. It checks that the release
contains exactly the 18 component/target ZIPs and `SHA256SUMS`, compares each
downloaded archive's bytes with its unique checksum line, and records each
verified attestation's source and subject digest. The existing archive checker
then verifies the contents and libretro metadata for each of the six OS and
architecture groups.

Historical source-overlay receipts use schema version 2. Their `scenario` object binds the
DABG source URL and commit to the ROM digest. Its `rights` object records SPDX
`Zlib`, the pinned commit's `LICENSE.txt` URL and source commit, the exact
license text digest, permitted uses, restrictions, and the required standalone
notice path and digest. The `distribution` object states that the ROM is absent
from component archives and that the receipt is delivered as a source-evidence
overlay. The required notice digest must equal the license text digest, and the
published and verify-published paths retrieve the pinned upstream text (60
seconds, no retry), compare its bytes with the tracked notice, and verify the
digest before they accept or write the receipt. A failed fetch or byte mismatch
blocks both paths.

Before local acceptance, the pinned upstream text can be compared with the
tracked source copy using a single bounded retrieval (60 seconds, no retry):

```sh
cmake -DSOURCE_DIR=. -DMODE=rights -DWORK=build/phase28-rights-verify -P tests/cmake/provider_receipt.cmake
```

This read-only check also verifies the manifest row, profile, gameplay guide,
and `THIRD-PARTY-NOTICES.md` identity and license terms. The source distribution
contains the exact DABG Zlib notice at
[`tests/roms/licenses/DABG-ZLIB-LICENSE.txt`](../tests/roms/licenses/DABG-ZLIB-LICENSE.txt).
The notice permits use for any purpose, including commercial use, alteration,
and redistribution; users must preserve origin and authorship, mark altered
source, and retain the unmodified notice in source distributions. Any downstream
distribution that includes the ROM must carry the same notice. This repository
does not modify downstream distributions.

The historical D-42 component archive allowlists omit both
`tests/roms/dabg.nes` and the standalone DABG notice; the notice index in the
libretro archive does not place the ROM or standalone notice there. That
historical release asset inventory omitted `docs/provider-ntsc-release.json`,
which was then a post-publication source overlay. The current release-asset
receipt keeps the ROM out of component archives and is attached separately as
the final immutable release asset.

On a matching native target, the gate extracts the published library, runner
and libretro packages. It runs the installed consumer from a moved prefix with
a fresh build and replays the DABG gameplay and refusal controls, checks the
installed header/runtime profile, runs the published runner's `--version` and
the bounded `--frames 110 --hash-frame 110 --hash-audio` probe against the permitted ROM, and records the libretro core-member hash.
Only a successful historical full run wrote `docs/provider-ntsc-release.json`.
The normal release-asset workflow now verifies archive attestations before
publication and attests the receipt separately. Build-tree archives, a draft
release, or an earlier published release cannot stand in for the next
release's receipt.

This is a one-time shipping/closeout check. Phase execution prepares the
contract and checker and records publication as pending; it does not publish or
claim a release. The receipt binds the release tag, source commit, version,
ABI, behavior revision, state format, all archive/checksum/attestation
identities, exact-candidate/main/release CI run URLs and heads, and the profile,
guide and ROM digests. Later commits that only record acceptance evidence do
not change which source produced the package.

The archive and checksum checks establish package contents and provenance;
they do not establish execution on every target host. The current README's
install route and the package checks answer separate questions.

Pull-request rules are in [CONTRIBUTING.md](../CONTRIBUTING.md); security
reports go through [SECURITY.md](../SECURITY.md).

## Separate control-fix qualification route

D-44 remains failed at its candidate CI gate; its successful local results are
bound to that earlier source. D-45 starts separately from that exact candidate
and permits only the two test-control fixes, minimum route bookkeeping and
necessary README/testing/release documentation before freezing. Its fixed
`d45-controls-v1` discriminator, base, branch, output and evidence paths cannot
reuse D-44's ledger or attempts. The historical AccuracyCoin binding remains
unchanged; a fresh complete provider manifest binds the new control bytes.

After reviewed prefreeze success, D-45 permits one freeze, one local full
qualification with its configured campaign, one exact-candidate required CI
and one resulting-main required CI, followed by successful normal release,
downloaded native-package and rights gates. Four local workers and the
1500-second workflow child, 1700-second observer and 1800-second outer limits
remained, as did all stricter test limits, including receipt controls at the
15 s cap then in force.
Any actual gate failure, interruption or timeout stops that route without
repair, retry, refreeze or another candidate. Local control success is neither
publication proof nor downstream LibFuturo host acceptance.

## Separate repaired-source qualification route

The D46 qualification route starts at the repaired observer source and uses
`d46-observer-v1` with its own exact base, branch, four-file metadata/documentation
delta and `build/phase28-d46` evidence. D44/D45 retain their original tuples and
terminal history. Registration, baseline, profile, scenario and public behavior
remain unchanged. The ignored local supervisor is not shipped.

Prefreeze used one bounded offline session, full campaign OFF, the existing
receipt control once under the 15 s cap then in force and disposable route
controls. A separate single source freeze/full local qualification includes its
fresh configured campaign. Exact candidate/main checks and normal new-head
release lineage precede actual published-byte/native/rights proof; no result is
claimed until those gates pass. Each actual failure, interruption or timeout
stops this route without retry or refreeze. Historical campaigns and ledgers
are never restarted. Local preparation establishes no hosted runtime margin or
consumer/host acceptance.

## D-51 fresh qualification status

D-51 gives the receipt optimization a new source-bound path after the prior
candidate CI failure. Its closed tuple is `d51-receipt-v1`, base
`4cf3d9483d36eaa0c4d50835c52e7c4f84078341`, branch
`phase/28-d51-receipt-validation`, route
`build/phase28-d51/route.json`, identity
`28-D51-IDENTITY.json`, acceptance narrative `28-D51-ACCEPTANCE.md`, and
release evidence `28-D51-RELEASE-EVIDENCE.json`. Only the receipt checker,
README, testing guide and release guide form its reviewed product delta.
Earlier D-44/D-45/D-46 identities and the D-50 failure remain separate history.

Implementation-time snapshot: D-51 had not yet passed a fresh qualification or
release gate when this source was prepared. Up to three focused receipt-control
runs were authorized before freeze, each under the 15 s cap then in force.
Later D-51 evidence records the fresh source route and its terminal
duplicate-run stop during release CI; it was not retried, and no D-51 release
was published. The dated phase acceptance and release evidence retain that
history. Local control success alone cannot qualify a release or LibFuturo
acceptance. D-52 is a separate normal workflow path and does not restart the
stopped D-51 route.

## Normal bounded verification and title rollout

Full CI runs on PR source events and main pushes; metadata edits use the
separate `PR title` workflow. Every former full-CI assertion remains except
that title validation now has its own required context. Keep `CI required`
and every other main protection rule. Add `PR title` from the Actions app only
after its actual matching check passes, and hold merges throughout rollout.
A draft repair PR can receive checks before becoming eligible to merge.

Before a candidate or Release Please merge, acquire fresh title evidence with
`MODE=title`, the real `PR_NUMBER` and a new build-path `OUT`. The parent also
checks the current PR head/base, required checks, reviews and squash eligibility
immediately before merging. Store the accepted title proof and raw job log;
a later edit to a closed PR cannot change the proof observed at merge.

The owner-approved normal path uses existing checked-in CMake local, hosted,
published and final-observation bodies. A local supervisor explicitly enters
local/candidate/main with `RESET_OBSERVE_CHILD=ON` and no reset tuple. The flag
alone is insufficient: the supervisor must replace dynamic premerge intent,
exact source/tree/input binding, owned snapshots, process-group cleanup, actual
exits and finite attempt accounting. That local orchestration is not shipped
in the ZIPs and is not required by a library consumer.

This continuation permits three focused controls, two full local workflows,
and at most two expensive CI attempts at each candidate/main/release-PR/
release-source stage. One failed attempt must be diagnosed before a permitted
retry. An unchanged head reuses its admitted run ID at the next attempt; a
new corrected head needs fresh affected proof within the same counters.
Distinct full-CI runs for the same head remain ambiguous, independent of API
order. Preserve all preceding failures, source/job/artifact provenance and
immutable evidence copies; never fall back to an older green result.

Every workflow remains bounded to 30 minutes including queue time, with four
local jobs, a 1500-second local workflow child and the registered 30-second
receipt test. Keep all stricter observer, fixture, download, attestation and
native limits. Metadata observations may use their approved diagnosed retry
without replaying unchanged successful CI. Published native/rights proof and
the final observation each remain one attempt. The old D-51 and other stopped
routes are never restarted by this policy. Publication still follows the normal
protected Release Please path; no manual tag, version or asset substitutes.

Implementation-time snapshot: verification was pending when this change was
prepared. The dated phase records identify the actual tested source, published
version and outcome; this description alone establishes no qualification,
release or consumer acceptance.
