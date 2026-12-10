# Phase 33 bounded hot-path optimization (plan 33-06)

**Result: the bounded restructuring halved the instructions-per-frame
regression but did not reach the +1% gate. The measured floor is above the
budget, so the attempt stops and reports rather than accepting the regression
or changing behavior, tests, gates or identity.**

Decision R-33-02 authorizes exactly one bounded, behavior-preserving
restructuring of the inlined `nesturbator__ppu_run_until` hot path. This file
records the before/after measurement, the exact changes, the instruction
attribution and the stop decision.

## Measurement method

The hosted `perf` job measures instructions per frame with Cachegrind:

```
Ir/frame = (Ir(360) - Ir(60)) / 300
FAIL when (d_head - d_base) * 100 > d_base
```

The hosted attribution in `build/phase33-evidence/perf-artifact/summary.md`
was reproduced locally with the already-cached `nesturbator-act-perf:24.04`
container image (gcc-14 14.2.0, valgrind 3.22.0, CMake, Ninja). No tool was
installed on the machine and no image was pulled. The container runs the same
commands as `.github/workflows/ci.yml` `perf`:

```
CC=gcc-14 CXX=g++-14 cmake --preset ci
cmake --build --preset ci --target nesturbator-run
env -i PATH=/usr/bin:/bin valgrind --tool=cachegrind --cache-sim=no \
  --cachegrind-out-file=<who>_<rom>_<n>.out <runner> --rom <rom> --frames <n>
```

The local base/head run reproduced the hosted artifact exactly:
`+5.61% / +5.99% / +6.04%` against the hosted `+5.60% / +5.98% / +6.03%`, with
the same per-frame instruction counts (24,301,160 / 22,588,596 / 22,402,601
base Ir/frame). The small percentage difference is path-length noise in the
absolute totals; the gate quantity is identical. The same harness then
measured the restructured source against the same base build.

## Before (hosted candidate `9c5c0b9`, base `eb32be8`)

| ROM | mapper | base Ir/frame | head Ir/frame | delta Ir/frame | delta % | status |
|---|---|---|---|---|---|---|
| nesteroids | 0 | 24,301,160 | 25,663,623 | +1,362,463 | +5.60% | FAIL |
| runner | 1 | 22,588,596 | 23,941,390 | +1,352,794 | +5.98% | FAIL |
| M4_P256K_C256K | 4 | 22,402,601 | 23,754,746 | +1,352,145 | +6.03% | FAIL |

The delta is a constant per-frame cost, not data-dependent behavior. Cachegrind
attributes +484,266,231 Ir over 360 frames (about +1,345,184/frame, about 15
instructions for each of the 89,342 PPU dots) to the inlined
`nesturbator__ppu_run_until`; the other functions move by less than 0.1%.

Per-instruction Callgrind (`--dump-instr=yes`) on the same binaries attributes
the added per-dot work to:

- the pending `$2001` countdown test: a load, test and branch on every dot;
- the OAM2 overflow-latch clear: a three-dot comparison on every rendering dot,
  merged by the compiler with the `dot == 65` test;
- OAM2 fetch increments and the `oam2_fetch_byte` overflow select in the
  sprite fetch path;
- the X-byte re-test address arithmetic in the evaluation copy path.

## Changes in `src/ppu.c`

All changes preserve the exact observable behavior, public API/ABI 1,
behaviour revision 17, state format 7 and every test.

1. **OAM2 latch clear moved into the existing dot dispatch.** The clear at
   dots 63 and 255 now runs in `background_access` case 6 (the background
   pattern-high address dot, which is dots 63 and 255) and the clear at dot 339
   in `fetch_step`'s odd dummy-fetch arm. Both paths already run only while
   rendering is active on a visible or pre-render line, which is exactly the
   gating the clear needs. Each is gated on `oam2_overflow != 0`, so the common
   case-6 and dummy-fetch dots pay one predictable check instead of a
   three-dot comparison on every rendering dot. No OAM2 state is read between
   the old and new clear points within a dot, so the move is bit-exact.
2. **Dot-257 OAM2 address reset moved into `sprite_access` case 0.** Fetch
   offset 0 is dot 257, so the reset lives only where it applies instead of
   being compared on all 64 sprite-fetch dots.
