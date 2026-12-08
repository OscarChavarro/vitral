// A baseline JPEG writer (ITU-T T.81) written for the least code: RGB rows are converted to YCbCr (JFIF), kept
// without subsampling, transformed by a separable floating point DCT, quantized by the example tables of Annex K
// scaled by the quality as libjpeg scales them, and Huffman coded with the example tables of Annex K. Rows are
// encoded eight at a time as they are given.
#include "jpeglib.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace {

const double PI = 3.14159265358979323846;
const double SQRT1_2 = 0.70710678118654752440;
const int ZIGZAG_TO_NATURAL[64] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21,
    28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61,
    54, 47, 55, 62, 63};

// Annex K.1, natural order
const unsigned char LUMINANCE_QUANTIZATION[64] = {
    16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56,
    14, 17, 22, 29, 51, 87, 80, 62, 18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92,
    49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99};
const unsigned char CHROMINANCE_QUANTIZATION[64] = {
    17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99, 24, 26, 56, 99, 99, 99, 99, 99,
    47, 66, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99};

// Annex K.3: code counts by length, then the symbols
const unsigned char DC_LUMINANCE_COUNTS[16] = {0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0};
const unsigned char DC_CHROMINANCE_COUNTS[16] = {0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0};
const unsigned char DC_SYMBOLS[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
const unsigned char AC_LUMINANCE_COUNTS[16] = {0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7d};
const unsigned char AC_LUMINANCE_SYMBOLS[162] = {
    0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71,
    0x14, 0x32, 0x81, 0x91, 0xa1, 0x08, 0x23, 0x42, 0xb1, 0xc1, 0x15, 0x52, 0xd1, 0xf0, 0x24, 0x33, 0x62, 0x72,
    0x82, 0x09, 0x0a, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x34, 0x35, 0x36, 0x37,
    0x38, 0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59,
    0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x83,
    0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3,
    0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3,
    0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xe1, 0xe2,
    0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa};
const unsigned char AC_CHROMINANCE_COUNTS[16] = {0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77};
const unsigned char AC_CHROMINANCE_SYMBOLS[162] = {
    0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71, 0x13, 0x22,
    0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xa1, 0xb1, 0xc1, 0x09, 0x23, 0x33, 0x52, 0xf0, 0x15, 0x62, 0x72, 0xd1,
    0x0a, 0x16, 0x24, 0x34, 0xe1, 0x25, 0xf1, 0x17, 0x18, 0x19, 0x1a, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x35, 0x36,
    0x37, 0x38, 0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58,
    0x59, 0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a,
    0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a,
    0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba,
    0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda,
    0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa};

// The code and its length for each symbol of a table (Annex C)
struct JpegHuffmanCode {
    unsigned short codes[256];
    unsigned char lengths[256];

    void build(const unsigned char *counts, const unsigned char *symbols) {
        memset(lengths, 0, sizeof(lengths));
        int code = 0;
        int index = 0;
        for (int length = 1; length <= 16; length++) {
            for (int i = 0; i < counts[length - 1]; i++) {
                codes[symbols[index]] = (unsigned short)code;
                lengths[symbols[index]] = (unsigned char)length;
                index++;
                code++;
            }
            code <<= 1;
        }
    }
};

}

struct JpegEncoderState {
    FILE *file;
    int quality;
    unsigned char quantization[2][64];
    JpegHuffmanCode dc[2];
    JpegHuffmanCode ac[2];
    double cosines[8][8];
    unsigned char *rows;
    int rowsHeld;
    int predictors[3];
    unsigned int bitBuffer;
    int bitCount;
};

