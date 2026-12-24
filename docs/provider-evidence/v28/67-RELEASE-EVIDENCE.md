# v28 release verification

[Published v0.1.55](https://github.com/szTheory/nesturbator/releases/tag/v0.1.55) on 2026-12-24 from `8e5eea24386821d6f9d64197fb11a2be4189f6ed`. The tag resolves to that commit on main. The source version and release manifest both read 0.1.55. The [release run](https://github.com/szTheory/nesturbator/actions/runs/51673260316) passed its required checks and published all 20 assets. The provider receipt agrees with the tag, source and archive checksums.

The macOS ARM runner printed `nesturbator-run 0.1.55`. The six library headers report patch 55, ABI 1, behaviour revision 31 and state format 16. All six libretro information files report display version 0.1.55. The matching archives passed their ZIP integrity checks and the published SHA-256 comparisons.

## Successful release jobs

- release-please
- preflight
- ci / changes
- ci / hygiene
- ci / session-controls (ubuntu-24.04)
- ci / asan
- ci / vector-inventory
- ci / nofp (ubuntu-24.04)
- ci / session-controls-hosts (macos-15)
- ci / retroarch-e2e
- ci / nofp (ubuntu-24.04-arm)
- ci / build (ubuntu-24.04, ci, ci-build, linux, x64)
- ci / build-hosts (windows-2025, ci-msvc, windows, x64)
- ci / build (ubuntu-24.04-arm, ci, ci-build, linux, arm64)
- ci / build-hosts (macos-15, ci, ci-build, macos, arm64)
- ci / build-hosts (windows-11-arm, ci-msvc, windows, arm64)
- ci / build-hosts (macos-15-intel, ci, ci-build, macos, x64)
- ci / hash-equality
- ci / hash-equality-hosts
- ci / CI required
- publish
- Release required

## Downloaded assets

| Asset | SHA-256 |
|---|---|
| SHA256SUMS | `30d4f578fa2a4bcb5f1bdee7a1dc351081da04a3293dc5fb661ecf668e4308a1` |
| nesturbator-0.1.55-library-linux-arm64.zip | `a9b3565957240ef966ac580e175cd1364e1541d8c22cb179b5d5a64d5787011b` |
| nesturbator-0.1.55-library-linux-x64.zip | `8b4df27b3f1b9a9af675eab246a983d0e0f9663091cb70a3bf3646feafc48339` |
| nesturbator-0.1.55-library-macos-arm64.zip | `0cb1c138fcb16fad2b8a922efb21e3a96025e9b91f968c9fda3ed0d45f6142fd` |
| nesturbator-0.1.55-library-macos-x64.zip | `14a7f7ba6923eaee0cd9b00804d3ff0108d3808bdbb4a42bf0fae54dfcd8e41b` |
| nesturbator-0.1.55-library-windows-arm64.zip | `3cc51c5c741e30820301260c5685598e62b886b6ef2760d950fd400c5e820feb` |
| nesturbator-0.1.55-library-windows-x64.zip | `3d4af4f9c9707af8e7e1c7eb99a2d7c6ba0337cbdf1b7862972fa875f4ac808a` |
| nesturbator-0.1.55-libretro-linux-arm64.zip | `a53390fd7b7c7ab9a1ee9402aff5a840e9b63cc5bc4fde8a790a248ca7307ada` |
| nesturbator-0.1.55-libretro-linux-x64.zip | `631c6a644b257b3f721084e17dedc484d72e71ced89025c1c48929c2a8ba900f` |
| nesturbator-0.1.55-libretro-macos-arm64.zip | `5371c78b118b0e2a40c4833948aa312c1771eba634d4e94065f437c28bbb68f1` |
| nesturbator-0.1.55-libretro-macos-x64.zip | `4b626cbffd8b2f76d05c182a31bf692c5e99c808a2793e11d52f57886a2b30b5` |
| nesturbator-0.1.55-libretro-windows-arm64.zip | `4aa9ed885c70ba730b561ba793edb9ab42ff062bc3a30e5ede48645e2710c867` |
| nesturbator-0.1.55-libretro-windows-x64.zip | `02c866beaae70038559c08e5abec31621336a6bef9b530cf4b3f05f7e6c734d7` |
| nesturbator-0.1.55-runner-linux-arm64.zip | `a66a78dce4a0e9bd2a373f4e00f58c3d1f2d14b6e02dbc6aa8b4031afc276ca7` |
| nesturbator-0.1.55-runner-linux-x64.zip | `51dcbee673b7fc453d559fa11eaf4fc72bd047e122923716ab8acd650d27d42c` |
| nesturbator-0.1.55-runner-macos-arm64.zip | `81514803d7081b3572f2b7640ed3e05119625bec6458a720673846ef8bc1bc5d` |
| nesturbator-0.1.55-runner-macos-x64.zip | `96e0bc1672d625adc4b7543803dbc5a2df76feb6a2faa2a7eb93f11991c10a35` |
| nesturbator-0.1.55-runner-windows-arm64.zip | `3c90b36a818636faba00012dfa5bc61c465a759294be043b0b211632d18eed13` |
| nesturbator-0.1.55-runner-windows-x64.zip | `1fedaf5b288b2b4668c3d8b1ef3870a7c2a11d39c53b83d9032857d7ea10be9b` |
| provider-ntsc-release.json | `d4c95a8541002d5fcd769515c69a8f83610a087bbe3ef3d203ad5d5cbcac0e6d` |

## Phase 67 closeout

[PR #202](https://github.com/szTheory/nesturbator/pull/202) merged as `43f27655252bb1c687f5b191dfb3325d3a054961` after [required CI](https://github.com/szTheory/nesturbator/actions/runs/51678946506) passed. [Main CI](https://github.com/szTheory/nesturbator/actions/runs/51679731920) and the [release workflow](https://github.com/szTheory/nesturbator/actions/runs/51679731938) passed. The release commit remains an ancestor of main. The version file, release manifest, public header and libretro information file match the tag. v0.1.55 remains the latest release.
