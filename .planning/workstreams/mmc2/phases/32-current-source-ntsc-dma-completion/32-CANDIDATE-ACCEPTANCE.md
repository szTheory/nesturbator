# Phase 32 candidate acceptance

Plan 32-04 adds a separate acceptance route for a fresh AccuracyCoin report
while leaving every historical artifact and the original validators
byte-identical. The route is implemented in
`tests/cmake/accuracycoin_candidate.cmake` with closed controls in
`tests/cmake/accuracycoin_candidate_controls.cmake`. The existing
`accuracycoin.activation` test now invokes the candidate entry, and the closed
candidate controls run inside the existing `accuracycoin.input_fingerprint`
entry. No CI lane, fixture, dependency or campaign input changed.

## Why the historical validator is no longer applied to the live tree

The historical validator in `tests/cmake/accuracycoin_input_fingerprint.cmake`
proves that a tree equals the pinned historical observation. Phase 32
legitimately changes `src/bus.c`, `src/apu.c`, `src/internal.h`,
`src/state.c` and `include/nesturbator.h`, so asserting current-equals-history
would be false. The original validator and its fixed hash claims are retained
unchanged; they are authenticated as immutable evidence rather than re-run
against the candidate. The candidate route proves current-source qualification
independently.

## Inputs

Production (`accuracycoin.activation`) passes:

| Input | Meaning |
|---|---|
| `SOURCE_DIR` | exact checkout root; also the build-input fingerprint root |
| `RUNNER`, `CONFORMANCE` | existing test executables |
| `NEW_ROM`, `OLD_ROM` | admitted fixture paths (bytes are never copied) |
| `SCOREBOARD` | canonical same-pin baseline scoreboard |
| `BASELINE_METADATA` | historical baseline metadata |
| `OLD_SCOREBOARD`, `MIGRATION` | old-pin protected rows and mapping |
| `FULL_ENABLED` | `NESTURBATOR_ACCURACYCOIN_FULL` |
| `FULL_REPORT` | fresh campaign `report.tsv` |
| `CANDIDATE_IDENTITY` | optional supplied full commit; must match the checkout |
| `CANDIDATE_DISPOSITIONS` | explicit non-target delta dispositions |

The controls call the same functions with synthetic report/metadata text and an
injected checkout identity. They never copy ROM bytes, use the network, or run
a campaign.

## Immutable historical artifacts

Authenticated by SHA-256 before any historical claim is trusted. These digests
were recorded before Plan 32-04 edited anything and are not repinned:

| Artifact | SHA-256 |
|---|---|
| `tests/accuracy/input-binding-v1.json` | `f6c0632ac0e5c6f188718ec809803a359ea3a150aa35893f7604ff69fea5a0d2` |
| `tests/accuracy/baseline-metadata.txt` | `e48e15e7203c0eef96281cb545f0f487f9b716168570918a5ba8d80209c0e65b` |
| `tests/accuracy/scoreboard.txt` | `059d7c7558bd9f4785ab384c589f04e16f330ef3ba477393a8492b59e086dbbf` |
| `tests/accuracy/migration.tsv` | `01f743da5015402ebb5e1d24110753cc0cb3e8d9db220c7c5c8209e811f197a7` |
| `tests/accuracy/old-673ef-scoreboard.txt` | `7a394b78803770cbde2ff047c9bfe0b21226d1c97e8d378e0f322b8754b7b9a4` |
| `tests/accuracy/old-673ef-metadata.txt` | `88196fb2fbf495761ba5060664e88f0ff8cef3f1cfbdc231ef6563fcf3d4dcb0` |
| `tests/cmake/accuracycoin_activation.cmake` | `1aa7319a403e7accdca82c649c7c9f17a585fe93230a72a05e87c7cf3ed6d430` |
| `tests/cmake/accuracycoin_input_fingerprint.cmake` | `67a45231e4538276f452ace4d925fa1d25480c460ac3ef0424c8fd579c31a8fe` |
| `tests/roms/manifest.txt` | `e56a6b2cde320a3c4b5315904b9d4dd99cefc7edf80292ed3f81fc5c008b850d` |

