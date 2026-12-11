---
phase: 34-compatibility-blockers-and-test-productivity
plan: "03"
subsystem: libretro
tags: [cheats, game-genie, libretro, log-interface, ctest, private-evidence]

requires:
  - phase: 34-02
    provides: "the public read-time ROM substitution API (NESTURBATOR_CHEAT_MAX, nesturbator_cheat, nesturbator_set_rom_cheats)"
provides:
  - "a Game Genie decoder and slot table in the libretro adapter, rebuilt in ascending index order"
  - "retro_cheat_set/retro_cheat_reset wired to the public core API with one WARN per refusal"
  - "a log-recording environment callback and a libretro.host --cheats end-to-end mode"
  - "libretro.cheats coverage for substitution, compare, refusal, ordering, the 16-code cap and lifecycle"
  - "a sanitized private real-ROM published-code confirmation in 34-CHEAT-EVIDENCE.md"
affects: [34-05 behaviour revision cascade, 34-06 documentation, 34-07 candidate re-confirmation]

actuals:
  tokens: 6099
  tasks: 3
  commits: 3

tech-stack:
  added: []
  patterns:
    - "adapter-local text parsing that hands a validated table to the public core API"
    - "a frontend-index slot array compacted in ascending order so the first matching index wins"
    - "one RETRO_LOG_WARN line per refused cheat, naming the frontend index"

key-files:
  created:
    - .planning/workstreams/mmc2/phases/34-compatibility-blockers-and-test-productivity/34-CHEAT-EVIDENCE.md
  modified:
    - libretro/libretro.c
    - tests/libretro/libretro_host.c
    - tests/CMakeLists.txt

key-decisions:
  - "The adapter owns parsing and the core owns substitution: the adapter includes only the public header and calls nesturbator_set_rom_cheats with the public struct."
  - "Slots are compacted by scanning index 0 through 15, so two codes at one address select the lower index; the 16-code cap is the index range."
  - "A refusal emits exactly one RETRO_LOG_WARN line naming the index and leaves the previous slot and output unchanged; success is silent."
  - "Cartridge load and unload clear both the adapter slots and the core table, matching the core's clear-on-load/unload lifecycle."

patterns-established:
  - "Game Genie decode: alphabet APZLGITYEOXUKSVN plus the documented address/value/compare bit shuffle, verified by the SXIOPO and ZEXPYGLA vectors"
  - "Private real-ROM confirmation through the adapter's own retro_cheat_set, with only sanitized observations committed"

requirements-completed: [CHEAT-01, CHEAT-02]

coverage:
  - id: D1
    description: "A published 6-letter Game Genie code changes the emulated output through retro_cheat_set, and disabling it restores the original byte"
    requirement: CHEAT-01
    verification:
      - kind: integration
        ref: "libretro.cheats (libretro.host --cheats), SXIOPO $91D9 $16 to $2D and back"
        status: pass
    human_judgment: false
  - id: D2
    description: "An 8-letter code substitutes only when the original mapped byte equals its compare byte"
    requirement: CHEAT-01
    verification:
      - kind: integration
        ref: "libretro.cheats, ZEXPYGLA on $94A7 with original $03 and $04"
        status: pass
    human_judgment: false
  - id: D3
    description: "An out-of-range index, a 5-letter code, a 9-letter code and a non-alphabet character each log one WARN naming the index and change no output"
    requirement: CHEAT-02
    verification:
      - kind: integration
        ref: "libretro.cheats refusal matrix"
        status: pass
    human_judgment: false
  - id: D4
    description: "Ascending index order decides the first match, and sixteen codes are accepted while the seventeenth index is refused"
    requirement: CHEAT-02
    verification:
      - kind: integration
        ref: "libretro.cheats index-order and 16-code cases"
        status: pass
    human_judgment: false
  - id: D5
    description: "Reset and state load keep the table, a cleared table stays cleared across a state load, disabling restores output, and a cartridge load clears it"
    requirement: CHEAT-02
    verification:
      - kind: integration
        ref: "libretro.cheats lifecycle case"
        status: pass
    human_judgment: false
  - id: D6
    description: "The adapter remains a thin client of the public header and queries the log interface once"
    verification:
      - kind: integration
        ref: "libretro/libretro.c include set; libretro.host build and libretro.cheats"
        status: pass
    human_judgment: false
  - id: D7
    description: "A published code is confirmed on the real Punch-Out!! (Europe) revision through retro_cheat_set, with the enabled effect and disable restoration recorded without commercial bytes"
    requirement: CHEAT-01
    verification:
      - kind: other
        ref: "34-CHEAT-EVIDENCE.md#CHEAT-01 (private adapter harness replay; automated field check passed)"
        status: pass
    human_judgment: false

duration: 21 min
completed: 2026-12-11
status: complete
plan_head_before: d9b1094b18573dffae24eaa1fe0680fa23157a47
plan_head_after: c84c44001d8f0a99ef5f0714088d815b07c94c44
commits: 3
---

# Phase 34 Plan 03: Game Genie through the libretro adapter Summary

**Game Genie codes now decode in the adapter and drive the core's read-time substitution table, with bounded refusal, index-order precedence, the 16-code cap and a private real-ROM confirmation**

## Performance

