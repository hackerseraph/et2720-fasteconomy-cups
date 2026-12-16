/*
 * CUPS raster filter for Epson ET-2720 360x180 FastEconomy Monochrome
 * Copyright (c) 2026 hackerseraph (MIT License)
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PAGE_HEADER_SIZE 1796
#define BAND_HEIGHT      180

static void write_u16_le(FILE *out, uint16_t v) {
    uint8_t b[2] = { (uint8_t)(v & 0xff), (uint8_t)((v >> 8) & 0xff) };
    fwrite(b, 1, 2, out);
}

static void write_u32_le(FILE *out, uint32_t v) {
    uint8_t b[4] = {
        (uint8_t)(v & 0xff),
        (uint8_t)((v >> 8) & 0xff),
        (uint8_t)((v >> 16) & 0xff),
        (uint8_t)((v >> 24) & 0xff),
    };
    fwrite(b, 1, 4, out);
}

static uint32_t read_u32_le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static size_t packbits(const uint8_t *in, size_t len, uint8_t *out) {
    size_t i = 0, o = 0;
    while (i < len) {
        size_t run = 1;
        while (i + run < len && run < 128 && in[i + run] == in[i]) {
            run++;
        }
        if (run >= 2) {
            out[o++] = (uint8_t)((257 - run) & 0xff);
            out[o++] = in[i];
            i += run;
        } else {
            size_t lit_start = i;
            size_t lit_len = 0;
            while (i < len && lit_len < 128) {
                if (i + 1 < len && in[i] == in[i + 1]) {
                    if ((i + 2 < len && in[i] == in[i + 2]) || lit_len == 0) {
                        break;
                    }
                }
                lit_len++;
                i++;
            }
            if (lit_len == 0) {
                lit_len = 1;
                i++;
            }
            out[o++] = (uint8_t)(lit_len - 1);
            memcpy(out + o, in + lit_start, lit_len);
            o += lit_len;
        }
    }
    return o;
}

static void emit_job_header(FILE *out) {
    time_t now = time(NULL);
    struct tm tm_now;
    localtime_r(&now, &tm_now);
    uint16_t yr = (uint16_t)(tm_now.tm_year + 1900);

    static const uint8_t ejl[] =
        "\x00\x00\x00\x1b\x01@EJL 1284.4\n@EJL     \n\x1b@\x1b@"
        "\x1b(R\x08\x00\x00REMOTE1";
    fwrite(ejl, 1, sizeof(ejl) - 1, out);

    uint8_t ti[12] = {
        'T', 'I', 0x08, 0x00, 0x00,
        (uint8_t)(yr >> 8), (uint8_t)(yr & 0xff),
        (uint8_t)(tm_now.tm_mon + 1), (uint8_t)tm_now.tm_mday,
        (uint8_t)tm_now.tm_hour, (uint8_t)tm_now.tm_min,
        (uint8_t)tm_now.tm_sec,
    };
    fwrite(ti, 1, sizeof(ti), out);

    static const uint8_t remote_rest[] =
        "PM\x02\x00\x00\x00"
        "DP\x02\x00\x00\x00"
        "SN\x01\x00\x00"
        "MI\x04\x00\x00\x01\x00\x01"
        "US\x03\x00\x00\x00\x01"
        "US\x03\x00\x00\x01\x00"
        "US\x03\x00\x00\x02\x00"
        "US\x03\x00\x00\x04\x00"
        "US\x03\x00\x00\x08\x00"
        "US\x03\x00\x00\x07\x00"
        "FP\x03\x00\x00\x00\x00"
        "DR\x04\x00\x00\x42\x00\x00"
        "PP\x03\x00\x00\x01\x00"
        "\x1b\x00\x00\x00";
    fwrite(remote_rest, 1, sizeof(remote_rest) - 1, out);
}

static void emit_page_setup(FILE *out, uint32_t width_px, uint32_t height_px) {
    static const uint8_t pre[] =
        "\x1b(A\x09\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
        "\x1b(G\x01\x00\x01"
        "\x1b(U\x05\x00\x08\x08\x04\xa0\x05"
        "\x1bU\x00"
        "\x1b(i\x01\x00\x00";
    fwrite(pre, 1, sizeof(pre) - 1, out);

    uint32_t width_180 = width_px / 2;
    fwrite("\x1b(C\x04\x00", 1, 5, out);
    write_u32_le(out, height_px);
    fwrite("\x1b(c\x08\x00", 1, 5, out);
    write_u32_le(out, 0);
    write_u32_le(out, height_px);
    fwrite("\x1b(S\x08\x00", 1, 5, out);
    write_u32_le(out, width_180);
    write_u32_le(out, height_px);

    static const uint8_t post[] =
        "\x1b(K\x02\x00\x00\x01"
        "\x1b(K\x02\x00\x02\x01"
        "\x1b(D\x04\x00\x40\x38\x50\x28"
        "\x1b(m\x01\x00\x11"
        "\x1b(e\x02\x00\x00\x11";
    fwrite(post, 1, sizeof(post) - 1, out);
}

static void emit_job_footer(FILE *out) {
    static const uint8_t footer[] =
        "\x1b@\x1b(R\x08\x00\x00REMOTE1LD\x00\x00\x1b\x00\x00\x00"
        "\x1b@\x1b(R\x08\x00\x00REMOTE1LD\x00\x00JE\x01\x00\x00\x1b\x00\x00\x00";
    fwrite(footer, 1, sizeof(footer) - 1, out);
}

static int pack_row_to_2bpp(const uint8_t *row, uint32_t width_px, uint32_t bpp,
                            int invert, uint8_t *out, uint32_t width_bytes) {
    memset(out, 0, width_bytes);
    int non_zero = 0;
    if (bpp == 8) {
        for (uint32_t x = 0; x < width_px; x++) {
            uint8_t dark = invert ? (uint8_t)(255 - row[x]) : row[x];
            uint8_t q = 0;
            if (dark > 192)      q = 3;
            else if (dark > 128) q = 2;
            else if (dark > 40)  q = 1;
            if (q) {
                out[x >> 2] |= (uint8_t)(q << (6 - 2 * (x & 3)));
                non_zero = 1;
            }
        }
    } else {
        for (uint32_t x = 0; x < width_px; x++) {
            uint8_t bit = (row[x >> 3] >> (7 - (x & 7))) & 1;
            if (bit) {
                out[x >> 2] |= (uint8_t)(3 << (6 - 2 * (x & 3)));
                non_zero = 1;
            }
        }
    }
    return non_zero;
}

static int process_stream(FILE *in, FILE *out) {
    uint8_t magic[4];
    if (fread(magic, 1, 4, in) != 4 ||
        (memcmp(magic, "3SaR", 4) != 0 && memcmp(magic, "2SaR", 4) != 0)) {
        fprintf(stderr, "ERROR: Unsupported CUPS raster magic\n");
        return 1;
    }

    emit_job_header(out);
    int first_page = 1;
    uint8_t hdr[PAGE_HEADER_SIZE];

    while (fread(hdr, 1, PAGE_HEADER_SIZE, in) == PAGE_HEADER_SIZE) {
        uint32_t width  = read_u32_le(hdr + 372);
        uint32_t height = read_u32_le(hdr + 376);
        uint32_t bpp    = read_u32_le(hdr + 388);
        uint32_t bpl    = read_u32_le(hdr + 392);
        uint32_t cspace = read_u32_le(hdr + 400);
        int invert = (cspace == 0);

        if (!first_page) {
            fwrite("\x1b@", 1, 2, out);
        }
        first_page = 0;
        emit_page_setup(out, width, height);

        uint32_t width_bytes = (width + 3) / 4;
        uint8_t *raw_row = malloc(bpl ? bpl : 1);
        uint8_t *band_buf = malloc((size_t)BAND_HEIGHT * width_bytes);
        uint8_t *rle_buf = malloc((size_t)width_bytes * 2 + 16);
        if (!raw_row || !band_buf || !rle_buf) {
            fprintf(stderr, "ERROR: Out of memory\n");
            free(raw_row);
            free(band_buf);
            free(rle_buf);
            return 1;
        }

        uint32_t y = 0, cur_y = 0;
        while (y < height) {
            uint32_t rows = height - y;
            if (rows > BAND_HEIGHT) rows = BAND_HEIGHT;
            int non_empty = 0;

            for (uint32_t r = 0; r < rows; r++) {
                size_t got = fread(raw_row, 1, bpl, in);
                if (got < bpl) {
                    memset(raw_row + got, 0xff, bpl - got);
                }
                if (pack_row_to_2bpp(raw_row, width, bpp, invert,
                                     band_buf + (size_t)r * width_bytes,
                                     width_bytes)) {
                    non_empty = 1;
                }
            }

            if (non_empty) {
                uint32_t dy = y - cur_y;
                if (dy > 0) {
                    fwrite("\x1b(v\x04\x00", 1, 5, out);
                    write_u32_le(out, dy);
                }
                fwrite("\x1b($\x04\x00", 1, 5, out);
                write_u32_le(out, 0);
                fwrite("\x1bi\x00\x01\x02", 1, 5, out);
                write_u16_le(out, (uint16_t)width_bytes);
                write_u16_le(out, (uint16_t)rows);

                for (uint32_t r = 0; r < rows; r++) {
                    size_t rle_len = packbits(
                        band_buf + (size_t)r * width_bytes, width_bytes, rle_buf);
                    fwrite(rle_buf, 1, rle_len, out);
                }
                cur_y = y;
            }
            y += rows;
        }

        free(raw_row);
        free(band_buf);
        free(rle_buf);
        fwrite("\x0d\x0c", 1, 2, out);
    }

    emit_job_footer(out);
    fflush(out);
    return 0;
}

int main(int argc, char **argv) {
    FILE *in = stdin;
    if (argc >= 7 && argv[6][0] != '\0') {
        in = fopen(argv[6], "rb");
        if (!in) {
            perror("fopen");
            return 1;
        }
    }
    int rc = process_stream(in, stdout);
    if (in != stdin) fclose(in);
    return rc;
}
