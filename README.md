# DeWedgeXHCI51ED

Minimal macOS kernel extension workaround for an intermittent USB failure on
Intel PCH xHCI controller `8086:51ed`.

> **AI-generated code:** The code in this repository is AI generated
> (DeepSeek) and is provided with no warranty. It is intentionally small and
> clean so that it can be externally audited.

> **Expectations:** Keep your expectations low — this may not work on your
> machine. Feel free to fork and modify it. I do not plan long-term maintenance
> of this kext, but if issues or pull requests show up I will try to have a
> look at them. Forking is welcome under the GPL.

## The problem

On affected machines, **all USB devices on the Intel PCH xHCI controller can
suddenly stop working at once** — both USB2 devices (USB keyboards/mice and
receivers, Bluetooth, webcam, fingerprint reader, dock USB2 devices) and USB3
devices such as USB storage. The failure is intermittent, can appear from
minutes to about 1.5 hours after boot, and does not recover by itself. A reboot
or a controller PCI power cycle restores USB.

The failure has only been observed with a Lenovo ThinkPad USB-C Dock Gen2
attached.

On this laptop, the dock's USB3/Ethernet and DisplayPort video keep working
because they use a separate controller. macOS logs show USB requests timing
out (`0xe00002d6`) and xHCI Stop Endpoint commands taking about 100 ms instead
of completing promptly.

## Validated on

- **Laptop:** Lenovo ThinkPad L13 Yoga Gen 4 (Intel i5-1335U, Alder Lake-P)
- **Controller:** Intel PCH xHCI `8086:51ed`, subsystem `17aa:50c7`
- **OS:** macOS 26.7.3 (Darwin 25.6.0)
- **Loading:** OpenCore 1.0.8 `Kernel -> Add` from a boot stick