The historical binding is then checked for internal consistency: schema, the
fixed 56-input manifest digest `78822a…`, the manifest row count and closure
(57 paths with `src/mapper_mmc2.c`), the reviewed current-input map, the exact
six-entry registration array, the recorded checker digests, the pinned source
identity and dirty reason. The baseline metadata must retain its schema, pin,
inventory and scoreboard counts, page/frame budgets and the `behaviour_revision
9` observation. The canonical scoreboard must retain 146 sorted rows with
119 PASS / 27 FAIL / 5 DRAW, the five targets as measured failures, and the
protected guard rows passing. The migration mapping must map exactly 17
old-pin PASS rows to same-pin PASS keys and keep the three DMA guards.

## Fresh candidate evidence

`accuracycoin_candidate_validate_evidence` requires:

- A regular `report.tsv` and `metadata.txt`, plus the canonical scoreboard.
- Metadata schema `report_schema=1`, `inventory_schema=1`, `mode=campaign`,
  `rom_pin=6bee919529289c555803b612b8c9e4f7eaaeeabb`, the pinned ROM and
  inventory digests, and `source_dirty=0`.
- `source_revision` is a 7–40 character hex prefix of the full 40-hex checkout
  identity. The full identity is retained separately and is never inferred from
  the prefix.
- `build_inputs_sha256`/`build_inputs_count` equal the freshly computed
  `accuracycoin_compute_input_fingerprint(SOURCE_DIR)`. A stale report from a
  different tree fails.
- `campaign_report_sha256` equals the actual report bytes. The historical report
  digest `56ebd0…` is never accepted for a candidate.
- Unchanged policy: `input_start_policy` is the exact cold-boot/page-header
  sequence; budgets are 32 boot, 5 navigation, 1800 execution, 41503 total;
  pages launched, start-attributed and completed are 22; observed and terminal
  scored rows are 146; `trustworthy_observation=1` and
  `infrastructure_verdict=complete`.
- The report header and 10-field rows; 146 unique scored rows plus five separate
  DRAW rows; every scored row is terminal (`pass`/`fail`/`skip`/`not-run`),
  attempted (`observed=1`, non-empty attempt id), with `0xNN` raw and a positive
  frame count; no timeout.
- All 22 pages are attributed.
- Every scored key exists in the canonical baseline, and metadata status totals
  match the report.
- All five target rows PASS and every protected same-pin PASS key (17
  migration-mapped rows plus `DMA + $4015 Read`, `Misaligned OAM DMA` and
  `INC $4014`) remains PASS.
- Every non-target status/raw/frame change is enumerated in a complete delta
  table and requires an explicit disposition line
  (`<key>\t<disposition>`). Changed totals are never auto-accepted; protected
  PASS changes cannot be waived.

## Failure modes (all fail closed)

Missing/irregular inputs; changed immutable artifact bytes; a malformed or
unsorted historical manifest; a mismatched manifest digest, closure, pin,
count, checker digest or registration array; a malformed or duplicate metadata
row; a missing field; a wrong pin/ROM/inventory digest; a dirty or mismatched
source identity; an ambiguous source prefix; a stale build fingerprint; a
mismatched report digest; changed navigation/frame/time policy; an untrustworthy
observation; a malformed report row; a duplicate, missing or unknown row; an
unattributed page; a timeout or non-terminal scored row; a target failure; a
lost protected PASS; an undispositioned non-target change; and a malformed
disposition row.

## Parser controls versus campaign evidence

The closed controls synthesize report and metadata text and prove the parser and
policy logic. They are not emulator campaign evidence. Only a fresh
`accuracycoin.campaign` run on the exact clean checkout produces qualification
evidence; Plan 32-05 performs that run and records dispositions. Plan 32-04 does
not run the campaign.

## Preserved registration

