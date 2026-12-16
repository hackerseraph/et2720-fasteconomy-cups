# Epson ET-2720 FastEconomy Monochrome CUPS Driver

A lightweight Linux CUPS raster filter (`rastertoet2720fast`) and PPD (`Epson-ET-2720-Fast180.ppd`) for the **Epson EcoTank ET-2720**, built from scratch for high-speed bidirectional monochrome printing over port `9100` (`socket://`).

## Background

Epson's standard Linux `epson-inkjet-printer-escpr` (`ESC/P-R`) driver has a minimum input resolution of `360×360` DPI and does not expose a `FastEconomy` draft mode for the ET-2720. In practice, the Windows driver's `FastEconomy` monochrome mode (`180` DPI vertical / `360` DPI horizontal) prints significantly faster for invoices, receipts, and text documents.

This project provides a clean-room CUPS raster filter written from scratch in Python 3 so Linux/CUPS print servers can achieve the same high-speed monochrome throughput.

## Files

- `rastertoet2720fast` — Python 3 CUPS raster filter (`application/vnd.cups-raster` → `@EJL 1284.4` + `REMOTE1` + `ESC i` 2bpp PackBits RLE bands, skipping blank bands).
- `Epson-ET-2720-Fast180.ppd` — CUPS PPD configured for `360×180` (`180x180dpi` FastEconomy), `cupsColorSpace 0` (Grayscale), and `Letter` / `Legal` / `A4`.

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

## License

[MIT](LICENSE)
