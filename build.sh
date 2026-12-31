#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 ann0see
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

ROOT_DIR=$(cd -- "$(dirname -- "$0")" && pwd)
SDK=${SDK:-"$ROOT_DIR/MacKernelSDK"}
OUT=${OUT:-"$ROOT_DIR/out"}
NAME=DeWedgeXHCI51ED
KEXT_NAME="$NAME.kext"
KEXT_PATH="$OUT/$KEXT_NAME"

if [[ ! -d "$SDK/Headers" || ! -f "$SDK/Library/x86_64/libkmod.a" ]]; then
	echo "error: MacKernelSDK not found at '$SDK'" >&2
	echo "clone it there or pass SDK=/path/to/MacKernelSDK" >&2
	exit 1
fi

ARCH_FLAGS=(-arch x86_64 -mmacosx-version-min=13.0)
COMMON_FLAGS=(
	"${ARCH_FLAGS[@]}" -mkernel -nostdinc -fno-builtin -fno-common
	-DKERNEL -DKERNEL_PRIVATE -DDRIVER_PRIVATE -DAPPLE -DNeXT
	-I"$SDK/Headers" -Wall -Wextra -Wno-unused-parameter -Os
)
CXX_FLAGS=(-std=gnu++17 -fapple-kext -fno-rtti -fno-exceptions)
if [[ -n "${PCI_VENDOR_ID:-}" ]]; then
	CXX_FLAGS+=("-DDEWEDGE_VENDOR_ID=$PCI_VENDOR_ID")
fi
if [[ -n "${PCI_DEVICE_ID:-}" ]]; then
	CXX_FLAGS+=("-DDEWEDGE_DEVICE_ID=$PCI_DEVICE_ID")
fi

SDKROOT=$(xcrun --show-sdk-path 2>/dev/null || true)
RESDIR=$(xcrun clang -print-resource-dir 2>/dev/null || true)
KMODCXX=()
if [[ -n "$SDKROOT" && -f "$SDKROOT/usr/lib/libkmodc++.a" ]]; then
	KMODCXX=(-lkmodc++)
fi
CCKEXT=(-lcc_kext)
if [[ -n "$RESDIR" && -f "$RESDIR/lib/darwin/libclang_rt.cc_kext.a" ]]; then
	CCKEXT=("$RESDIR/lib/darwin/libclang_rt.cc_kext.a")
fi

WORK_DIR=$(mktemp -d)
trap 'rm -rf "$WORK_DIR"' EXIT
cp "$ROOT_DIR"/src/* "$WORK_DIR"/
cd "$WORK_DIR"

xcrun clang "${COMMON_FLAGS[@]}" -c info.c -o info.o
xcrun clang++ "${COMMON_FLAGS[@]}" "${CXX_FLAGS[@]}" -c "$NAME.cpp" -o "$NAME.o"

mkdir -p "$KEXT_NAME/Contents/MacOS"
cp Info.plist "$KEXT_NAME/Contents/"
xcrun clang++ "${ARCH_FLAGS[@]}" -mkernel -nostdlib \
	-Xlinker -kext -Xlinker -export_dynamic \
	info.o "$NAME.o" "$SDK/Library/x86_64/libkmod.a" \
	"${KMODCXX[@]}" "${CCKEXT[@]}" \
	-o "$KEXT_NAME/Contents/MacOS/$NAME"

strip -x "$KEXT_NAME/Contents/MacOS/$NAME"
plutil -lint "$KEXT_NAME/Contents/Info.plist" >/dev/null
codesign --force --sign - --timestamp=none "$KEXT_NAME" >/dev/null
codesign --verify --verbose=1 "$KEXT_NAME" 2>&1 | sed 's/^/  /'

rm -rf "$KEXT_PATH"
mkdir -p "$OUT"
cp -R "$KEXT_NAME" "$OUT/"
echo "built: $KEXT_PATH"
shasum -a 256 "$KEXT_PATH/Contents/MacOS/$NAME"