The registered test name `accuracycoin.activation`, its 90-second timeout, the
`accuracycoin_full_report` fixture requirement, the 370-second
`accuracycoin.campaign` registration and its exact collection arguments are
unchanged. `accuracycoin.input_fingerprint` keeps its 30-second timeout and now
authenticates history and runs the closed candidate controls. The full-enabled
path requires the fresh fixture; the non-full development/sanitizer path
authenticates history and the current build inputs without claiming
qualification.

## Plan 32-05 qualification result: the route rejects an under-qualified candidate

Plan 32-05 ran the production route on the exact clean candidate
`ac85db7c42f60749bdd18d854bd81803022f84f4`. The full campaign produced a fresh
report with `source_dirty=0`, `behaviour_revision=13`, build-input digest
`f5e810fc60c428de4e5f5e0ecf75ceaf83fb5a80d1a6bfbe83cb59869010ed79`
(count 57), 22/22 pages, 146 terminal scored rows, five distinct DRAW rows,
**120 PASS / 26 FAIL**, and report digest
`91980401de0cf06e8768004482e20b37a7839e0dc1a4cf2b22527ee9f8802ea7`.

The production `accuracycoin.activation` test failed closed with:

```
AccuracyCoin candidate report failed qualification:
  candidate target did not pass: accuracycoin/DMA Landing on Write
```

This is the route working as intended. It authenticated the immutable history,
bound the report to the actual build inputs and the actual report bytes,
verified full row coverage and the protected union (20/20 PASS), and then
refused the candidate because four of the five required targets still fail:
`DMA Landing on Write` (fail 0x26), `DMC DMA + OAM DMA` (fail 0x0a),
`Explicit DMA Abort` (fail 0x0a) and `Implicit DMA Abort` (fail 0x0a). Only
`DMC DMA Bus Conflicts` passes (0x01). The six non-target page-13 frame-only
deltas are dispositioned in `build/ci/accuracycoin/full/dispositions.tsv`.

The route did not accept a stale report, a dirty tree, a mismatched digest or
changed totals. It correctly blocks qualification until the product behavior
is corrected. See `32-QUALIFICATION.md` for the full evidence and the
recommended next action (reopen the owning DMA plans; do not start Plan 32-06).

## Plan 32-12 requalification result: the route accepts the corrected candidate

Plan 32-12 ran the production route on the exact clean corrected candidate
`1ce3401faf06bd6fd55384bb38082424ce015c43`. The fresh campaign produced a
report with `source_dirty=0`, `behaviour_revision=16`, build-input digest
`7bdda14bb8c827f3cab0bc4b7e4c9870f513987ffa0cbee2ea1a5e94c61aebe2` (count
57), 22/22 pages, 146 terminal scored rows, five distinct DRAW rows,
**124 PASS / 22 FAIL**, and report digest
`6b8a8b82e2e66bdf209ffb791b832e1f5d59daab9805d294cd190790694f2fc2`.

The production `accuracycoin.activation` test passed:

```
702/702 Test #197: accuracycoin.activation ......... Passed 0.08 sec
```

The route authenticated the immutable history, bound the report to the actual
build inputs and the actual report bytes, verified full row coverage and the
protected union (20/20 PASS), and accepted the candidate because all five
required targets now pass:

- `DMA Landing on Write` — pass / 0x01 / 128
- `DMC DMA + OAM DMA` — pass / 0x01 / 46
- `DMC DMA Bus Conflicts` — pass / 0x01 / 46
- `Explicit DMA Abort` — pass / 0x01 / 46
- `Implicit DMA Abort` — pass / 0x09 / 46

Nine non-target rows changed frames only; status and raw are unchanged. Each is
dispositioned in `build/ci/accuracycoin/full/dispositions.tsv` and recorded in
`32-QUALIFICATION.md`. No non-target status or raw changed, so the route did
not accept changed totals or a waived protected PASS.

The first workflow attempt failed closed for two evidence-plumbing reasons,
not product reasons: a stale `ppu.sprites` phase fixture (repaired in
`1ce3401`) and a dispositions file whose description text contained semicolons
that CMake's `file(STRINGS)` split into malformed list items (rewritten as
build output). The corrective retest passed 702/702 with the package step
complete. The route never accepted the stale or malformed evidence.
