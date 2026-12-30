# Building Kotl S3 Extreme

The emulator source is at the repository root; the Win16 driver source is
in this directory under `winvbe/`. Tests are under `tests/`.

Patches also apply to these exact upstream commits:

- DOSBox-X `468fb44ad41c7a7a93b1ecac0ca826d992a20eef`
- WINVBE `aca0a2c602f393c73e80c328ceea1a1f67ceda41`

This Mac has Xcode command line tools, autoconf, automake, pkg-config,
libpng, libslirp, glib, gettext, pcre2 and i686-w64-mingw32-gcc installed.
NASM 2.16.03 and SDL2 2.32.10 were built into a private workspace prefix.
Open Watcom's ARM64 macOS host binaries (`armo64`) built the 16-bit driver.

## Emulator

After unpacking SDL2, configure/build/install it into a local `PREFIX`:

```sh
./configure --prefix="$PREFIX" --disable-shared --enable-static
make -j8
make install
```

In the DOSBox-X source directory:

```sh
./autogen.sh
PATH="$PREFIX/bin:$PATH" SDL2_CONFIG="$PREFIX/bin/sdl2-config" \
CPPFLAGS="-I/opt/homebrew/include" LDFLAGS="-L/opt/homebrew/lib" \
./configure --enable-sdl2 --disable-sdlnet --enable-libslirp \
  --disable-libfluidsynth --disable-mt32 --disable-freetype \
  --disable-printer --disable-x11
make -j8
```

The result is `src/dosbox-x`. The app bundles libpng, libslirp, glib,
gettext's libintl and pcre2 dylibs, rewrites their load paths to
`@executable_path/lib/`, and ad-hoc signs them. SDL2 is statically linked.
Bundled-library versions: libpng 1.6.59, libslirp 4.9.1, glib 2.88.0,
gettext 1.0, pcre2 10.47. Consult the license notices and upstream releases
for the corresponding library sources. macOS frameworks are system components.

## Driver and helper

Download/extract the official portable Open Watcom snapshot from
https://github.com/open-watcom/open-watcom-v2/releases/tag/Current-build .
Set `WATCOM` to its root, and add NASM to PATH. `SRC/owenv.sh` includes the
macOS ARM64/Intel host directories as well as the original host directories.

```sh
cd winvbe/SRC
export WATCOM=/absolute/path/to/watcom
sh drv/build.sh
python3 -m pip install pefile
sh vxd/build.sh
```

Copy `drv/obj/winvbe.drv` as **KOTLS3.DRV** and `vxd/obj/winvbe.386` as
**WINVBE.386**. Only the display driver has the new Kotl acceleration backend;
the helper is the existing WINVBE helper, rebuilt with a 32-bit `time_t` setting
for this MinGW toolchain. The existing WIN31 compatibility VDD/grabbers are
included in the source snapshot/package.

## Tests

`tests/engine_test.cpp`: compile with Clang C++14, the DOSBox-X `include/`
directory, and `-fsanitize=address,undefined`; run the resulting host executable.

`tests/vbetest.c`: Open Watcom large-model DOS executable, 386 instructions;
run inside the modified emulator. It writes `C:\VBETEST.TXT`.

`tests/kotltest.c`: Open Watcom large-model Windows executable, `-zW`, Windows
3.x target; use as a temporary shell in an isolated Windows copy. It writes
`C:\KOTLTEST.TXT`, then exits Windows. It verifies screen resolution/depth,
pixel readback and hardware counters. The test deliberately draws on the
screen and exits Windows; do not run it in a session with unsaved work.

`install.py` is the macOS-side driver installer and rollback helper. Its
rollback validation checked byte-for-byte recovery of overwritten files and
removal of files created by installation. Program Manager groups are also
backed up for display-change icon conversion.

## Program Manager group compatibility

`progman_groups.py` validates PMCC group checksums and offsets, estimates
converted icon storage, and splits only groups that exceed a 60,000-byte
budget. The original files remain intact. Per-item working-directory, hotkey,
and minimize tags follow their items, with corrected item indexes.

Run `python3 tests/test_progman_groups.py` from this contribution directory
for synthetic parser, splitting, idempotence and installer-rollback tests.
`tests/grpcheck.c` is a Win16 integration probe for an isolated Windows copy.
Its `C:\GRPCHECK.CFG` lists expected group names followed by `|` and their
shortcut count; it verifies group windows load without conversion warnings,
then exits Windows. It must not be used in a session with unsaved work.

File format references:
- https://www.betaarchive.com/wiki/index.php/Microsoft_KB_Archive/86334
- https://legacyupdate.net/kb/article/66504/inf-group-file-format-for-windows-program-manager-version-3.0

## Expanded raster and display tests

Compile `tests/raster_test.cpp` and `tests/viewport_test.cpp` with Clang C++11
or newer, `-Iinclude -fsanitize=address,undefined`, from the DOSBox-X root.
Run both executables. `tests/acceltest.c` is a Win16 large-model test (Open
Watcom, Windows 3.x, `-zW`); use the DOS-compatible name ACCTEST.EXE. Run as
shell in an isolated Windows copy at Depth=24 and Depth=32, each with
KotlAccel=1 then 0. It writes ACCEL.TXT and a 768x576 24-bit ACCEL.BIN capture
and exits Windows. Compare the complete captures, not just counters.
`tests/displaycheck.c` is an interactive Win16 native-resolution border and
fine-line checker. Close the emulator after testing. Neither test belongs in
a working Windows session with unsaved files. See tests/VALIDATION-0.2.txt.
