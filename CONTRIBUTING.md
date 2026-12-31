# Contributing

- Keep the scope strictly to `8086:51ed`; do not generalize to other
  controllers without hardware evidence.
- Do not include serial numbers, UUIDs, MAC addresses, real names, raw boot
  arguments, or unredacted private captures.
- Build with `./build.sh` and ensure `plutil -lint` and `codesign --verify`
  pass.
- Code is licensed GPL-3.0-or-later; new files should carry SPDX headers.
