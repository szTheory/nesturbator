# Smoke observation: Marble Madness timer font (2026-12-10)

**Core:** nesturbator v0.1.22, release source `bc93e10`, ABI 1 / behaviour
revision 17 / state format 7.
**Host:** Steam Deck, ES-DE → RetroArch (Flatpak) → nesturbator core.
**Content:** Marble Madness (USA).
**Scene:** first race, timer at the top of the screen.

## Observation

The owner reports that the timer fonts render correctly now. In a follow-up
check, the owner reports the race-introduction text box also looks good with no
issues.

## Prior context

The 2026-10-30 baseline questioned the timer glyphs: the native close-up showed
blue edging and a small opening in the digit 4, and the reference video shows
outlined timer digits. The race-introduction text box was not separately
accepted.

## What this establishes

A positive ordinary-play smoke signal for this exact scene on the released
v0.1.22 core. It is the first owner-reported positive result on the specific
timer-font concern.

## What it does not establish

- Causal attribution to a particular change. The v0.1.22 core includes v13 DMA
  accuracy, v14 OAM accuracy and the documented three-dot `$2001` render-enable
  delay; this observation does not isolate which one matters.
- The race-introduction text box, full-game play, persistence, performance or
  broad title/board compatibility.
- A reference-frame comparison. The owner's report is a play observation, not a
  hardware oracle.

## Next

Optionally compare the timer against the reference frame and check the
race-introduction text box. Keep private captures and paths out of Git.
