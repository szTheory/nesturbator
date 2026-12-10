# Phase 33 release

**Result: no release was attempted. The release path stopped before merge at
the required hosted candidate gate.**

The exact candidate `9c5c0b9` (PR #94, CI run `48431868701` attempt 1) failed
the required PR-only `perf` gate with a uniform +5.60% to +6.03%
instructions-per-frame regression, so `CI required` failed. Under the
milestone-release authority the phase PR is merged only when its required CI is
green; that condition was not met.

- The candidate was not merged; the resulting-main CI, release PR, release
  source and publication stages were not reached.
- No version was chosen, no tag was created, no draft or published release was
  modified and no historical release record was changed.
- `release_pr:` and `release_source_run:` are intentionally unset because no
  release PR or release-source run exists for this candidate.
- The diagnosis, run identities, timings and the decision needed are recorded
  in [`33-HOSTED.md`](33-HOSTED.md) and [`33-CI-TIMINGS.md`](33-CI-TIMINGS.md).

After a corrected candidate passes the required hosted gates, this file will
record the release PR number, release-source run ID, tag, release commit, all
archive digests, `SHA256SUMS`, attestations and the provider receipt's linked
candidate/main/release identities, following the Phase 32 release-verification
pattern.
