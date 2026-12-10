# Phase 33 OAM evidence

Separate evidence for each corrected OAM behavior. Hardware behavior, the
AccuracyCoin expectation and the observed core behavior are recorded in
different columns. No common cause is claimed between the rows or between the
corrections.

## Opening identity (recorded before the first source edit)

| Field | Value |
|-------|-------|
| Source commit (`git rev-parse HEAD`) | `bf191753d88f5f65432e14be2f78ab81087937ed` |
| Working tree (`git status --porcelain`) | `M .planning/workstreams/mmc2/STATE.md`, `M .planning/workstreams/mmc2/state.json` (orchestrator execution-start bookkeeping) |
| Branch | `phase/33-oam-evaluation-alignment` |
| ABI | `NESTURBATOR_ABI_VERSION` = 1 |
| Behavior revision | `NESTURBATOR_BEHAVIOUR_REVISION` = 16 |
| State format | `NESTURBATOR_STATE_FORMAT_VERSION` = 6 |
| AccuracyCoin pin | `6bee919529289c555803b612b8c9e4f7eaaeeabb` |
| `/tmp/ac-asm-check.asm` SHA-256 | `540b524187a97d71018bb94a1b7874e19d37894e5882861fe0c31adafe251a9f` |
| SHA-256 matches the Phase 33 context record | yes |

The serialized `ppu` block in `src/state.c` `ppu_io` writes, in order:
control, mask, status, oam_addr, address_latch, fine_x, read_buffer, io_bus,
io_bus_age, vblank_suppress, v, t, nametable, palette, oam, secondary_oam,
sprite_count, eval_count, eval_n, eval_m, eval_remaining, eval_copy_remaining,
eval_latch, eval_target, eval_sprite_zero, sprite_zero, sprite_x, sprite_attr,
sprite_lo, sprite_hi, bus_addr, ale_latch, bg_nt, bg_at, bg_lo, bg_hi,
bg_shift_lo, bg_shift_hi, at_shift_lo, at_shift_hi, at_latch_lo, at_latch_hi,
ppu_ticks, scanline, dot, odd_frame, vblank_suppress, reset_flag. Derived
`video_output`, `video_pitch` and `sprite_zero_slots` are not saved. This plan
adds no fields and changes no saved byte, so the format stays 6.

## Behavior: `Misaligned OAM behavior` (AccuracyCoin page 19, row 7)

Pinned assembly: `/tmp/ac-asm-check.asm` lines 7431-7705 (tests 1-7) and LUTs
7708-7867.

| Evidence source | Statement |
|-----------------|-----------|
| Hardware (HWP.18 2C02G decap analysis; source evidence, **not** a hardware measurement) | The primary OAM address advances as a single 8-bit address. An out-of-range Y while secondary OAM has room advances it by 4 and masks with `$FC`; while secondary OAM is full it advances by 5 with no mask, so a byte offset of 3 carries the sprite index by two. The copied X byte repeats the same scanline range test; out of range it advances by 1 and masks with `$FC`, even when secondary OAM is full. |
| AccuracyCoin expectation (pinned MIT assembly) | Test 2: Y miss, secondary OAM not full, `+4 & $FC`. Test 3: Y miss, secondary OAM full, `+5` (raw sub-check 2 is the current failure). Test 4-5: X miss is `+1 & $FC` ("Only +1 with the X Position") with secondary OAM not full and full. Test 6-7: offsets 2 and 3 re-align through the X rule. Error byte `0x16` = `(5 << 2) | 2`, sub-check 5; a passing row is raw `0x01`. |
| Observed core before correction | `accuracycoin/Misaligned OAM behavior` fail, raw `0x16` (sub-check 5): no X re-test; the full-OAM2 Y-miss path used `n+1, m+1` instead of an exact `+5` address advance. |
| Observed core after correction | See the task result table below. |

No common cause claimed: the X-byte re-test and the full-OAM2 Y-miss carry are
independent address-arithmetic errors with separate observable assertions.

### Task 1 result

