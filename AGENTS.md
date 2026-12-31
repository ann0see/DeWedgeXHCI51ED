# AGENTS.md

## Scope and hard constraints

- This repo is a tiny x86_64 macOS kext for Intel PCH xHCI `8086:51ed`: at boot it performs one read-modify-write of `cap+0x81d8` bit 15, leaves other bits unchanged, and verifies readback. It is prevention only and does not recover an active stall.
- Validated only on a ThinkPad L13 Yoga Gen 4 (i5-1335U) with a Lenovo ThinkPad USB-C Dock Gen2 attached. Do not claim support for other machines/controllers or generalize beyond `8086:51ed` without hardware evidence.
- The stall affects all USB devices on the PCH xHCI (USB2 and USB3 storage), not just USB2. It has only been observed with that dock attached; do not add claims about behavior without the dock.
- Keep the kext minimal: no hooks, binary patches, threads, sysctls, recovery logic, or extra register writes. Use braces on all control blocks and keep code readable and easy to audit.
- Bit 15 is assumed to be prefetch-related based on research; label it unproven/hypothesis. Do not add raw private captures to docs.
- Keep the AI-generated (DeepSeek)/no-warranty block and the low-expectations/no-maintenance/forking block near the top of README.
- State timing as durations only (for example `11 h 25 min soak`); never add absolute dates, years, or clock times.
- Never commit serials, UUIDs, MAC addresses, real names, raw boot arguments, or private logs. Link only public references, never private findings/notes.
- License is GPL-3.0-or-later; new files need SPDX headers. Keep README user-facing: problem first, validated device second, technical details later.

## Build and verification

- Requires macOS with Xcode command-line tools and MacKernelSDK (not vendored). From repo root: `git clone --depth 1 https://github.com/acidanthera/MacKernelSDK.git` then `./build.sh` (or `SDK=/path/to/MacKernelSDK ./build.sh`). Output: `out/DeWedgeXHCI51ED.kext`; the script lints the plist, ad-hoc signs, and verifies the signature.
- x86_64 only; the build links `libkmodc++`/`libclang_rt.cc_kext.a` when present. Do not add another architecture or change `-mmacosx-version-min=13.0` casually.
- Keep `CFBundleShortVersionString`, `CFBundleVersion`, the version string passed to `KMOD_EXPLICIT_DECL` in `src/info.c`, and the expected `(x.y.z)` line in README in sync.
- Info.plist matching is boot-tested: `IOProviderClass=IOPCIDevice`, `IOPCIPrimaryMatch=0x51ed8086`, unique `IOMatchCategory`, `IOProbeScore=-1000`, `IOPCIFamily 2.9`, `com.apple.kpi.* 23.0.0`. Changing provider/matching/dependencies requires a new boot test.
- Local checks: `plutil -lint out/DeWedgeXHCI51ED.kext/Contents/Info.plist`, `lipo -info out/DeWedgeXHCI51ED.kext/Contents/MacOS/DeWedgeXHCI51ED | grep -q x86_64`, `codesign --verify --verbose=1 out/DeWedgeXHCI51ED.kext`.
- Runtime verification needs the test machine's OpenCore stick and a reboot: `kmutil showloaded | grep DeWedge` and `ioreg -r -n XHCI -l -w 0 | grep DeWedgeStatus` should show the expected version and `"ok"`. Do not modify the internal ESP, boot stick, or reboot/load debug kexts without explicit owner approval.

## CI, git, and release

- CI (`.github/workflows/ci.yml`, `macos-26`) builds, lints, verifies x86_64/signature, greps docs for private data, and uploads artifact `DeWedgeXHCI51ED-kext`. The artifact zip has `Contents/` at its root; wrap it in `DeWedgeXHCI51ED.kext/` before zipping a release asset.
- Release assets must come from the CI artifact, not a local build. Current stable release is `v1.0.0` with `DeWedgeXHCI51ED-1.0.0.zip`; release notes record binary/Info/zip SHA-256 and the CI commit/run. Do not leave stale release assets.
- Never force-push, amend pushed commits, or rewrite `main` history, and do not move existing release tags. Add normal commits on top of `main`; if a release asset must change, create a new version/tag instead.
- After pushing, check CI with `gh run watch <id> --exit-status` and confirm the downloaded artifact hashes before claiming a release update.
