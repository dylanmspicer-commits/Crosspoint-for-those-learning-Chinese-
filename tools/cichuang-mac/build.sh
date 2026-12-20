#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
app="$work/Cichuang.app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
plutil -lint Info.plist
cp Info.plist "$app/Contents/"
for arch in arm64 x86_64; do
  xcrun swiftc -swift-version 5 -target "$arch-apple-macos13.0" -O Reader.swift \
    -framework AppKit -framework WebKit -framework CoreBluetooth -framework CryptoKit -o "$work/$arch"
done
exe="$app/Contents/MacOS/Cichuang"
xcrun lipo -create "$work/arm64" "$work/x86_64" -output "$exe"
xcrun lipo -verify_arch arm64 x86_64 "$exe"
codesign --force --sign - "$app"
codesign --verify --strict "$app"
"$exe" --self-test
ditto -c -k --keepParent "$app" Cichuang-Mac.zip