- **Duration:** 21 min
- **Started:** 2026-12-10T23:58:21Z
- **Completed:** 2026-12-11T00:19:46Z
- **Tasks:** 3
- **Files modified:** 4

## Accomplishments

- `libretro/libretro.c` decodes 6- and 8-letter Game Genie codes with the documented alphabet and bit shuffle, keeps 16 index-addressed slots, and hands the compacted table to `nesturbator_set_rom_cheats` in ascending index order.
- The adapter queries `RETRO_ENVIRONMENT_GET_LOG_INTERFACE` once and emits exactly one `RETRO_LOG_WARN` line naming the index for each refusal: no instance, an out-of-range index, or an unsupported code. Success is silent.
- `retro_cheat_reset` clears every slot and the core table; a successful cartridge load and unload clear the adapter slots, matching the core's lifecycle.
- `libretro.host --cheats` drives the built module with the synthetic looping NROM fixture: `SXIOPO` changes the painted byte from `$16` to `$2D` and disabling restores `$16`; `ZEXPYGLA` substitutes `$02` only when the original byte is `$03` and not when it is `$04`.
- `libretro.cheats` also proves the four refusal shapes, the lower-index win, the 16-code cap, and the reset/state-load/reload lifecycle.
- The private real-ROM check confirmed the published `NNOZAZPE` Punch-Out!! code through `retro_cheat_set` on the Punch-Out!! (Europe) image: the title screen appears immediately instead of after the intro delay, and clearing the code restores the exact no-cheat sequence.

## Task Commits

Each task was committed atomically:

1. **Task 1: Apply a known Game Genie code end to end through the module and restore on disable** - `7f606db` (feat)
2. **Task 2: Bound refusal, index order and slot lifecycle with host tests** - `7196361` (test)
3. **Task 3: Record the private real-ROM published-code confirmation and checkpoint labels** - `c84c440` (docs)

**Plan metadata:** committed separately with this SUMMARY (docs)

## Files Created/Modified

- `libretro/libretro.c` - `GG_ALPHABET`, `gg_nibble`, `gg_decode`, the slot arrays, `cheat_rebuild`, `cheat_warn`, non-empty `retro_cheat_set`/`retro_cheat_reset`, the log query and the load/unload/deinit clearing
- `tests/libretro/libretro_host.c` - `log_printf` and GET_LOG_INTERFACE in `env`, the `--cheats` mode and its synthetic substitution, compare, refusal, ordering and lifecycle cases
- `tests/CMakeLists.txt` - the `libretro.cheats` registration with its work directory and 30-second timeout
- `.planning/workstreams/mmc2/phases/34-compatibility-blockers-and-test-productivity/34-CHEAT-EVIDENCE.md` - the sanitized private real-ROM confirmation and checkpoint label

## Decisions Made

- The adapter parses text and the core substitutes: the adapter includes only `convert.h`, `libretro.h` and `nesturbator.h`, and never a private core header.
- The compact table is rebuilt by scanning index 0 through 15, so the frontend's insertion order cannot change precedence.
- Refusals are one WARN each and leave the previous slot in force; disabling a code is not a refusal and logs nothing.
- The table is host configuration: reset and state load keep it, a cleared table stays cleared across a state load, and load/unload clear it.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 2 - Missing Critical] Clear the adapter slots in retro_init**
- **Found during:** Task 1 implementation
- **Issue:** The plan cleared the slots in `retro_deinit` and on load/unload, but a frontend that called `retro_init` without `retro_deinit` could rebuild stale slots from the previous session into the new instance.
- **Fix:** Clear both slot arrays in `retro_init`, preserving `log_cb` (which `retro_set_environment` sets before `retro_init`).
- **Files modified:** `libretro/libretro.c`
- **Verification:** `libretro.cheats` passes and the full dev workflow passes 706/706.
- **Committed in:** `7f606db` (Task 1 commit)

---

**Total deviations:** 1 auto-fixed (1 missing critical)
**Impact on plan:** No scope change; the extra clearing closes a lifecycle gap in the adapter's own state.

## Issues Encountered

- The only published StarTropics (Europe) Game Genie code (walk through walls) had no observable effect during the boot and attract window without scripted gameplay input. The private confirmation therefore used a published Punch-Out!! (Europe-scope) code, `NNOZAZPE`, which has an immediate visible effect on that real revision. The evidence file records the exact revision label, code and core build.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Plan 05 owns the behaviour-revision bump to 18; this plan's core build records revision 17, and Plan 07 must re-run the same `NNOZAZPE` code on the exact revision-18 candidate.
- Plan 06 owns the README and `.info` prose; no `cheats` capability key was added to `.info`.
- The adapter re-applies codes only through `retro_cheat_set`; the core clears the table on load and unload, so a frontend must set codes after loading content.
- No commercial ROM bytes, saves, captures, hashes or personal paths were committed; every CI fixture is synthetic and owned.

## Self-Check: PASSED

- `libretro/libretro.c`, `tests/libretro/libretro_host.c`, `tests/CMakeLists.txt` and `34-CHEAT-EVIDENCE.md` exist.
- Commits `7f606db`, `7196361` and `c84c440` are ancestors of HEAD.
- `cmake --workflow --preset dev` passed 706/706 in 774.60 seconds, including `libretro.cheats`, `libretro.host`, `libretro.mmc2.parity` and `libretro.serialize`.