namespace {

void putByte(JpegEncoderState *state, int value) {
    fputc(value, state->file);
}

void putUint16(JpegEncoderState *state, int value) {
    putByte(state, (value >> 8) & 0xFF);
    putByte(state, value & 0xFF);
}

void putBits(JpegEncoderState *state, unsigned int bits, int count) {
    for (int i = count - 1; i >= 0; i--) {
        state->bitBuffer = state->bitBuffer << 1 | ((bits >> i) & 1U);
        if (++state->bitCount == 8) {
            putByte(state, (int)state->bitBuffer);
            if (state->bitBuffer == 0xFF) {
                putByte(state, 0);
            }
            state->bitBuffer = 0;
            state->bitCount = 0;
        }
    }
}

// The last byte is filled with 1 bits
void flushBits(JpegEncoderState *state) {
    if (state->bitCount > 0) {
        putBits(state, 0x7F, 8 - state->bitCount);
    }
}

void putHuffmanTable(JpegEncoderState *state, int kind, const unsigned char *counts, const unsigned char *symbols) {
    int total = 0;
    for (int i = 0; i < 16; i++) {
        total += counts[i];
    }
    putByte(state, kind);
    for (int i = 0; i < 16; i++) {
        putByte(state, counts[i]);
    }
    for (int i = 0; i < total; i++) {
        putByte(state, symbols[i]);
    }
}

void putHeaders(JpegEncoderState *state, int width, int height) {
    static const unsigned char JFIF[16] = {0xFF, 0xE0, 0, 16, 'J', 'F', 'I', 'F', 0, 1, 1, 0, 0, 1, 0, 1};
    putUint16(state, 0xFFD8);
    for (int i = 0; i < 16; i++) {
        putByte(state, JFIF[i]);
    }
    putByte(state, 0);
    putByte(state, 0);
    putUint16(state, 0xFFDB);
    putUint16(state, 2 + 2 * 65);
    for (int table = 0; table < 2; table++) {
        putByte(state, table);
        for (int k = 0; k < 64; k++) {
            putByte(state, state->quantization[table][ZIGZAG_TO_NATURAL[k]]);
        }
    }
    putUint16(state, 0xFFC0);
    putUint16(state, 17);
    putByte(state, 8);
    putUint16(state, height);
    putUint16(state, width);
    putByte(state, 3);
    for (int component = 0; component < 3; component++) {
        putByte(state, component + 1);
        putByte(state, 0x11);
        putByte(state, component == 0 ? 0 : 1);
    }
    putUint16(state, 0xFFC4);
    putUint16(state, 2 + 2 * (1 + 16 + 12) + 2 * (1 + 16 + 162));
    putHuffmanTable(state, 0x00, DC_LUMINANCE_COUNTS, DC_SYMBOLS);
    putHuffmanTable(state, 0x10, AC_LUMINANCE_COUNTS, AC_LUMINANCE_SYMBOLS);
    putHuffmanTable(state, 0x01, DC_CHROMINANCE_COUNTS, DC_SYMBOLS);
    putHuffmanTable(state, 0x11, AC_CHROMINANCE_COUNTS, AC_CHROMINANCE_SYMBOLS);
    putUint16(state, 0xFFDA);
    putUint16(state, 12);
    putByte(state, 3);
    for (int component = 0; component < 3; component++) {
        putByte(state, component + 1);
        putByte(state, component == 0 ? 0x00 : 0x11);
    }
    putByte(state, 0);
    putByte(state, 63);
    putByte(state, 0);
}

int category(int value) {
    int magnitude = value < 0 ? -value : value;
    int bits = 0;
    while (magnitude > 0) {
        bits++;
        magnitude >>= 1;
    }
    return bits;
}

// The value's bits: negative values as their one's complement (F.1.2.1)
unsigned int valueBits(int value, int bits) {
    return (unsigned int)(value < 0 ? value - 1 : value) & ((1U << bits) - 1U);
}

void encodeBlock(JpegEncoderState *state, const double *samples, int component) {
    int table = component == 0 ? 0 : 1;
    const unsigned char *quantization = state->quantization[table];
    int quantized[64];
    for (int v = 0; v < 8; v++) {
        for (int u = 0; u < 8; u++) {
            double sum = 0.0;
            for (int y = 0; y < 8; y++) {
                for (int x = 0; x < 8; x++) {
                    sum += samples[y * 8 + x] * state->cosines[u][x] * state->cosines[v][y];
                }
            }
            double coefficient = 0.25 * (u == 0 ? SQRT1_2 : 1.0) * (v == 0 ? SQRT1_2 : 1.0) * sum;
            double scaled = coefficient / quantization[v * 8 + u];
            quantized[v * 8 + u] = (int)(scaled < 0.0 ? scaled - 0.5 : scaled + 0.5);
        }
    }
    const JpegHuffmanCode &dc = state->dc[table];
    const JpegHuffmanCode &ac = state->ac[table];
    int difference = quantized[0] - state->predictors[component];
    state->predictors[component] = quantized[0];
    int bits = category(difference);
    putBits(state, dc.codes[bits], dc.lengths[bits]);
    putBits(state, valueBits(difference, bits), bits);
    int run = 0;
    for (int k = 1; k < 64; k++) {
        int value = quantized[ZIGZAG_TO_NATURAL[k]];
        if (value == 0) {
            run++;
            continue;
        }
        while (run > 15) {
            putBits(state, ac.codes[0xF0], ac.lengths[0xF0]);
            run -= 16;
        }
        bits = category(value);
        int symbol = run << 4 | bits;
        putBits(state, ac.codes[symbol], ac.lengths[symbol]);
        putBits(state, valueBits(value, bits), bits);
        run = 0;
    }
    if (run > 0) {
        putBits(state, ac.codes[0], ac.lengths[0]);
    }
}

// The eight rows held, as a row of blocks; pixels past the right edge repeat the last column
void encodeRows(JpegEncoderState *state, int width) {
    double samples[3][64];
    for (int blockX = 0; blockX < width; blockX += 8) {
        for (int y = 0; y < 8; y++) {
            for (int x = 0; x < 8; x++) {
                int column = blockX + x < width ? blockX + x : width - 1;
                const unsigned char *pixel = state->rows + ((size_t)y * width + column) * 3;
                double r = pixel[0];
                double g = pixel[1];
                double b = pixel[2];
                samples[0][y * 8 + x] = 0.299 * r + 0.587 * g + 0.114 * b - 128.0;
                samples[1][y * 8 + x] = -0.168735892 * r - 0.331264108 * g + 0.5 * b;
                samples[2][y * 8 + x] = 0.5 * r - 0.418687589 * g - 0.081312411 * b;
            }
        }
        for (int component = 0; component < 3; component++) {
            encodeBlock(state, samples[component], component);
        }
    }
}

void scaleQuantization(JpegEncoderState *state, int quality) {
    quality = quality <= 0 ? 1 : quality > 100 ? 100 : quality;
    int scale = quality < 50 ? 5000 / quality : 200 - quality * 2;
    for (int i = 0; i < 64; i++) {
        long luminance = ((long)LUMINANCE_QUANTIZATION[i] * scale + 50) / 100;
        long chrominance = ((long)CHROMINANCE_QUANTIZATION[i] * scale + 50) / 100;
        state->quantization[0][i] = (unsigned char)(luminance < 1 ? 1 : luminance > 255 ? 255 : luminance);
        state->quantization[1][i] = (unsigned char)(chrominance < 1 ? 1 : chrominance > 255 ? 255 : chrominance);
    }
}

}

