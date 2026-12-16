# Epson ET-2720 Fast 180×180 Monochrome CUPS Driver

A lightweight Linux CUPS raster filter (`rastertoet2720fast`) and PPD (`Epson-ET-2720-Fast180.ppd`) for the **Epson EcoTank ET-2720** that prints in **180×180 DPI FastEconomy Monochrome** bidirectional mode over port `9100` (`socket://`).

## Why this exists

Epson's official Linux `epson-inkjet-printer-escpr` (`ESC/P-R`) driver hardcodes `360×360` as its minimum input resolution (`EPS_IR_360X360`) and omits `180×180` FastEconomy mode. On Windows, Epson's driver (`E_WHMMFC.DLL`) uses `@EJL 1284.4` + `REMOTE1` + ESC/P2 (`ESC ( U`, `ESC ( D`, `ESC ( e`, `ESC i` 2bpp PackBits RLE) to print at **180×180** bidirectional speed.

`rastertoet2720fast` implements that exact `180×180` `FastEconomy` monochrome stream natively for CUPS.

## Files

- `rastertoet2720fast` — Python 3 CUPS raster filter (`application/vnd.cups-raster` → `@EJL 1284.4` + `REMOTE1` + `ESC i` 2bpp PackBits RLE at 180×180 DPI, skipping blank bands).
- `Epson-ET-2720-Fast180.ppd` — CUPS PPD configured for `180x180dpi`, `cupsColorSpace 0` (Grayscale), and `Letter` / `Legal` / `A4`.

## Protocol Summary

1. **Job Header:**
   - `@EJL 1284.4` / `@EJL     `
   - `ESC @` `ESC @`
   - `ESC ( R 08 00 00 REMOTE1` (`TI`, `PM`, `DP`, `SN`, `MI`, `US`, `FP`, `DR`, `PP`)
2. **Page Setup:**
   - `ESC ( A`, `ESC ( G 01`, `ESC ( U` (`1/180"` page/vertical, `1/360"` horizontal, `1440` base)
   - `ESC U 00` (Bidirectional), `ESC ( i 00` (MicroWeave off)
   - `ESC ( C`, `ESC ( c`, `ESC ( S` (Page dimensions in `1/180"` units)
   - `ESC ( K` (Monochrome), `ESC ( D` (`14400` base, `v=80`, `h=40`), `ESC ( m 11`, `ESC ( e 00 11` (`FastEconomy`)
3. **Raster Bands (`ESC i`):**
   - `ESC ( v` (vertical offset), `ESC ( $` (horizontal offset)
   - `ESC i 00 01 02 <width_bytes> <rows>` (Black, PackBits RLE, 2bpp)
   - `0D 0C` (CR + FF)
4. **Job Footer:**
   - `ESC @` `REMOTE1` (`LD` / `JE`)

## Installation (CUPS)

```bash
sudo install -m 0755 -o root -g root rastertoet2720fast /usr/lib/cups/filter/rastertoet2720fast
sudo install -m 0644 -o root -g root Epson-ET-2720-Fast180.ppd /usr/share/ppd/Epson-ET-2720-Fast180.ppd

sudo lpadmin -p Service-Counter-Printer -E \
  -v socket://192.168.4.64:9100 \
  -P /usr/share/ppd/Epson-ET-2720-Fast180.ppd \
  -o printer-is-shared=true
```

### Docker (`cups-server`)

Add to your `Dockerfile`:

```dockerfile
COPY rastertoet2720fast /usr/lib/cups/filter/rastertoet2720fast
COPY Epson-ET-2720-Fast180.ppd /usr/share/ppd/Epson-ET-2720-Fast180.ppd
RUN chmod 0755 /usr/lib/cups/filter/rastertoet2720fast \
 && chmod 0644 /usr/share/ppd/Epson-ET-2720-Fast180.ppd
```