Opening identity revalidated on `phase/33-oam-evaluation-alignment` at
`bf19175`: ABI 1, behavior revision 16, state format 6. No field was added and
no saved byte changed, so the format stays 6 and this plan does not raise the
identity (33-03 owns the atomic revision/format bump).

Pre-edit focused baseline (old source): `cmake --preset ci`,
`cmake --build --preset ci --target ppu.sprites`, and
`ctest --preset ci -R '^ppu[.]sprites$'` all exited 0.

RED (old `src/ppu.c` with the new tests): `ppu.sprites` failed 0.00 s on the
new address-walk assertions (eval_n/eval_m and the sprite-overflow bit) and on
the updated diagonal expectations. Log:
`build/phase33-red/ppu-sprites-red.log`. The failure is the intended target
(there is no X re-test and the old full-OAM2 path carries `n` by one at
byte offset 3).

GREEN (corrected `src/ppu.c`): `ppu.sprites` passed 0.00 s. Log:
`build/phase33-red/ppu-sprites-green.log`.

Page-19 observation (exact task command, exit 0, 1 s wall time):

```
build/ci/runner/nesturbator-run --accuracycoin-observe 19 \
  --rom tests/roms/accuracycoin.nes --frames 1935 \
  --accuracycoin-boot-cap 32 --accuracycoin-navigation-cap 5 \
  --accuracycoin-execution-cap 1800 \
  --accuracycoin-output build/phase33-page19
```

`report.tsv` row: `accuracycoin/Misaligned OAM behavior`, page 19, row 7,
status `pass`, raw `0x01`, frame 593, `terminal-pass`, run
`page-19-cold-01`. Page inventory digest
`7d022800d01ad81159109bf7457af94ab6f80e4a682fce716ec476f7c454a4a5`.

Correction implemented in `src/ppu.c`: a shared `sprite_in_range` test used by
both the Y and X reads; an X miss advances one byte and masks with `$FC` from
the X byte's own address (so an aligned sprite lands on the next sprite and a
misaligned one re-aligns as the pinned traces show); a not-full Y miss advances
4 and masks with `$FC`; a full-OAM2 Y miss advances exactly 5 with no mask,
carrying the sprite index by two at byte offset 3. Results past `$FF` set the
existing 64 sentinel instead of wrapping the walk.

## Owned correct/wrong model (task 2)

`tests/ppu/oam_eval_model.h` provides `oam_eval_correct_step` and
`oam_eval_wrong_step`. The correct step is the pinned walk above. The wrong
step is the superseded core: no X re-test, and a full-OAM2 Y miss of `n+1,
m+1` instead of the exact address advance. Each named address-walk case in
`tests/ppu/test_sprites.c` asserts that the production PPU matches the correct
step at the X re-test dot and that the wrong step lands on a different address.
`test_oam_eval_model_full_oam2_offset_3_carry` additionally pins the offset-3
carry: the correct step from `$2F` reaches `$34` (n 13, m 0) and the wrong step
stays at `$30` (n 12, m 0).

One-off source-removal check (not in CI): the X re-test condition in
`src/ppu.c` was disabled, `ppu.sprites` built and failed the main address-walk
and model assertions (`build/phase33-oneoff/x-retest-removed.log`); restoring
the source made it pass again. This confirms the correction, not the test
fixture, produces the result.

## Protected rows observed on the pinned pages (task 2)

Commands as in the plan task 2 verify, run after the correction:

| Key | Page | Row | Status | Raw | Frames |
|-----|------|-----|--------|-----|--------|
| `DMA + $4015 Read` | 13 | 5 | pass | 0x01 | 46 |
| `Misaligned OAM behavior` | 19 | 7 | pass | 0x01 | 593 |
| `Sprite 0 Hit behavior` | 19 | 2 | pass | 0x01 | 593 |
| `Arbitrary Sprite zero` | 19 | 6 | pass | 0x01 | 593 |
| `Misaligned OAM DMA` | 19 | 5 | pass | 0x01 | 593 |
| `INC $4014` | 20 | 3 | pass | 0x01 | 558 |

