# LibFuturo consumer note: Nesturbator v0.1.22 pin refresh

**Prepared:** 2026-12-10 by the Nesturbator session, from the published release
and receipt. Self-contained; the receiving LibFuturo session should verify the
release assets and receipt before changing its pin.

## Exact release identity

- Release: **v0.1.22**, published 2026-12-10
- Source commit: `bc93e10eea639a21732eeb914ecd99bfeaadd5c0`
- Compatibility: **ABI 1 / behaviour revision 17 / state format 7**
- Assets: 20 (18 archives, `SHA256SUMS`, `provider-ntsc-release.json`)

macOS arm64 library archive:

```
https://github.com/szTheory/nesturbator/releases/download/v0.1.22/nesturbator-0.1.22-library-macos-arm64.zip
SHA-256 4ff1a6779e7fc1baa71adcc6d5e4126bb175ea0b7706f7a69060b0bfd1bee5a3
```

Release-bound receipt:

```
https://github.com/szTheory/nesturbator/releases/download/v0.1.22/provider-ntsc-release.json
SHA-256 fd999f5d9ab71a38eb2363f511e5ba61797a41e82bc26608724f605dae14b0bd
```

## What changed since v0.1.20

LibFuturo's current pin is the receipt-bound **v0.1.20** (behaviour revision
10 / state format 4). Since then Nesturbator shipped:

- v13 complete NTSC DMA accuracy (v0.1.21)
- v14 bounded OAM evaluation accuracy (v0.1.22)
- the documented three-dot `$2001` render-enable effect delay

The public ABI is unchanged. **State format 7 refuses formats 1–6** under the
existing no-converter policy, so snapshots written by v0.1.20 will not load in
v0.1.22. Battery RAM is a separate format and is not affected by this rule.

## What LibFuturo needs to do

1. Update `cmake/NesturbatorReleasePackage.cmake` from `0.1.20` to `0.1.22`
   (version, archive name, build directory and header-identity message).
2. Update `cmake/NesturbatorReleaseReceipt.cmake` assertions:
   - release version `0.1.22`, release tag `v0.1.22`
   - `compatibility abi` = 1
   - `compatibility behaviour_revision` = 17
   - `compatibility state_format` = 7
3. Re-run the relocated public-consumer and installed-player checks against the
   exact package and receipt. Keep the existing generated-fixture and
   claim-ladder limits; do not treat qualification as title compatibility.
4. Decide the snapshot policy: adopting state 7 invalidates v0.1.20 snapshots.
   If existing player snapshots must keep loading, document that break or keep
   those saves on the v0.1.20 route. Nesturbator does not provide a converter.

## What is missing on the Nesturbator side

Nothing for the provider path. The proposed runtime state-format/capability
query and typed cartridge-refusal sub-reason are **not committed**; v15
explicitly forbids public API/ABI changes. If LibFuturo needs those, request
them as a separate consumer-contract scope rather than assuming they ship with
v0.1.22.

The pin refresh and player acceptance remain LibFuturo-owned. Nesturbator will
not change LibFuturo files.
