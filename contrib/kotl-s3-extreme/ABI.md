# Kotl S3 Extreme, ABI 1.0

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
| 1 | R | `0x00010000` (ABI 1.0) |
| 2 | R | Capabilities: bit 0 solid fill, bit 1 overlap-safe copy |
| 3 | R | Total VRAM bytes |
| 4, 5 | R | BIOS-mode width, height in pixels |
| 6 | R | Current byte pitch |
| 7 | R | Packed pixel depth: 8, 16, 24 or 32; 0 if unsupported |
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

## Windows driver

`KOTLS3.DRV` is a modified GPLv3 WINVBE 1.3 driver. It probes the ABI and mode
layout, uses the host engine for solid PATCOPY fills and screen-to-screen
SRCCOPY, and retains WINVBE's software GDI paths for other operations.
The backend is active at 24/32 bpp. Software cursors are excluded around GDI
operations by the existing driver. The shadow buffer is disabled when the
backend activates. Rotation/scaling and incompatible layouts use software.
This is emulated hardware acceleration: rendering is performed by DOSBox-X
on the host CPU, not through the Mac's Metal GPU.

Changing SYSTEM.INI back to an old S3 driver while continuing to use this
card does not make that S3 driver support 1080p32. Use the supplied driver.
