# Nesturbator NTSC provider profile

This is the provider-side contract for the first qualified route: a public C
consumer running the permitted DABG NROM scenario through Nesturbator's
installed library package. The machine-readable facts are in
[provider-ntsc.json](provider-ntsc.json); its checker compares those facts with
the public header, NTSC clock/sample arithmetic, the DABG guide digest, and an
optional installed-runtime report.

## Package and release identity

The library archive installs this guide, [the gameplay guide](nrom-gameplay.md)
and [the machine profile](provider-ntsc.json) under `docs/`. It also installs
[`THIRD-PARTY-NOTICES.md`](../THIRD-PARTY-NOTICES.md) at the archive root and
the verbatim DABG license at `docs/licenses/DABG-ZLIB-LICENSE.txt`.

Read the semantic version from the installed
`NESTURBATOR_VERSION_MAJOR`, `NESTURBATOR_VERSION_MINOR` and
`NESTURBATOR_VERSION_PATCH` macros and the `Version` field in
`lib/pkgconfig/nesturbator.pc`; they must agree. For a published package,
confirm that version against its Release Please tag, download the
`provider-ntsc-release.json` asset from that same GitHub release, and verify
its release source, archive identities, provider profile, DABG scenario, rights
and passing exact-candidate, resulting-main, Release Please PR and
release-source CI identities. Candidate and Release Please records bind the
actual PR merge ref and successful latest run attempt, including job timings
that prove the attempt completed before merge.
Pin the receipt asset's SHA-256 from the
release metadata alongside the library archive digest. The asset is attached
before publication and is part of the immutable release; it is not a file in
the source tag or component archive. The profile's `candidate-only`/`pending`
fields record its prepublication qualification and remain unchanged in the
package. The separate receipt is the publisher binding.

The qualified compatibility values are ABI 1, behavior revision 25 and native
state format 12. Those are separate fields. A state-format version does not
identify the library's semantic version or its ABI.

## Route admission and lifecycle

Create an instance with a zeroed, size-tagged `nesturbator_config` and the
current ABI. All three allocator hooks set to NULL select the C library's
allocator; otherwise both allocation and free callbacks must be supplied.
`nesturbator_get_version()` reports the loaded library's semantic version, ABI
and behavior revision; compare it with the header when a shared library may
differ from the one used at compile time. Destroy the instance through the
matching API. Memory is allocated at create and cartridge load, not while
frames run.

For this route, call `nesturbator_load_cartridge()`, query the effective NTSC
region with `nesturbator_get_region()`, and get its cadence from
`nesturbator_get_info()`. The base loader takes no host preference. It
requires NES 2.0 timing byte 12 to be zero, or legacy iNES bytes 8 through 15
to be zero, alongside its other mapper and layout checks. Installed gameplay
checks exercise the base loader with valid NTSC metadata and verify refusal
of PAL, multi-region, Dendy and reserved timing metadata while an active
game continues. The qualified content is the manifest-pinned NTSC DABG
NROM-256 image with 32 KiB PRG ROM and CHR RAM. The regional loader has a
separate admission contract.

A successful load establishes the cartridge. Reset is a soft console reset;
unload removes the cartridge. A malformed or unsupported replacement returns
`NESTURBATOR_ERR_CARTRIDGE` and leaves the active session unchanged. A
successful later load replaces it. With no cartridge the core supplies its
test pattern and silence using NTSC timing; this does not qualify a game.

All public structs are size-tagged. Initialize input structs by zeroing the
whole struct, then setting `size` and documented fields. Null pointers, bad
sizes, invalid arguments, unsupported content, or undersized output buffers
return their documented status before changing emulation state. The selected
scenario checks that a refused replacement leaves the already loaded DABG
instance able to continue with the expected state and output.

The read-only version and info queries write nothing for a NULL output or a
zero size tag; otherwise they write at most the struct size supported by that
library. `nesturbator_get_palette()` copies at most 512 entries; a NULL output
or zero count is a no-op, and NULL or unloaded instances select the NTSC
palette. Setting invalid input returns an error without changing the instance.
Reset is a soft reset between frames; it does
not advance `frame_number`, though its seven CPU cycles contribute to
cumulative ticks. Unload releases the cartridge. The API's detailed status and
field contracts remain canonical in the [public header](../include/nesturbator.h)
and [API guide](api.md).

