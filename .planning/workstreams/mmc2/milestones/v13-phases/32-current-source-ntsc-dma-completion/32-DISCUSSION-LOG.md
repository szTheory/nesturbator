# Phase 32: Current-source NTSC DMA completion - Discussion Log

> **Audit trail only.** Decisions are captured in `32-CONTEXT.md` — this log
> preserves the alternatives considered.

**Date:** 2026-12-07
**Phase:** 32-current-source-ntsc-dma-completion
**Areas discussed:** implementation seam, compatibility derivation, accuracy
evidence and fixture provenance, qualification and CI timing

---

## Implementation seam

No new user choice was needed: the approved scope requires current-source
re-derivation and evidence before claiming shared causes. Reversible technical
details were decided autonomously.

| Option | Description | Selected |
|--------|-------------|----------|
| Existing bus/APU cycle seams | Start from current read, write, and DMC scheduling paths; keep a fix local unless evidence demonstrates a cross-seam cause. | ✓ |
| General DMA scheduler rewrite | Replace the current synchronous bus-cycle structure. | |

**Decision:** Existing bus/APU cycle seams. This is a reversible investigation
and implementation starting point; the approved scope excludes a general
scheduler rewrite without demonstrated need.

## Compatibility derivation

The owner approved DMA-08 before discussion. No separate version number was
selected: source determines whether serialized bytes change.

| Option | Description | Selected |
|--------|-------------|----------|
| Derive from actual bytes and output | Keep ABI 1; bump behavior revision for changed output; bump state format only if serialized bytes or meanings change; refuse incompatible states without a converter. | ✓ |
| Copy PR #63 identity | Use its state format 6 / behavior revision 14 values. | |

**Decision:** Follow the approved DMA-08 rule; do not inherit the stale
candidate's version numbers.

## Accuracy evidence and fixture provenance

The approved requirements fix the pin, protected controls, and fixture boundary.
No campaign-rule or fixture substitution is in scope.

| Option | Description | Selected |
|--------|-------------|----------|
| Pinned campaign plus owned controls | Rerun the unchanged campaign on the exact candidate; use owned non-ROM wrong-model controls and keep protected input bytes out of Git. | ✓ |
| New campaign pin or committed protected bytes | Change the comparison basis or add protected fixture bytes. | |

**Decision:** Keep the existing pin and provenance; separately record hardware
source, campaign expectation, and core observation.

## Qualification and CI timing

The approved criteria require exact-candidate local and hosted gates. Existing
measurements are a comparison point only.

| Option | Description | Selected |
|--------|-------------|----------|
| Preserve every required gate and measure | Enable the full local campaign, run existing required gates on the exact candidate, and propose CI changes only with safe before/after evidence. | ✓ |
| Remove or skip slow gates | Reduce time by dropping required coverage. | |

**Decision:** Preserve the gates and make no unmeasured optimization.

## Candidate acceptance and historical evidence

After discussion, the owner approved a narrow change because the existing
input-fingerprint gate only allows seven unrelated source paths to differ and
the full-report check requires the fresh report to equal the historical
119/27 report. Those conditions reject both the required DMA source changes and
the required target PASS results.

| Option | Description | Selected |
|--------|-------------|----------|
| Separate candidate qualification inside existing checks | Keep historical fixture bytes, pin, scoreboard, report, and provenance immutable; bind a fresh candidate report to exact source and the unchanged campaign procedure; require five target passes and protected passes; surface non-target row changes. | ✓ |
| Keep current acceptance byte-for-byte | This cannot qualify a corrected candidate or satisfy DMA-05 / QUAL-01. | |
| Replace historical baseline with candidate results | This would erase the historical comparison and violate the approved boundary. | |

**Owner's choice:** Approve the narrow candidate-acceptance addition while
preserving historical evidence and campaign inputs.

## Decided autonomously

[auto] [Implementation seam] — Q: "Where should investigation start?" → Selected: "The existing bus/APU cycle seams and owned C tests" (reversible technical — this starting point is local and cheap to change before code lands).

[auto] [Test placement] — Q: "Where should owned wrong-model controls live?" → Selected: "The existing core and CPU bus C test suites where they fit" (reversible technical — file and helper placement are local test details).

[auto] [CI timing review] — Q: "How should previous timings affect this review?" → Selected: "Use them as a comparison, then measure the exact candidate" (reversible technical — measurement can be repeated without changing required gates).

## The agent's discretion

- Choose exact private helper boundaries and test names within the approved
  scope and compatibility constraints.

## Deferred ideas

- OAM/sprite evaluation, PAL/Dendy, unrelated accuracy rows, consumer/player
  acceptance, and broader title or physical-hardware claims remain outside
  Phase 32.

## Recovery discussion — qualification failure (2026-12-08)

**Trigger:** the full campaign on candidate `ac85db7` passed only DMC DMA Bus
Conflicts; four targets still fail. The owner authorized a fresh bounded
correction cycle and delegated the routine decisions.

**Research (bounded parallel read-only reviews):** three reviewers read the
pinned AccuracyCoin assembly (`6bee919…`, MIT) and the current core.

| Area | Options considered | Selected |
|---|---|---|
| Acceptance oracle | (a) keep injected-state unit oracles; (b) drive the pinned answer keys through the real scheduler | (b) — the injected oracles are self-confirming |
| Keep vs re-derive | (a) keep all 32-01/02 work; (b) keep proven pieces and re-derive the rest | (b) — split decode and overlap structure kept; output-unit cycles, arbiter phase source and abort windows re-derived |
| Reference branch | (a) re-derive from scratch; (b) reuse `a12a79a` as a reference | (b) — stronger oracle, re-verified against the keys, not proof |
| Plan structure | (a) rewrite 32-01/02; (b) new gap-closure plans superseding the wrong parts | (b) — preserve completed records and the halted candidate |

**Decoded failures:** `0x26` = DMA Landing sub-check 9 (one-write-delayed load
must take the 4-cycle put-halt form); `0x0a` = sub-check 2 for the OAM,
explicit-abort and implicit-abort tests (first answer-key group).

**Why the unit oracles passed:** they inject `counter`/`pulse_clock_phase` and
assert the production model, so a real-scheduler error shifts every index
without notice. New oracles must reproduce the exact keys through production
code.

**Decisions:** R-01 acceptance oracle; R-02 keep/re-derive; R-03 per-behavior
correction surface and oracle; R-04 reference branch; R-05 plan structure,
bounds and preserved stops. See [32-CONTEXT.md](32-CONTEXT.md).

**Deferred:** broader DMA/APU accuracy, PAL/Dendy, unrelated rows, performance,
consumer work.