Other controllers and machines are untested and not targeted by default.
**Status: validated on the machine below; untested elsewhere** (see
[Validation so far](#validation-so-far)).

## What it does

The kext sets bit 15 of vendor register `cap+0x81d8` once at boot, leaves all
other bits unchanged, and verifies the readback. It matches only PCI device
`8086:51ed` and runs alongside Apple's own xHCI driver. It does not hook or
patch Apple drivers and has no recovery logic, threads, or sysctls.

This is a **prevention workaround**, not a recovery tool: setting the bit
during an already-active failure does not clear it. The bit is assumed to be
prefetch-related based on research; its exact hardware meaning is undocumented.

## Installation

1. Add `DeWedgeXHCI51ED.kext` to `EFI/OC/Kexts`.
2. Add one entry under `Kernel -> Add`:

   | Key | Value |
   |---|---|
   | `BundlePath` | `DeWedgeXHCI51ED.kext` |
   | `ExecutablePath` | `Contents/MacOS/DeWedgeXHCI51ED` |
   | `PlistPath` | `Contents/Info.plist` |
   | `Arch` | `x86_64` |
   | `Enabled` | `true` |

3. Validate the OpenCore configuration with `ocvalidate` and reboot.

The release zip contains an ad-hoc signed build. The same signed v1.0.0 build
was installed in both the internal ESP and boot stick and booted from the
internal ESP with `DeWedgeStatus=ok`.

To verify after boot:

```sh
kmutil showloaded | grep DeWedge
ioreg -r -n XHCI -l -w 0 | grep DeWedgeStatus
```

Expected: `com.ann0see.DeWedgeXHCI51ED (1.0.0)` is loaded and
`"DeWedgeStatus" = "ok"`.

To remove it, remove the `Kernel -> Add` entry and kext bundle, then reboot.
If the controller is already wedged, reboot or perform a controller PCI power
cycle.

## Technical details

### Register behavior

- On `8086:51ed`, `cap+0x81d8` initially reads `0x00fe0000` (bit 15 clear).
- Setting bit 15 gives `0x00fe8000`; readback verifies the bit is set. No other
  bits were observed to change.
- The bit stayed set across controller D3->D0 recovery and a sleep/wake cycle.
- Setting bit 15 during an active failure did not clear the failure.

### Failure signature observed

- USB transfers on the PCH xHCI stop completing; devices time out with
  `0xe00002d6`, Bluetooth can drop, and USB3 storage can lose enumeration.
- xHCI Stop Endpoint commands still complete with status Success, but take
  about 96-112 ms instead of completing below the ~50 ms slow-command logging
  threshold.
- The controller command ring stays alive, the event ring stays empty and
  draining, ports stay active (U0/PED), and no port link drop is seen.
- The failure persists for hours once active and clears with a controller PCI
  power cycle.
- Triggers vary between devices (for example a fingerprint reader or a 2.4 GHz
  receiver); the individual device is not the common root cause.
- Debian Linux journals from 49 boots on the same machine showed no equivalent
  controller-wedge signature.

### Hypothesis

The bit is assumed to be prefetch-related based on research. Unproven: it may
disable a split/cross-boundary TRB prefetch mode, and a stale or misplaced
prefetched TRB could leave the controller unable to complete USB transfers.
The exact meaning of `0x81d8` bit 15 remains undocumented.

### Related public research

These public references cover similar xHCI prefetch / Stop Endpoint failure
classes; none is a fix for `8086:51ed` on macOS.

- Linux VIA VL805 TRB overfetch quirk (prefetch beyond a ring segment with a
  stale cycle bit): [commit `c133ec0e`](https://github.com/torvalds/linux/commit/c133ec0e5717868c9967fa3df92a55e537b1aead),
  [Bugzilla 215906](https://bugzilla.kernel.org/show_bug.cgi?id=215906),
  [Raspberry Pi issue 4685](https://github.com/raspberrypi/linux/issues/4685).
- Linux 6.13 Stop Endpoint / “HC died” regression from a command-ring link TRB
  cycle bug: [Bugzilla 219824](https://bugzilla.kernel.org/show_bug.cgi?id=219824),
  [fix commit `c7c1f3b`](https://github.com/torvalds/linux/commit/c7c1f3b05c67173f462d73d301d572b3f9e57e3b).
  Different root cause from this controller's stall.
- Linux xHCI PCI quirk table: [xhci-pci.c](https://github.com/torvalds/linux/blob/master/drivers/usb/host/xhci-pci.c).

### Validation so far

- Minimal `DeWedgeXHCI51ED` loads at boot through OpenCore on consecutive
  boots and reports `DeWedgeStatus=ok` with verified readback, including v1.0.0
  booted from the internal ESP.
- A minimal-kext-only soak with bit 15 set at boot ran clean for 11 h 25 min,
  including an ~11 min sleep/wake cycle. The kext stayed loaded with
  `DeWedgeStatus=ok`; no slow Stop Endpoint or enumeration failures occurred.
- During that soak, the known fingerprint-reader timeout loop ran for hours
  and a brief dock USB2 hub reset occurred after moving the dock connector;
  neither triggered the failure.
- An earlier debug-kext soak with bit 15 set ran clean for about 1 h 49 min
  (longer than the previous observed maximum of about 93 min) and ended with a
  reboot.

### Kext design

- Matches `IOPCIDevice` directly with `IOPCIPrimaryMatch = 0x51ed8086`, a
  unique `IOMatchCategory`, and `IOProbeScore = -1000` so it starts alongside
  Apple's XHCI driver.
- Maps PCI BAR0, performs one read-modify-write of offset `0x81d8`, then reads
  it back to verify bit 15.
- Default PCI IDs can be overridden at build time with `PCI_VENDOR_ID` and
  `PCI_DEVICE_ID` (for example `PCI_DEVICE_ID=0x7a60 ./build.sh`). Only use
  this for controllers known to share the same register layout.

## Build

Requirements: macOS with Xcode command-line tools and
[MacKernelSDK](https://github.com/acidanthera/MacKernelSDK).

```sh
git clone --depth 1 https://github.com/acidanthera/MacKernelSDK.git
./build.sh
```

To use MacKernelSDK from another location, set `SDK=/path/to/MacKernelSDK`.
Output: `out/DeWedgeXHCI51ED.kext`.

## Safety notes

- This is not a general xHCI fix. By default it only matches `8086:51ed`, and
  changing the PCI IDs is only safe for controllers known to use the same
  register layout.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Security notes are in
[SECURITY.md](SECURITY.md).

## License

GPL-3.0-or-later. See [LICENSE](LICENSE).