All five named protected keys appear with `status` `pass`; the awk gate exited
0. The page inventory digest is unchanged
(`7d022800d01ad81159109bf7457af94ab6f80e4a682fce716ec476f7c454a4a5`). The
historical scoreboard, report, activation and metadata were not edited.

No common cause claimed: the address-walk correction and the protected rows are
independent observations; the model shows the X re-test and the full-OAM2 carry
have separate, named wrong-step observables.

## Plan 33-02: secondary-OAM counter, overflow latch and readback

Source identity for this plan: the parent commit `9f274ff` (the plan-33-02 GREEN
commit) plus the task-2 changes committed with this file. ABI 1, behaviour
revision 16 and state format 6 are unchanged: the two new PPU fields are not
serialized, and 33-03 owns the atomic revision/format update. No historical
scoreboard, report, metadata or provenance file was edited.

The counter advances four times per copied sprite during evaluation and at
8-dot fetch offsets 0, 1, 2 and 7; a step past 31 wraps to 0 and raises
`oam2_overflow`. While latched the counter is inhibited and the Y, tile,
attribute and X fetch fields all read OAM2[0]. Only `oam2_addr` resets at the
evaluation start and dot 257; the latch clears only at dots 63, 255 and 339
while rendering is enabled, and is a separate field from the `$2002`
sprite-overflow bit. The readback at dots 321-340 returns the OAM2 byte at the
current address, with the documented empty-slot fallback.

### Behavior: `Frozen OAM2 Increment` (AccuracyCoin page 22, row 3)

Pinned assembly: `/tmp/ac-asm-check.asm` lines 13766-13925 (tests 1-4).

| Evidence source | Statement |
|-----------------|-----------|
| HWP.18/NESdev source evidence (not a hardware measurement) | A 5-bit secondary-OAM address advances once per copied byte (four per copied sprite) and at fetch offsets 0, 1, 2 and 7. A step past 31 wraps to 0 and raises an "OAM2 overflowed" latch that inhibits further increments, so every fetch field reads OAM2[0]. The latch clears only at dots 63, 255 and 339 while rendering is enabled and survives disabled scanlines; it is distinct from the `$2002` sprite-overflow bit. |
| AccuracyCoin expectation (pinned MIT assembly) | Test 2 fills secondary OAM on line 194, disables rendering after evaluation, re-enables near dot 256 and expects a sprite-zero hit from the frozen index-0 fetch. Test 3 raises the latch during fetch and expects the same freeze; test 4 checks the false-positive guard. Error byte `0x0a` = `(2 << 2) | 2`, sub-check 2; a passing row is raw `0x01`. |
| Observed core before correction | `accuracycoin/Frozen OAM2 Increment` fail, raw `0x0a` (sub-check 2): no OAM2 counter or latch, so fetch read each slot's own bytes. |
| Observed core after this plan | Pass, raw `0x01`, frame 216. The counter/latch correction makes the frozen index-0 fetch, and the corrected `$2001` render-enable effect delay (below) keeps the dot-256 vertical increment from running, so the planted background pixel aligns and the sprite-zero hit occurs. |

Blocking mechanism observed (now corrected): the core applied a mid-line `$2001`
rendering-enable immediately, so the dot-256 background access and its vertical
increment ran; the test's planted background pixel then no longer aligned with
the frozen sprite pixel and the sprite-zero hit was missed. A bounded experiment
that delayed only the mid-line render-enable by two dots made both page-22 rows
pass. Decision R-33-01 authorizes the documented HWP.04 effect delay for the
render-enable transition, and the final implementation below derives three dots
rather than copying the experiment's two.

### Correction: documented `$2001` render-enable effect delay (R-33-01)

