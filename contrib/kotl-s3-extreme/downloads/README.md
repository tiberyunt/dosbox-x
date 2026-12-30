# Kotl 0.2 experimental downloads

`dosbox-x-kotl-0.2-macos-arm64.zip` contains the macOS ARM64 app, named
`dosbox-x.app`, with bundled libraries and license notices. It is locally
ad-hoc signed. The launcher defaults to `$HOME/Documents/dos`; set the
`KOTL_DOS_DIR` environment variable when launching from a terminal to change
that folder. Settings are in Contents/Resources/kotl.conf.

`driver/` contains the built Win3.1 enhanced-mode driver and helper files.
Use the installer in the parent directory after placing these files in its
`driver/` folder. Exit Windows before installing. The parent README, ABI.md,
BUILD.md and vendored `winvbe/` tree provide documentation and complete driver
source. The whole repository provides the corresponding modified emulator
source. Original Windows and Netscape files are not included.

Native 1080p24/32 GDI tests passed; the user reported a Netscape 4.08 GPF whose
trigger/module has not yet been identified. This build remains experimental.
