# Investigation: R.C. Pro-Am II (Europe) artifacts and Punch-Out!! (Europe) load refusal

**Provenance:** owner-supplied Steam Deck reports, 2026-12-10, with local
captures under `.local-playtest/2026-12-10/` (ignored, not committed). Verified
against the current source, the v11 archive, and local ROM metadata. No
commercial ROM bytes or captures were copied into Git.

## Report 1: R.C. Pro-Am II (Europe)

**Captures:** `rc-pro-am-ii-racing-flicker.mp4` (5 s), `rc-pro-am-ii-model-shop-flicker.mp4`
(4 s), `rc-pro-am-ii-model-shop.png` (1920x1080). The MP4s are 960x540 at 60 fps.

**Observed:** during racing the playfield visibly jumps and strips flicker. In
the Model Shop a horizontal color break crosses the lower panels, and the clip
shows the screen briefly shifting. The owner verified the captures are from
Nesturbator.

**ROM metadata (local header only):** iNES 1, mapper 7 (AxROM), 256 KiB PRG,
CHR RAM, no trainer, battery or four-screen; header bytes 8-15 are zero, so the
header does **not** declare a PAL region.

**Material finding — the current source is NTSC-only.** The product roadmap and
`MILESTONES.md` credit v8 with shipped PAL region support, but the current
mainline does not contain it:

- `src/state.c:538` writes `b[H_REGION] = 0u; /* NTSC: the instance has no other region */`.
- `docs/provider-ntsc.md:51-56` says the source has no region preference or
  runtime region-query API, and the loader requires NES 2.0 timing byte 12 to
  be zero.
- The v11 MMC2 port explicitly refused PAL and dual-region headers and did not
  import the region API: `30-01-SUMMARY.md:106` and `30-01-PLAN.md:154`.
- `tests/core/test_mapper_mmc2.c:436` asserts that PAL and dual-region headers
  are refused transactionally.

v8 was a planning milestone on a separate branch and was never merged into the
current mainline. The current released core treats every accepted image as
NTSC. This is a stale planning-record claim that should be corrected in
`PRODUCT-ROADMAP.md` and `MILESTONES.md`; it is not a new scope decision.

**Hypothesis (not confirmed):** R.C. Pro-Am II (Europe) is a PAL title running
with NTSC timing. Timing-sensitive split, scroll and palette effects are the
expected place for artifacts. The capture is 60 fps, consistent with NTSC. The
racing jump and the Model Shop color break may share a split/palette timing
cause, but this is not established.

**Next test:** same-ROM reference-core comparison with a PAL-capable core
(Nestopia) and PAL timing, captured at 50 Hz or with the host refresh noted. If
the artifacts disappear with PAL timing, the cause is the missing PAL mode, not
a PPU rendering bug. A native-frame comparison should follow before any source
change.

## Report 2: Punch-Out!! (Europe)

**ROM metadata:** iNES 1, mapper 9 (MMC2), 128 KiB PRG, 128 KiB CHR, CRC32
`c3509c38`.

**Reproduced locally on the current runner:**

| Image | Result |
|---|---|
| Original iNES mapper 9 | refused, status 7 |
| NES 2.0 NTSC, same cartridge payload | ran 120 frames |
| NES 2.0 PAL, same payload | refused, status 7 |

**Why:** `src/cartridge.c:224` requires NES 2.0 for mapper 9 and rejects a
trainer. `board_profile_ok` for mapper 9 admits only submapper 0, 128 KiB PRG,
128 KiB CHR, no CHR RAM (`src/cartridge.c:103-106`). The loader rejects NES 2.0
timing byte 12 values other than zero, so the PAL probe fails. The payload is
fine; the failure is the accepted header/profile boundary, exactly as the
owner isolated.

**Conclusion:** rejecting the legacy iNES mapper 9 profile is **intended**, not
a loader defect. The MMC2 profile is NTSC-only. The USA (NTSC) release is the
appropriate Punch-Out!! test for the MMC2 board; the Europe (PAL) release is a
different regional scope.

**Regression coverage:** the accept table has `mmc2-nes2-128k`
(`tests/core/test_cartridge.c:353`) and the MMC2 test asserts PAL/dual-region
refusal (`tests/core/test_mapper_mmc2.c:436`), but there is no explicit
transactional-refusal row for a legacy iNES mapper 9 image. Add one. The
generic "malformed or unsupported cartridge (status 7)" message is also a
diagnostic gap; a typed cartridge-refusal sub-reason would help consumers.

## Recommendations

1. Add a regression test asserting a legacy iNES mapper 9 image is refused
   transactionally (same 128 KiB/128 KiB payload as the NES 2.0 accept row).
2. Correct the stale "PAL shipped" claim in `PRODUCT-ROADMAP.md` and
   `MILESTONES.md`. The v8 branch is not in the current mainline; the current
   core is NTSC-only.
3. Run the R.C. Pro-Am II reference-core comparison with PAL timing before
   treating its artifacts as a PPU rendering bug.
4. If European titles matter, scope PAL as a new regional milestone; do not
   assume v8's branch is present in the released core.
5. Consider a typed cartridge-refusal sub-reason for the consumer contract.

## Limits

- The R.C. Pro-Am II cause is a hypothesis; no PAL reference run or native
  frame comparison exists yet.
- Punch-Out!! gameplay beyond boot remains unverified.
- The captures are local and ignored; no commercial ROM data or captures were
  added to the repository.