| Evidence source | Statement |
|-----------------|-----------|
| HWP.04 source evidence (not a hardware measurement) | `$2001` rendering changes act about three to four dots after the write. |
| Pinned test timing (AccuracyCoin `Frozen OAM2 Increment`, tests 2-4; assembly 13766-13925) | Rendering is disabled after evaluation on scanline 194, then re-enabled at dot 256 of visible lines 199. The test comment requires that the dot-256 vertical scroll increment does not run and that the OAM2 overflow latch survives the disabled scanlines, so the fetch reads OAM2[0] and sprite zero hits on the following line. |
| Observed core after correction | A `$2001` write that changes rendering-enable bits 4-3 while the PPU is on a visible line or the pre-render line now becomes pending and replaces the mask three dots later; the write itself is accepted at once. Writes outside those lines, and `$2001` changes that do not touch bits 4-3, apply immediately. The value is the low end of the documented three-to-four-dot range, which is the earliest documented effect point; with the write landing on dot 256, the new enable is seen at dot 259, after the dot-256 vertical increment and the dot-257 horizontal copy, matching the pinned test's stated timing. |

Focused control: `tests/ppu/test_registers.c`
`test_ppumask_render_enable_effect_delay` writes `$2001` on scanline 100 dot 200
and asserts the mask is unchanged for dots 201-202 and takes the new value on
dot 203. Its owned `wrong_mask_delay_step` model applies the write immediately
and is asserted to diverge on the write dot and converge once applied. Separate
controls show a write on a non-active line (250) and a non-rendering `$2001`
change on an active line apply immediately.

No common cause claimed: the delayed rendering-enable transition (a register
effect-timing observable) is independent of the OAM2 counter/latch (a
sprite-evaluation observable) and of the dots-321-340 readback (a `$2004`
observable). Each has its own named control and observable.

### Behavior: `Misaligned OAM2 Address` (AccuracyCoin page 22, row 4)

Pinned assembly: `/tmp/ac-asm-check.asm` lines 13928-14005 (tests 1-4).

| Evidence source | Statement |
|-----------------|-----------|
| HWP.18/NESdev source evidence (not a hardware measurement) | While rendering, a `$2004` read during dots 321-340 returns the secondary-OAM byte at the current OAM2 address. The documented empty-slot fill makes the first empty sprite slot hold sprite 63's Y followed by three `$FF` bytes; later empty slots are four `$FF` bytes. Fetch increments at offsets 0, 1, 2 and 7, so 18 missing dots leave the address at `$18`. |
| AccuracyCoin expectation (pinned MIT assembly) | Test 3 reads `$2004` on dot 324 with no selected sprite and sprite 63's Y `$5A`, expecting `$5A`. Test 4 disables rendering from dot 268 to 286 during fetch and expects `$06` from OAM2 address `$18`. Error byte `0x0e` = `(3 << 2) | 2`, sub-check 3; a passing row is raw `0x01`. |
| Observed core before correction | `accuracycoin/Misaligned OAM2 Address` fail, raw `0x0e` (sub-check 3): no counter and no dots-321-340 readback window. |
| Observed core, address model only | Fail, raw `0x0e`. The owned cutpoint (eval_count 0, address 0, `OAM[252]` `$5A`, rendering active at dot 324) returned `$FF`, the cleared OAM2[0]. This is the bounded diagnostic signal that the first-empty-slot fallback is required. |
| Observed core with documented fallback | Pass, raw `0x01`, frame 154. |

Fallback decision: the address-model-only observation reproduced `0x0e`, and the
owned cutpoint showed `$FF` where the documented first-empty-slot fallback gives
`$5A`. The fallback was added to the readback path and the observation re-ran
once, reaching raw `0x01`.

No common cause claimed: the readback window/fallback (a `$2004`-address
observable) is independent of the counter-offset and latch observables; the
address-model-only diagnostic and the fallback are separate checks.

### Commands and results

Both rows share one clean observation of the pinned ROM:

```
build/ci/runner/nesturbator-run --accuracycoin-observe 22 \
  --rom tests/roms/accuracycoin.nes --frames 1950 \
  --accuracycoin-boot-cap 32 --accuracycoin-navigation-cap 5 \
  --accuracycoin-execution-cap 1800 \
  --accuracycoin-output build/phase33-oam2
```

Exit 0, 345 observed frames, page inventory digest unchanged
(`7d022800d01ad81159109bf7457af94ab6f80e4a682fce716ec476f7c454a4a5`).
`report.tsv`: `Frozen OAM2 Increment` pass `0x01`; `Misaligned OAM2 Address`
pass `0x01` (both `terminal-pass`, frames 216). The awk two-key gate exited 0.
Focused controls: `ctest --preset ci -R '^(ppu[.]oam2|ppu[.]sprites|ppu[.]registers)$'`
passes.

