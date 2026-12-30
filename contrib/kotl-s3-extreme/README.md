# Kotl S3 Extreme

Experimental S3 Trio64-compatible virtual card for DOSBox-X. Select
`machine=kotl_s3_extreme`; the card defaults to 16 MiB VRAM and exposes HD
24/32-bit VESA modes. ABI.md describes synchronous host-side rectangle fills
and overlap-safe screen copies.

The modified GPLv3 WINVBE source is in `winvbe/`. Build `KOTLS3.DRV` as
described in BUILD.md. Windows 3.11 enhanced-mode tests passed at
1920x1080 in 24-bit and 32-bit colour, including accelerated fills/copies
and pixel readback. Other GDI operations use software.

Known application caveat: Program Manager may show an icon-conversion
memory warning with large existing groups at 32 bpp. Back up groups before
changing display drivers. This experimental fork is not a certified driver.

Imported DOSBox-X upstream revision: 468fb44ad41c7a7a93b1ecac0ca826d992a20eef.
WINVBE upstream revision: aca0a2c602f393c73e80c328ceea1a1f67ceda41.

DOSBox-X remains GPL-2.0-or-later; the separately built WINVBE driver is
GPL-3.0. Preserve the respective copyright and license notices.
