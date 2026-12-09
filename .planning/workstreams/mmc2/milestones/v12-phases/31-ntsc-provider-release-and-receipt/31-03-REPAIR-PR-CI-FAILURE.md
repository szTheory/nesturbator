# Plan 31-03 repair PR CI outcome

Recorded 2026-11-20. This supersedes the earlier checkpoint that said the
repair candidate had not yet been pushed or qualified.

## Candidate and hosted run

- The final reader repair is commit
  `4f2734a39b768aa9b4cfc211d2a8a8324b2ec59c`, tree
  `92bb176edd20351c46c4ed45872a56e340946d38`. The isolated checkout is clean.
- The approved local `cmake --workflow --preset ci` passed all 702 tests with
  the full AccuracyCoin campaign enabled, and all three local package archives
  passed the archive checker. Its acceptance record is
  `build/phase31-reader-repair-01/local-acceptance.json`.
- Repair PR [#77](https://github.com/szTheory/nesturbator/pull/77) remains open
  at the exact approved head above, based on main
  `9bc313fcf4e128fb1655ec2d68759f0f33a82734`. Its title check and hygiene
  check passed. No auto-merge is configured; GitHub reports the PR blocked.
- The one approved repair PR-head CI run was
  [44805689334](https://github.com/szTheory/nesturbator/actions/runs/44805689334).
  At the end of the active 30-minute window, macOS Intel was still running, so
  that exact run was canceled at 20:01:57 UTC. GitHub later recorded the
  macOS Intel job as cancelled at 20:02:22 UTC, `CI required` as failed at
  20:02:31 UTC, and the overall run as cancelled at 20:02:32 UTC.

## Platform result and diagnosis

The retained macOS Intel log shows CTest test
`provider.receipt.controls` (#672) hit its registered 15-second limit and was
reported as `***Timeout 15.05 sec`. Its output reached the checksum lookup
controls marker, before the later hosted-control section. No assertion failure
was reported before timeout. The run therefore does not establish that this
test or the full CI suite passes on macOS Intel.

The same exact PR-head run passed this test on macOS ARM64 in 10.29 seconds and
Windows ARM64 in 13.28 seconds. These timings show that the test is close to
its 15-second limit on some hosted runners; the macOS Intel result is a timeout,
not evidence that its final controls passed. The test cap and all fixture
coverage remain unchanged.

Retained logs:

| Job | Result | Log | SHA-256 |
|---|---|---|---|
| macOS Intel `136529052993` | test timed out; job later canceled at the window deadline | `build/phase31-reader-repair-01/ci-44805689334-macos-intel-cancelled.log` | `1245ef77016754f5381a63b764573d02c8560df70ba07116e26bd74a93bea3be` |
| macOS ARM64 `136529053076` | passed; test took 10.29 seconds | `build/phase31-reader-repair-01/ci-44805689334-macos-arm64.log` | `57207c1c4e0634732c51c3d485dc00561a08e5c9d6a73d009894a22641ad5360` |
| Windows ARM64 `136529052912` | passed; test took 13.28 seconds | `build/phase31-reader-repair-01/ci-44805689334-windows-arm64.log` | `13be6c731888d2ff37e3481f7c4270224cf28628149709690de176ac349aae72` |

The original pre-merge release evidence and post-merge observation are
unchanged at SHA-256
`5bb9efee974853b770211a65e0cc9e08d9ebab6877103f2569250f7bb972e5aa` and
`d5bfec51a046088f3d52653eb5b749fa35a7deac0a1a0166a4899c6723ae2200`.

## Preserved stop and next scope

The reviewed addendum's single PR-head CI allowance is spent. Do not rerun the
same PR-head check, dispatch a replacement workflow, treat a new 30-minute
window as an extension, or merge PR #77 with failed required CI. No merge,
supplemental release reader, package download, receipt, or rights operation
started. Receipt and rights work retain their separate approval gate.

The next useful step is a new Phase 31 recovery discussion and reviewed plan
for reducing the `provider.receipt.controls` runtime while preserving the
15-second cap and all current controls. No implementation or CI retry is
authorized by this record. The user must approve the exact reviewed recovery
scope before those actions start.