Protected rows were re-observed after the correction with the plan 33-01
commands on pages 13, 19 and 20 (caps 32/5/1800):

| Key | Page | Row | Status | Raw | Frames |
|-----|------|-----|--------|-----|--------|
| `DMA + $4015 Read` | 13 | 5 | pass | 0x01 | 46 |
| `Sprite 0 Hit behavior` | 19 | 2 | pass | 0x01 | 593 |
| `Arbitrary Sprite zero` | 19 | 6 | pass | 0x01 | 593 |
| `Misaligned OAM DMA` | 19 | 5 | pass | 0x01 | 593 |
| `INC $4014` | 20 | 3 | pass | 0x01 | 558 |

All five named protected keys appear with `status` `pass`; the awk five-key gate
exited 0. The inventory digest is unchanged. `Misaligned OAM behavior` (page 19,
row 7) also remains pass `0x01`. The pre-existing page-19 `OAM Corruption` and
page-20 `$2004`/`$2007` failures are unchanged and outside this plan.

### Regression note for the state/identity plan

The full local suite (`ctest --preset ci`, FULL campaign off) is 701/702:
`runner.write_hashes.content` differs only on the 60-tick serialized-state pins
for `state/m1sxrom`, `state/m2`, `state/m4tkrom` and `state/m7`, the known
in-flight evaluation/readback pins that plan 33-03 owns. No frame or audio boot
hash changed. The delay adds two un-serialized in-flight PPU fields
(`mask_pending`, `mask_delay`); plan 33-03 must serialize them and derive the
state format and behaviour revision. Until then, `nesturbator_load_state`
restores them deterministically (`mask_pending = mask`, `mask_delay = 0`), the
same derived-field rebuild `sprite_zero_slots` already uses, so a load never
resumes a stale transition. With that rebuild the fork and continuation tests
(`core.state_fork.*`, `core.mapper_mmc2`) and `core.reset` pass. `core.reset`
was updated to assert the documented effect delay for a `$2001` write at
pre-render dot 3: the write is accepted at once and the mask takes the new value
three dots later.

## Plan 33-03: serialized in-flight OAM state and the derived identity

### Opening identity revalidated on this checkout

| Field | Value |
|-------|-------|
| Source commit at plan start (`git rev-parse HEAD`) | `456e9fe6f43ab13f9c1ce80d9d644869433cd1fa` |
| Working tree at plan start | clean |
| Branch | `phase/33-oam-evaluation-alignment` |
| ABI | 1 |
| Behaviour revision | 16 |
| State format | 6 |

The prior plans changed emulated output without touching the serialized bytes,
so the revalidated opening identity is the approved baseline. This plan derives
the new identity from its own serialized-byte and output changes:

| Field | Before | After | Reason |
|-------|--------|-------|--------|
| `NESTURBATOR_ABI_VERSION` | 1 | 1 | Appending state fields is not a header ABI change. |
| `NESTURBATOR_BEHAVIOUR_REVISION` | 16 | 17 | Corrected OAM evaluation and the `$2001` effect delay change frames. |
| `NESTURBATOR_STATE_FORMAT_VERSION` | 6 | 7 | Four new saved bytes: `oam2_addr`, `oam2_overflow`, `mask_pending`, `mask_delay`. |

`src/state.c` `ppu_io` now serializes the secondary-OAM address counter
(0-31) and overflow latch (0-1) with the rule that a latched counter reads
address 0, and the pending `$2001` mask (0-255) and its effect countdown (0-3)
with the rule that a zero delay carries the applied mask. The plan-33-02
load-path rebuild was removed: a resumed instance reads the saved pending mask
and countdown. `src/ppu.c` now also keeps `mask_pending` equal to the applied
mask when no transition is pending, so the cross-field rule holds for every
production state (Rule 2, missing invariant).

