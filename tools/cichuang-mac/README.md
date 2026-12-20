# 词窗 Mac client

This optional client connects the matching private dictionary to the X4 Pro reading-history preview.
The dictionary, books and user data are absent from the repository and build artifacts.

## Start on macOS 13 or newer

1. Extract the Mac artifact and its inner ZIP. Move Cichuang.app to Applications.
2. Open it and select the matching Mandarin-Dictionary-WiFi.html when asked. The app checks the
   file digest and keeps a copy in Application Support. An adjacent matching file is picked up automatically.
3. Use Reading → Books to read locally. See the [X4 Pro setup](../../docs/dictionary.md#x4-pro-reading-history-preview)
   for the opt-in firmware and pairing instructions.
4. Close the window to leave the client running. Use the 词 menu to reopen it or quit.

The application is ad-hoc signed for testing. It has no Developer ID or Apple notarization.
The web view keeps its own local data. Move reading history with an exported backup.
The Mac client only loads the matching dictionary revision. Update the digest in Reader.swift
when distributing a new version together with a new offline file.

## Build

With Apple developer tools installed, run `bash build.sh` from this directory.
It compiles a universal Mac binary, checks the signature and runs a short launch test.
That test does not access Bluetooth. Test pairing, reconnects, file import and sleep on real hardware.
