# Kotl S3 Extreme, ABI 1.1

The card is a DOSBox-X S3 Trio64 variant selected with `machine=kotl_s3_extreme`.
The legacy S3/PCI identity is deliberately retained (5333:8811). VBE OEM and
product strings identify Kotl. Original S3 drivers can still use the legacy
register interface; they do not acquire the new modes or acceleration automatically.

The card defaults to 16 MiB VRAM, exposes HD and explicit 24-bit VESA modes,
and removes the stock 1280x1024 VESA enumeration cap. The existing BIOS mode
table and available VRAM determine which resolutions are listed. Scanline
length queries/changes use the actual packed byte pitch, including at 24 bpp.

## Synchronous drawing registers

Write a DWORD register index to I/O port `0x2E0`, then read/write its DWORD
value at `0x2E4`. Other transfer widths are ignored. Register transactions
must be serialized by guest software. No DMA, guest pointers, interrupts,
command queue or background execution are involved.

| Index | Access | Meaning |
|---|---|---|
| 0 | R | `0x4C544F4B` (KOTL) |
| 1 | R | `0x00010001` (ABI 1.1) |
| 2 | R | Capabilities `0x1ff`: fill, copy, ROP3, patterns, lines, mono, upload, clip, masks |
| 3 | R | Total VRAM bytes |
| 4, 5 | R | BIOS-mode width, height in pixels |
| 6 | R | Current byte pitch |
| 7 | R | Packed pixel depth: 8, 15, 16, 24 or 32; 0 if unsupported |
| 8, 9 | RW | Source X, Y |
| 10, 11 | RW | Destination X, Y |
| 12, 13 | RW | Width, height |
| 14 | RW | Packed fill colour, least significant byte first |
| 15 | W | 1: fill; 2: screen-to-screen SRCCOPY |
| 15 | R | 0: idle (commands complete before OUT returns) |
| 16, 17 | R | Successful fill/copy counters, modulo 2^32 |
| 18 | R | Last command result: 0 success, 1 rejected |
| 19 | R | Visible framebuffer offset in bytes |

Coordinates are unsigned pixel positions relative to the visible framebuffer.
Every rectangle and the complete surface are validated against VRAM before
any write. Invalid commands do not partially draw. Copies work in every
overlap direction. 24-bit colour is BGR; 32-bit is BGRX. The fourth byte is
padding, not alpha blending. Acceleration requires a BIOS-managed packed mode.

## ABI 1.1 drawing extension

Legacy commands 1/2 retain their ABI 1.0 behaviour. New commands at register 15:
3 ROP rectangle, 4 overlap-safe ROP screen blit, 5 line, 6 monochrome expansion,
7 packed-colour upload. Rectangle dimensions are 12/13; line start is 8/9,
endpoint is 10/11 and the final endpoint is excluded. Signed line coordinates
are supported. Clip bounds are left/top inclusive, right/bottom exclusive.

| Index | Access | Meaning |
|---|---|---|
| 20 | RW | 8-bit ROP3 truth table, index `(P<<2)|(S<<1)|D` |
| 21 | RW | Background colour |
| 22 | RW | Flags: bit0 pattern, bit1 transparent mono, bit2 transparent pattern, bit3 opaque styled-line background |
| 23–26 | RW | Clip left, top, right, bottom |
| 27, 28 | RW | Write and read masks |
| 29 | RW | Upload byte stride |
| 30 | R | FIFO bytes used |
| 31 | W | Reset FIFO and overflow latch |
| 32, 33 | RW | Pattern transparency mask low/high; bit63 is top-left pixel |
| 34 | RW | Continuing line phase (16 bits) |
| 35 | RW | Line style: solid, dash, dot, dash-dot, dash-dot-dot (0–4) |
| 36–40 | R | Successful line, mono, upload, pattern and raster-operation counters |
| 64–127 | RW | 8x8 packed colour pattern pixels in screen-aligned order |
| 128 | W | Append DWORD to 64 KiB FIFO, least significant byte first |

Mono uploads are MSB-first bits, foreground/background selected by the bit.
Colour uploads use the current packed pixel format. Reset FIFO before each
upload, append padded DWORDs, and provide the complete stride times height.
Overflow or an incomplete payload rejects the command before drawing. Patterns
repeat at screen coordinates modulo 8; guest software rotates them for brush
origins. An enabled pattern supplies P, otherwise foreground supplies P.
Rectangle S is foreground; blit/upload S is source. The read mask applies to
source and destination operands; the write mask preserves excluded bits.
Counters wrap modulo 2^32. Device state serialization changed; old emulator
save states should be discarded and Windows booted normally after this update.

## Windows driver

`KOTLS3.DRV` 0.2 is a modified GPLv3 WINVBE 1.3 driver. It probes ABI major 1,
all nine capabilities and matching packed layout. It accelerates solid and
pattern fills, screen blits, all ROP3 combinations, clipped/styled lines,
monochrome expansion, colour bitmap uploads and raster-font masks. GDI TrueType
glyph bitmap blits use mono expansion. The backend accepts 8/15/16/24/32-bit
matching modes; Windows integration has been verified at 24/32-bit 1080p.
Set `[WINVBE] KotlAccel=0` for software-reference testing. Software cursors are
excluded around operations; shadow buffering is disabled when accelerated.
Rotation/scaling and incompatible layouts fall back to software. Font layout,
font rasterization, polygon decomposition and stretch resampling remain CPU
work. The virtual engine runs on the host CPU, not Metal. This is a Kotl ABI
extension implementing Trio64-style primitives, not a timing-certified S3 chip.

Changing SYSTEM.INI back to an old S3 driver does not add 1080p32 support to it.
Use the supplied driver.