3. **X-byte address arithmetic computed only on the fourth copy.** The
   `eval_n * 4 + eval_m` address is needed only when `eval_copy_remaining`
   reaches zero (the X byte re-test), so the first three copies no longer
   compute it.
4. **Attempted and reverted: loop-local `mask_delay`.** Keeping the pending
   countdown in a `run_until` local regressed codegen (3.91% vs 3.51%) by
   increasing register pressure across the large inlined loop, so it was
   reverted. The struct field remains the countdown.

No compiler attribute was added; the project stays C17 without extensions.

## After (same local harness, same base build)

| ROM | mapper | base Ir/frame | after Ir/frame | delta Ir/frame | delta % | status |
|---|---|---|---|---|---|---|
| nesteroids | 0 | 24,301,160 | 24,986,329 | +685,169 | +2.82% | FAIL |
| runner | 1 | 22,588,596 | 23,271,010 | +682,414 | +3.02% | FAIL |
| M4_P256K_C256K | 4 | 22,402,601 | 23,077,337 | +674,736 | +3.01% | FAIL |

The restructuring removes about half the regression on every ROM: the added
per-frame cost drops from about 1.35M to about 0.68M instructions (about 7.7
instead of 15 instructions per dot).

## Floor and stop decision

The remaining added cost is dominated by work the behavior requires:

- The pending `$2001` countdown test is **three instructions per dot** in the
  generated code (`movzbl` the byte, `test`, `je`). At 89,347 dots per frame
  that is about **268,000 Ir/frame on nesteroids (1.10% of base)**, which by
  itself exceeds the +1% budget (243,012 Ir/frame). The test cannot be removed
  without dropping the documented three-dot effect delay or changing its
  serialized state.
- The rest is the OAM2 counter/latch/fetch work, the X re-test and the
  compiler's changed branch layout, about 0.4M Ir/frame together.

Even a hypothetical single two-instruction test covering both the countdown and
the latch would cost about 179,000 Ir/frame (0.74%), leaving about 64,000
Ir/frame (0.26%) for every other added instruction, which is not achievable
while keeping the OAM2 counter, latch, fetch offsets and X re-test exact.

Per Decision R-33-02 and the plan, the bounded attempt therefore **stops and
reports the measured floor instead of accepting the regression or revising the
criterion**. No allow-list entry was added, no gate or test was changed, and no
hash or identity was re-pinned.

The floor is a genuine constraint of the corrected behavior, not of this
particular restructuring: the phase's new per-dot state work costs more than
the +1% instruction budget on this hot loop. Meeting the gate needs an owner
decision between accepting the measured cost with an allow-list entry, revising
the phase/milestone performance criterion, or a larger design change to the
`$2001` effect-delay representation. Plan 33-05 (hosted candidate, merge,
release) remains blocked until that decision.

## Owner decision (R-33-03, 2026-12-09)

The owner chose the repository's reviewed temporary exception rather than
revising the criterion. `tests/perf/allow.txt` carries three entries at 3.50%
expiring 2027-02-01, each with a reason naming this phase. A local
`perf_compare.cmake` preflight on synthetic +3.00% measurements reports
`ALLOWED` for all three ROMs, and the same measurements fail when the entries
are absent, so the exception is what the gate sees. The entries are removed in
a follow-up pull request after the phase pull request merges, which restores the
+1% gate for all future work. No gate, workload pin, test, hash or identity
changed.

## Behavior proof

The exact plan verify command ran on this source:

```
cmake --preset ci -DNESTURBATOR_ACCURACYCOIN_FULL=ON &&
cmake --workflow --preset ci > build/phase33-perf-workflow.log 2>&1
```

Exit 0, **704/704 tests passed**, 421.49 s total (within the 30-minute cap),
package step complete. The campaign report SHA-256 is
`f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c`, identical
to the plan's required digest and to the pre-optimization run, so the
restructuring changes no emulated output. The first run failed only
`accuracycoin.activation` with "candidate checkout is not clean" because the
source edit was still uncommitted; the source was committed as `a665b0c` and
the workflow re-ran on the clean tree for the pass above.

## Cleanup

The measurement used task-owned scratch under `/tmp/nest-perf06` (source
archives, container build trees, Cachegrind outputs) and the cached image
`nesturbator-act-perf:24.04`. Containers were run with `--rm` and a
`nesturbator-phase33-perf06-*` name; no image was created or removed. The
scratch directory is removed after the measurement.
