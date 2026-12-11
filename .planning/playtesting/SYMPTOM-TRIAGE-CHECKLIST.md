# Symptom triage checklist

**Provenance:** prepared 2026-12-10 from the owner-supplied cross-project
advice, verified against this repository. This is a one-session investigation,
not a milestone. It does not change v15's approved scope and does not restart
any historical attempt.

**Goal:** classify four owner-reported symptoms as **core behavior**, **adapter
conversion**, **host pacing** or **original game behavior** before any source
change. The result decides whether a core fix, an adapter fix, a host setting
or no action is justified.

**Time:** one bounded session, about 30–45 minutes. No cheat or warp support
exists; use the game's own routes.

## Before you start

Use the installed released core (v0.1.22) and the normal library. Record:

- Core: `nesturbator_libretro.dylib` display version `0.1.22`
- Host: RetroArch version, video driver, audio driver, VSync setting, refresh
  rate, docked or handheld
- Content: exact title and region
- Whether a second core (for example Mesen or Nestopia) is available for the
  same scene

Keep private paths, saves, states, captures and identifiers out of Git.

## Baseline (5 minutes)

Play **Super Mario Bros. 3** or **Contra** for a few minutes. This is the
known-good control. Note any pacing or audio issue here first; a symptom that
also appears on the control is a host or environment issue, not a title bug.

## Four probes

| # | Title and scene | What to look for | Why this scene |
|---|---|---|---|
| 1 | **Mega Man 3** — a crowded room and a damage sequence (the reported region is near the stage-select line above Shadow Man; Top Man descent/falls show a reported seam) | Slowdown, input lag, audio stutter; whether the output FPS stays near 59.97 while the game still feels slow | Distinguishes game-side computation slowdown from core frame pacing. **Status 2026-12-10:** owner still sees the slowdown; a public longplay shows the same, so it is classified as likely original game-side slowdown, not a core fault. |
| 2 | **Shatterhand** — first stage, the reported left/right disturbance and the drifting line | A line that drifts down and wraps; tearing; brief music interruption | The drifting line is a presentation/tearing candidate, not proof of a core overflow. **Status 2026-12-10:** the owner still sees it when moving. No Shatterhand-specific line-glitch thread found on GameFAQs, Reddit or NESdev; the general scanline-split line is standard NES behavior. Still open pending a native-frame or second-core comparison. **2026-12-10:** the owner did not notice the line in a public longplay around 2:25; not conclusive, and the second-core check is deferred. |
| 3 | **Marble Madness** — the race-introduction text box, then the timer | Legibility, flicker, wrong tiles, a moving boundary, timer outline shape and colour | Mid-frame rendering probe; the timer outline may be original behavior |
| 4 | **Audio tearing** — any title with sustained music (for example Mario 3) | Whether the tear occurs with this core only, and whether it tracks load or VSync | Separates audio scheduling from host contention |

## Classification

For each symptom, answer these in order:

1. **Does the same symptom appear with a second core on the same host and
   scene?**
   - Yes → original game behavior or host pacing. Do not change the core.
2. **Does it appear only with nesturbator?**
   - Compare the native frame (runner or a native-size capture) with the
     adapter's converted output.
   - Native frame differs → **core behavior**.
   - Native frame matches but the adapter output differs → **adapter
     conversion**.
   - Pixels match and only timing or cadence differs → **host pacing**.
3. **Is the symptom unchanged by VSync, audio driver or a quieter host?**
   - No → host pacing.
   - Yes → keep it as a core or adapter candidate and record it.

## Record

Write one dated note in `.planning/playtesting/` with:

- Date, core identity, host/frontend/input context
- Title, region, reached scene, access method
- Expected behavior (hardware or reference) versus observed
- Classification and the evidence that supports it
- What remains uncertain

A short clip or screenshot is useful locally; keep raw media out of Git.
Record only the sanitized observation and the mechanism.

## What this does not establish

A casual session is finite smoke evidence, not a hardware oracle or a
compatibility percentage. It does not qualify full-game play, persistence,
latency or performance. It classifies the four named symptoms only.

## References

- [Scene playlist](SCENE-PLAYLIST.md) — exact scenes, known original quirks
  and reference cards.
- [Postmortem](POSTMORTEM.md) — the four symptoms and prior limits.
- [Automation direction](AUTOMATION.md) — how a confirmed defect becomes a
  bounded regression.
