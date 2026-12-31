# Security and safety notes

This kext performs one read-modify-write of vendor register `cap+0x81d8` on the
Intel `8086:51ed` xHCI controller and verifies the readback. It does not hook
or patch Apple drivers and does not alter other controllers.

If it misbehaves, remove it from OpenCore `Kernel -> Add` and reboot, or
recover the controller with a PCI D3->D0 power cycle. Report issues without
including private machine identifiers or raw private logs.