The previous format (6) is refused with `NESTURBATOR_ERR_STATE_FORMAT`, as is
the probe format 8. Every identity companion moves in the same change: the
header C/C++ static assertions, `core.api`'s revision, the vector declaration
hash, the Phase 21 current-source revision contract, the provider-profile
fixture and its state-format mutation literals, `docs/provider-ntsc.json`,
README identity lines and the `state_format` hash row.

### Task 2 hash re-pin

The hash inventory was regenerated with `tests/cmake/write_hashes.cmake` against
the built runner. Exactly the 19 state keys changed and no frame, transition or
PCM key changed. Every saved state carries the format version and behaviour
revision in its header and the four new PPU bytes in its body, so every state
digest and every state size moves; this is the expected consequence of the
format bump, not a determinism regression.

| Changed key | Old -> new | Cause |
|-------------|------------|-------|
| `state/dabg 0` | `30b4ebfc...` -> `392e1bb7...` | Header format 6 -> 7, revision 16 -> 17, four appended bytes |
| `state/dabg 60` | `db5139a5...` -> `a351c97e...` | Same header/body change plus the in-flight evaluation fields |
| `state/dabg/size` | 13096 -> 13100 | Four appended bytes |
| `state/m1sxrom 0` | `4e593dea...` -> `9458534d...` | Same header/body change |
| `state/m1sxrom 60` | `cc9f31ac...` -> `808fabb0...` | Same header/body change plus the known 60-tick in-flight fields |
| `state/m1sxrom/size` | 45878 -> 45882 | Four appended bytes |
| `state/m2 0` | `953c2997...` -> `fd3bf71c...` | Same header/body change |
| `state/m2 60` | `1580a16d...` -> `18f28867...` | Same header/body change plus the known 60-tick in-flight fields |
| `state/m2/size` | 13097 -> 13101 | Four appended bytes |
| `state/m3 0` | `e454d835...` -> `dda824a5...` | Same header/body change |
| `state/m3 60` | `404a0bf1...` -> `b232487a...` | Same header/body change |
| `state/m3/size` | 4905 -> 4909 | Four appended bytes |
| `state/m4tkrom 0` | `809c4a55...` -> `f964881b...` | Same header/body change |
| `state/m4tkrom 60` | `73f16b18...` -> `55075762...` | Same header/body change plus the known 60-tick in-flight fields |
| `state/m4tkrom/size` | 21312 -> 21316 | Four appended bytes |
| `state/m7 0` | `7e8d9c44...` -> `2b50906a...` | Same header/body change |
| `state/m7 60` | `dce77314...` -> `f4ded5d4...` | Same header/body change plus the known 60-tick in-flight fields |
| `state/m7/size` | 13097 -> 13101 | Four appended bytes |
| `state_format` | 6 -> 7 | New `NESTURBATOR_STATE_FORMAT_VERSION` |

The four known 60-tick pins (`m1sxrom`, `m2`, `m4tkrom`, `m7`) moved in the
previous plan's in-flight correction; they move again here with the rest of the
state inventory because the serialized identity changed. No game boot, DABG
movie, nes-runner or Holy Mapperel frame/audio row changed.

### Save/load continuation

`tests/core/test_state_oam.c` saves at dot 66 (first found), dot 70 (copy), dot
130 (address walk), dots 258 and 262 (fetch slot), dot 324 (`$2004` read
window), dot 140 with a frozen overflow latch and dot 200 with a pending
`$2001` transition. Each state loads into a poisoned twin with the same
cartridge and resumes through two frames to identical full state bytes, video
digests and audio digests. Every new field (`oam2_addr`, `oam2_overflow`,
`mask_pending`, `mask_delay`) is also asserted equal to the saved instance
immediately after the load, so the round trip is checked byte for byte and not
only through the continuation digests. Dropping the serialized delay in one
loaded copy (the old rebuild-from-mask workaround) diverges in both video and
final state, showing the restored field is live.

A direct `oam2_addr` zeroing omission control was tried first and does not
diverge within the bounded two-frame window: the address is read only by the
dots-321-340 `$2004` window, where the overflow latch has already frozen it to
0, and by the fetch-counter wrap, which changes no visible pixel in the
fixture. The field is therefore proven live by the direct round-trip assertion
above; the behavioral omission control uses `mask_delay`, whose removal changes
the resumed frame.