## Frame, input, video, and audio contract

The host supplies two independent logical controller masks, one per port; the
core does not map keyboards, gamepads, or physical devices. The eight button
bits are A, B, Select, Start, Up, Down, Left, and Right. The most recently set
pair is sampled at the beginning of each successful `nesturbator_run_frame()`
call. Calls are synchronous and ordered. Each successful call advances
`frame_number` once. Instructions finish across a requested frame boundary,
so a crossing instruction cannot mix input masks and the next input is
sampled only by the next call.

`ticks` is cumulative emulated time in half-master-clock periods. It includes
soft-reset cycles and instruction or DMA overshoot; it is not a fixed delta per
call. The nominal NTSC frame interval is 714732 ticks and its exact frame rate
is 39375000/655171 frames per second. Hosts can schedule against that fraction;
the profile does not qualify a fixed pacing policy.

The host provides storage for 256×240 `uint16_t` pixels, with a pitch of at
least 256 pixels. These are native palette values, not RGB: bits 0–5 hold the
palette index, bits 6–8 hold raw emphasis, and bits 9–15 are zero. The separate
`nesturbator_get_palette()` conversion returns up to 512 XRGB8888 entries for
the NTSC palette. Hash native pixels before any host display conversion.

Audio is mono signed 16-bit PCM at exactly 48000/1 samples per second. For
NTSC, the source uses 352/315000 samples per tick and 714732 nominal ticks per
frame, or 10482736/13125 nominal samples per frame. The zero-phase integer
accumulator carries its remainder between calls, yielding 798 or 799 samples
per NTSC frame. Reserve capacity for 799 samples and read `audio_count` only
after `NESTURBATOR_OK`. A NULL audio pointer is accepted only with zero
capacity; zero capacity does not discard output needed for the frame. No other regional audio cadence is qualified by this route.

Pitch below 256 or audio capacity below the next frame's exact sample count
returns `NESTURBATOR_ERR_BUFFER_TOO_SMALL` before state changes. On success,
video, audio count, frame number, and cumulative ticks describe that call. A
JAM returns `NESTURBATOR_STOP_JAM`, leaves the instance latched and does not
write frame output fields; neither caller buffer is a valid frame result.

## Scenario evidence and storage boundary

The DABG source, manifest ROM identity, rebuilt linker map, RAM predicate,
input recipe, native pixel response, and non-silent PCM window are documented
in [the gameplay qualification](nrom-gameplay.md). The recurring
`install.gameplay` check rebuilds a consumer from the public header, moves the
installed package, discards the old consumer build, and resolves and links
only against the moved prefix. The positive report is paired with no-input
and Start-only controls, refusal continuation, and buffer-boundary checks.
The profile checker binds its scenario field to the SHA-256 of that guide; the
final candidate record also binds the profile and scenario digests to one
source identity.

Battery-backed game RAM and machine snapshots are different interfaces. The
core owns the exposed save-RAM span; the host owns durable file I/O and content
identity. A returned RAM pointer remains valid through reset, state load, and a
refused replacement; it ends at unload, a successful later load, or destroy.
The save-generation counter tracks CPU writes reaching the enabled RAM span;
host writes through that pointer do not count. The selected NROM has no save
span. A save state is a whole-machine snapshot with its own format version;
the host owns the byte buffer and file storage. This DABG scenario establishes
neither battery restart behavior nor snapshot interoperability.

## Limits

This upstream package contract does not establish a LibFuturo installation,
host frontend, audio playback, physical pacing, PAL consumer route, browser,
device, Playstead, hardware, battery restart, machine-state interchange, or
broad mapper/title qualification. Existing downstream evidence remains bound
to the exact older source it observed. The profile says what this provider
offers and what the qualified DABG evidence exercises; the consumer owns its
host integration and play-session acceptance.
