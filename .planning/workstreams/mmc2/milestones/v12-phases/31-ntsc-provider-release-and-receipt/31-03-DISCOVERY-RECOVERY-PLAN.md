# Phase 31 Plan 31-03 CTest discovery recovery

Status: Proposed; direct owner approval is required before the reconfiguration.
The original approved Plan 31-03 remains stopped at its CTest discovery gate.

## Objective

Align only the owned candidate clone's configured Python executable with the
retained same-host baseline, then make one fresh CTest discovery capture. This
resolves the observed command mismatch without changing source or weakening the
strict selection comparison.

## Evidence

The exact approved source commit is 4a678422a79a12f1402708278fccb2655e15cf89
(tree 67d4cec8d6cdb66019221f2b435db2e567ad6169). The earlier discovery guard
found 702 identical test names, no property differences after accounting for
the planned RUN_SERIAL property, and one command difference in
hygiene.push_format.controls.

The retained local candidate used NESTURBATOR_PYTHON=/usr/bin/python3
(Python 3.9.6). The fresh clone selected /opt/homebrew/bin/python3
(Python 3.14.4). CMake's tests/retroarch/CMakeLists.txt sets this executable
through find_program(NESTURBATOR_PYTHON ...), and the candidate CMakeCache
records that exact variable. The full comparison record and the two immutable
discovery captures are under build/phase31-receipt-controls-01.

## Exact scope and limits

1. Confirm the candidate clone is clean at the exact source commit and tree
   above, the original failed discovery capture still matches its recorded
   SHA-256, and the new CTest test set is still 702 entries.
2. Reconfigure only build/ci in the owned candidate clone with:
   cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON -DNESTURBATOR_PYTHON=/usr/bin/python3
3. Capture CTest discovery once with:
   ctest --test-dir build/ci --show-only=json-v1
4. Write the new stdout, stderr and command/timing record to fresh
   configure-python39 and discovery-python39 files in the existing evidence
   root. Preserve configure-discovery.json and discovery.stdout.log unchanged.
5. Compare against the retained baseline, normalizing only the old/new source
   and build roots. Require 702 identical test names; identical commands,
   fixture closure and caps; and the sole property delta RUN_SERIAL TRUE on
   provider.receipt.controls. Verify the resulting Python cache value is
   /usr/bin/python3.

The configure and discovery commands share one 60-second limit. Do not run
CTest tests, builds, the full workflow, push, hosted CI, merge, release reader,
or artifact download as part of this recovery scope. If either command fails,
times out, or the strict comparison still finds a difference, preserve the
result and stop without another configure attempt.

If discovery passes, continue the already reviewed Plan 31-03 from its first
unspent focused checks and retain all original limits: one focused receipt
control with its 15-second CTest and 10-second child caps; one focused
AccuracyCoin fingerprint check; one full local workflow capped at 1500 seconds
with parallelism four; one normal push and one changed-head PR 77 CI attempt
within 1800 seconds; then only the plan's conditional protected merge,
resulting-main checks, supplemental reader and single artifact download. The
previous run 44805689334 and its elapsed 30-minute window remain terminal.
Receipt and rights work remain separately gated by Plan 31-04.

## Required result

Record the fresh interpreter, exact candidate identity, both command exits,
elapsed times, new discovery digest and strict comparison. Resume Plan 31-03
only if the guard passes. This plan authorizes only the one local configuration
correction and discovery capture plus continuation through the existing
unspent, directly approved Plan 31-03 scope. It creates no new test, retry,
hosted allowance, source edit or release authority.