## Plan 33-04: complete current-source campaign and qualification

### Candidate gate

The mutable candidate gate now requires the three v14 rows in addition to the
five retained v13 rows, and explicitly guards `Sprite 0 Hit behavior` and
`Arbitrary Sprite zero` alongside the three DMA guards. The canonical
scoreboard, report, baseline metadata, activation digests and fixture
provenance were not edited. The gate change was committed first (`de72f39`) on
a clean tree so the campaign metadata reports `source_dirty=0`.

### Campaign result (exact source `f5d46a141fe1`)

One complete campaign at the unchanged pin `6bee919529289c555803b612b8c9e4f7eaaeeabb`:

| Field | Value |
|-------|-------|
| Pages | 22/22 launched and completed |
| Scored rows | 146, all terminal |
| DRAW rows | 5 |
| Status totals | 128 pass / 18 fail / 0 skip / 0 not-run / 0 timeout |
| Build inputs | `3937609ddc2f3fba52dc5ba65e29cf4950b1f214c17db599dce19d5e606fd99f`, count 57 |
| Report SHA-256 | `f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c` |
| Observation verdict | `trustworthy_observation=1`, `infrastructure_verdict=complete` |

All three v14 target rows pass at raw `0x01`:
`Misaligned OAM behavior` (frame 593), `Frozen OAM2 Increment` (frame 216) and
`Misaligned OAM2 Address` (frame 216). The five retained v13 DMA targets also
pass. The report digest is identical to the run made before the dispositions
commit, so the evidence file changes no emulated output.

### Protected union

All 22 keys pass: the 17 migration-mapped keys plus `DMA + $4015 Read`,
`Misaligned OAM DMA`, `INC $4014`, `Sprite 0 Hit behavior` and
`Arbitrary Sprite zero`. The activation gate enforces the union.

### Non-target deltas

Twenty-three non-target rows differ from the canonical baseline on status, raw
result or terminal frame. All are dispositioned in
`tests/cmake/accuracycoin_candidate_dispositions.tsv` with a source-backed
cause. Sixteen are the v13 page-12, page-13 and page-19 shifts and still match.
Seven are new:

- `BG Serial In` moves fail `0x0a` -> pass `0x01` because the pinned test
  depends on the documented `$2001` render-enable effect delay. The test
  disables rendering before the dot%8==7 background shift-register load and
  re-enables mid-line, stating a two-to-five-dot write delay; the core applies
  the three-dot delay from R-33-01, so the serial-in sprite-zero hit is drawn.
- The other five page-21 rows and the two page-22 non-target rows move only
  their page terminal frame: page 21 ends six frames earlier because
  `BG Serial In` now passes, and page 22 ends 94 frames later because the two
  corrected page-22 targets now run their full pass path. No non-target status
  or raw result regressed, and no non-target row changed from pass to fail.

### Focused gates

On the clean tree after reconfiguring to `f5d46a1`, the candidate campaign,
activation, protected observation, protected scoring, v5 targets, NMI targets,
`perf.roms_render` and `runner.write_hashes.content` all pass (9/9, 13.89 s).
The activation gate authenticates the immutable history, exact checkout
identity, build-input fingerprint, 146-row coverage, eight targets, the
protected union and every dispositioned delta.

### Full local workflow

The source-bound `cmake --workflow --preset ci` with
`NESTURBATOR_ACCURACYCOIN_FULL=ON` ran on the exact clean candidate
`97f704c369ba` under the 1800-second process-group watchdog: **exit 0, 401 s,
704/704 tests passed**, package step complete. The workflow campaign report
SHA-256 is again `f690adba3e96bf731a6e6e9afa4e5ddc26ba99221446419e9ce00cc1d638a92c`,
identical to both pre-workflow runs, so the evidence and timing commits change
no emulated output. The local critical path remains the required
`retroarch-session` coverage (272.52 s of 400.20 s); no CI timing change is
made. See `33-CI-TIMINGS.md` for the measured stages and labels.