void
jpeg_create_compress(j_compress_ptr cinfo) {
    jpeg_error_mgr *err = cinfo->err;
    memset(cinfo, 0, sizeof(*cinfo));
    cinfo->err = err;
    cinfo->encoder = new JpegEncoderState();
    jpeg_set_defaults(cinfo);
}

void
jpeg_stdio_dest(j_compress_ptr cinfo, FILE *file) {
    cinfo->encoder->file = file;
}

void
jpeg_set_defaults(j_compress_ptr cinfo) {
    jpeg_set_quality(cinfo, 75, TRUE);
}

void
jpeg_set_quality(j_compress_ptr cinfo, int quality, boolean) {
    scaleQuantization(cinfo->encoder, quality);
}

void
jpeg_start_compress(j_compress_ptr cinfo, boolean) {
    JpegEncoderState *state = cinfo->encoder;
    int width = (int)cinfo->image_width;
    if (state->file == nullptr || width <= 0 || cinfo->image_height == 0 || cinfo->image_height > 65535 ||
        width > 65535 || cinfo->input_components != 3) {
        fprintf(stderr, "JPEG: only RGB images up to 65535 x 65535 can be written\n");
        state->file = nullptr;
        return;
    }
    state->rows = (unsigned char *)malloc((size_t)width * 3 * 8);
    if (state->rows == nullptr) {
        state->file = nullptr;
        return;
    }
    for (int u = 0; u < 8; u++) {
        for (int x = 0; x < 8; x++) {
            state->cosines[u][x] = cos((2 * x + 1) * u * PI / 16.0);
        }
    }
    state->dc[0].build(DC_LUMINANCE_COUNTS, DC_SYMBOLS);
    state->dc[1].build(DC_CHROMINANCE_COUNTS, DC_SYMBOLS);
    state->ac[0].build(AC_LUMINANCE_COUNTS, AC_LUMINANCE_SYMBOLS);
    state->ac[1].build(AC_CHROMINANCE_COUNTS, AC_CHROMINANCE_SYMBOLS);
    putHeaders(state, width, (int)cinfo->image_height);
    cinfo->next_scanline = 0;
}

JDIMENSION
jpeg_write_scanlines(j_compress_ptr cinfo, JSAMPARRAY scanlines, JDIMENSION num_lines) {
    JpegEncoderState *state = cinfo->encoder;
    JDIMENSION lines = 0;
    while (state->file != nullptr && lines < num_lines && cinfo->next_scanline < cinfo->image_height) {
        size_t rowBytes = (size_t)cinfo->image_width * 3;
        memcpy(state->rows + rowBytes * state->rowsHeld, scanlines[lines], rowBytes);
        state->rowsHeld++;
        lines++;
        cinfo->next_scanline++;
        if (state->rowsHeld == 8) {
            encodeRows(state, (int)cinfo->image_width);
            state->rowsHeld = 0;
        }
    }
    return lines;
}

void
jpeg_finish_compress(j_compress_ptr cinfo) {
    JpegEncoderState *state = cinfo->encoder;
    if (state->file == nullptr) {
        return;
    }
    if (state->rowsHeld > 0) {
        // The last rows repeat to fill the blocks
        size_t rowBytes = (size_t)cinfo->image_width * 3;
        for (int row = state->rowsHeld; row < 8; row++) {
            memcpy(state->rows + rowBytes * row, state->rows + rowBytes * (state->rowsHeld - 1), rowBytes);
        }
        encodeRows(state, (int)cinfo->image_width);
        state->rowsHeld = 0;
    }
    flushBits(state);
    putUint16(state, 0xFFD9);
    fflush(state->file);
}

void
jpeg_destroy_compress(j_compress_ptr cinfo) {
    if (cinfo->encoder != nullptr) {
        free(cinfo->encoder->rows);
        delete cinfo->encoder;
        cinfo->encoder = nullptr;
    }
}
