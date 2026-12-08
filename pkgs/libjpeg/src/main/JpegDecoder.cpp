// A baseline JPEG reader (ITU-T T.81, sequential DCT, Huffman coding) written for the least code: gray or YCbCr
// images in one interleaved scan, 8 bit samples, any sampling factors up to 4, restart markers. The whole file is read
// and decoded when the decompression starts. To give the samples libjpeg gives with its default settings, the inverse
// DCT is libjpeg's slow integer one (the Loeffler, Ligtenberg and Moschytz factorization with 13 bit constants), 2x1,
// 2x2 and 1x2 subsampled chroma is upsampled with libjpeg's triangle filter ("fancy upsampling"), other factors by
// replication, and the color conversion uses libjpeg's fixed point constants.
#include "jpeglib.h"
#include <stdlib.h>
#include <string.h>

namespace {

const int NATURAL_ORDER[64] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21,
    28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61,
    54, 47, 55, 62, 63};
const size_t MAXIMUM_FILE_BYTES = (size_t)1 << 28;
const long MAXIMUM_SAMPLES = 1L << 28;

// The slow integer IDCT of libjpeg (jidctint.c): constants are FIX(x) = x * 2^13 rounded
const int CONST_BITS = 13;
const int PASS1_BITS = 2;
const long FIX_0_298631336 = 2446;
const long FIX_0_390180644 = 3196;
const long FIX_0_541196100 = 4433;
const long FIX_0_765366865 = 6270;
const long FIX_0_899976223 = 7373;
const long FIX_1_175875602 = 9633;
const long FIX_1_501321110 = 12299;
const long FIX_1_847759065 = 15137;
const long FIX_1_961570560 = 16069;
const long FIX_2_053119869 = 16819;
const long FIX_2_562915447 = 20995;
const long FIX_3_072711026 = 25172;

// YCbCr to RGB of libjpeg (jdcolor.c): constants are FIX(x) = x * 2^16 rounded
const int SCALE_BITS = 16;
const long ONE_HALF = 1L << (SCALE_BITS - 1);
const long FIX_1_40200 = 91881;
const long FIX_1_77200 = 116130;
const long FIX_0_71414 = 46802;
const long FIX_0_34414 = 22554;

long descale(long value, int bits) {
    return (value + (1L << (bits - 1))) >> bits;
}

// The range limit of libjpeg after the IDCT: the value is taken modulo 1024 as a signed number, then clamped
JSAMPLE idctLimit(long value) {
    long wrapped = value & 1023;
    if (wrapped >= 512) {
        wrapped -= 1024;
    }
    wrapped += 128;
    return (JSAMPLE)(wrapped < 0 ? 0 : wrapped > 255 ? 255 : wrapped);
}

JSAMPLE clamp(long value) {
    return (JSAMPLE)(value < 0 ? 0 : value > 255 ? 255 : value);
}

// One dimensional pass of the IDCT over 8 values `step` apart; `out` gets them in the same layout
void idctPass(const long *in, int inStep, long *out, int outStep, int shift, bool limit, JSAMPLE *samples) {
    long z2 = in[2 * inStep];
    long z3 = in[6 * inStep];
    long z1 = (z2 + z3) * FIX_0_541196100;
    long tmp2 = z1 + z3 * -FIX_1_847759065;
    long tmp3 = z1 + z2 * FIX_0_765366865;
    long tmp0 = (in[0] + in[4 * inStep]) * (1L << CONST_BITS);
    long tmp1 = (in[0] - in[4 * inStep]) * (1L << CONST_BITS);
    long tmp10 = tmp0 + tmp3;
    long tmp13 = tmp0 - tmp3;
    long tmp11 = tmp1 + tmp2;
    long tmp12 = tmp1 - tmp2;

    tmp0 = in[7 * inStep];
    tmp1 = in[5 * inStep];
    tmp2 = in[3 * inStep];
    tmp3 = in[1 * inStep];
    z1 = tmp0 + tmp3;
    z2 = tmp1 + tmp2;
    z3 = tmp0 + tmp2;
    long z4 = tmp1 + tmp3;
    long z5 = (z3 + z4) * FIX_1_175875602;
    tmp0 *= FIX_0_298631336;
    tmp1 *= FIX_2_053119869;
    tmp2 *= FIX_3_072711026;
    tmp3 *= FIX_1_501321110;
    z1 *= -FIX_0_899976223;
    z2 *= -FIX_2_562915447;
    z3 = z3 * -FIX_1_961570560 + z5;
    z4 = z4 * -FIX_0_390180644 + z5;
    tmp0 += z1 + z3;
    tmp1 += z2 + z4;
    tmp2 += z2 + z3;
    tmp3 += z1 + z4;

    long values[8] = {tmp10 + tmp3, tmp11 + tmp2, tmp12 + tmp1, tmp13 + tmp0,
                      tmp13 - tmp0, tmp12 - tmp1, tmp11 - tmp2, tmp10 - tmp3};
    for (int i = 0; i < 8; i++) {
        if (limit) {
            samples[i * outStep] = idctLimit(descale(values[i], shift));
        } else {
            out[i * outStep] = descale(values[i], shift);
        }
    }
}

class JpegHuffmanTable {
public:
    JpegHuffmanTable() : defined(false) {
    }
    bool build(const unsigned char *counts, const unsigned char *symbols, int symbolCount) {
        int code = 0;
        int index = 0;
        for (int length = 1; length <= 16; length++) {
            firstIndex[length] = index;
            firstCode[length] = code;
            code += counts[length - 1];
            index += counts[length - 1];
            lastCode[length] = code - 1;
            if (code > (1 << length)) {
                return false;
            }
            code <<= 1;
        }
        if (index != symbolCount || symbolCount > 256) {
            return false;
        }
        memcpy(values, symbols, (size_t)symbolCount);
        defined = true;
        return true;
    }
    bool isDefined() const {
        return defined;
    }
    int getFirstIndex(int length) const {
        return firstIndex[length];
    }
    int getFirstCode(int length) const {
        return firstCode[length];
    }
    int getLastCode(int length) const {
        return lastCode[length];
    }
    int getValue(int index) const {
        return values[index];
    }

private:
    bool defined;
    int firstIndex[17];
    int firstCode[17];
    int lastCode[17];
    unsigned char values[256];
};

struct JpegComponent {
    int id;
    int horizontal;
    int vertical;
    int quantization;
    int dcTable;
    int acTable;
    // The samples as coded, in whole blocks, and how many of them belong to the image
    int planeWidth;
    int planeHeight;
    JSAMPLE *plane;
    int width;
    int height;
    int predictor;
};

}

struct JpegDecoderState {
    FILE *file;
    unsigned char *data;
    size_t size;
    size_t position;
    unsigned short quantization[4][64];
    JpegHuffmanTable dc[4];
    JpegHuffmanTable ac[4];
    JpegComponent components[4];
    int componentCount;
    int width;
    int height;
    int horizontalMaximum;
    int verticalMaximum;
    int restartInterval;
    bool scanFound;
    unsigned int bitBuffer;
    int bitCount;
    bool markerReached;
    JSAMPLE *pixels;
    int channels;
};

namespace {

void report(const char *message) {
    fprintf(stderr, "JPEG: %s\n", message);
}

int readUint16(const JpegDecoderState *state, size_t at) {
    return state->data[at] << 8 | state->data[at + 1];
}

// The next byte of the entropy coded data; 0 once a marker is reached, as libjpeg does
int nextByte(JpegDecoderState *state) {
    if (state->markerReached || state->position >= state->size) {
        return 0;
    }
    int value = state->data[state->position];
    if (value == 0xFF) {
        if (state->position + 1 < state->size && state->data[state->position + 1] == 0) {
            state->position += 2;
            return 0xFF;
        }
        state->markerReached = true;
        return 0;
    }
    state->position++;
    return value;
}

int bit(JpegDecoderState *state) {
    if (state->bitCount == 0) {
        state->bitBuffer = (unsigned int)nextByte(state);
        state->bitCount = 8;
    }
    state->bitCount--;
    return (int)(state->bitBuffer >> state->bitCount) & 1;
}

int receive(JpegDecoderState *state, int count) {
    int value = 0;
    for (int i = 0; i < count; i++) {
        value = value << 1 | bit(state);
    }
    return value;
}

int extend(int value, int count) {
    return count == 0 ? 0 : value < (1 << (count - 1)) ? value - (1 << count) + 1 : value;
}

int decodeHuffman(JpegDecoderState *state, const JpegHuffmanTable &table) {
    int code = 0;
    for (int length = 1; length <= 16; length++) {
        code = code << 1 | bit(state);
        if (code <= table.getLastCode(length)) {
            return table.getValue(table.getFirstIndex(length) + code - table.getFirstCode(length));
        }
    }
    return -1;
}

// Decodes one block of a component and writes its samples at (x, y) of the plane
bool decodeBlock(JpegDecoderState *state, JpegComponent &component, int x, int y) {
    long coefficients[64];
    memset(coefficients, 0, sizeof(coefficients));
    const unsigned short *quantization = state->quantization[component.quantization];
    int size = decodeHuffman(state, state->dc[component.dcTable]);
    if (size < 0 || size > 11) {
        return false;
    }
    component.predictor += extend(receive(state, size), size);
    // As libjpeg, coefficients are kept in 16 bits
    coefficients[0] = (long)(short)component.predictor * quantization[0];
    for (int k = 1; k < 64;) {
        int symbol = decodeHuffman(state, state->ac[component.acTable]);
        if (symbol < 0) {
            return false;
        }
        int run = symbol >> 4;
        size = symbol & 15;
        if (size == 0) {
            if (run != 15) {
                break;
            }
            k += 16;
            continue;
        }
        k += run;
        if (k > 63) {
            return false;
        }
        coefficients[NATURAL_ORDER[k]] = (long)extend(receive(state, size), size) * quantization[NATURAL_ORDER[k]];
        k++;
    }
    long workspace[64];
    for (int column = 0; column < 8; column++) {
        idctPass(coefficients + column, 8, workspace + column, 8, CONST_BITS - PASS1_BITS, false, nullptr);
    }
    for (int row = 0; row < 8; row++) {
        idctPass(workspace + row * 8, 1, nullptr, 1, CONST_BITS + PASS1_BITS + 3, true,
                 component.plane + (size_t)(y + row) * component.planeWidth + x);
    }
    return true;
}

// After the interval: the restart marker, then the predictors start again
void restart(JpegDecoderState *state) {
    state->bitCount = 0;
    state->markerReached = false;
    while (state->position + 1 < state->size &&
           !(state->data[state->position] == 0xFF && state->data[state->position + 1] >= 0xD0 &&
             state->data[state->position + 1] <= 0xD7)) {
        state->position++;
    }
    state->position += 2;
    for (int i = 0; i < state->componentCount; i++) {
        state->components[i].predictor = 0;
    }
}

bool decodeScan(JpegDecoderState *state) {
    int mcuWidth = 8 * state->horizontalMaximum;
    int mcuHeight = 8 * state->verticalMaximum;
    int mcusAcross = (state->width + mcuWidth - 1) / mcuWidth;
    int mcusDown = (state->height + mcuHeight - 1) / mcuHeight;
    bool single = state->componentCount == 1;
    if (single) {
        // One component is coded block by block, not by units of the maximum sampling factors
        JpegComponent &component = state->components[0];
        mcusAcross = (component.width + 7) / 8;
        mcusDown = (component.height + 7) / 8;
        component.horizontal = component.vertical = 1;
        state->horizontalMaximum = state->verticalMaximum = 1;
    }
    for (int i = 0; i < state->componentCount; i++) {
        JpegComponent &component = state->components[i];
        component.planeWidth = mcusAcross * component.horizontal * 8;
        component.planeHeight = mcusDown * component.vertical * 8;
        if ((long)component.planeWidth * component.planeHeight > MAXIMUM_SAMPLES) {
            return false;
        }
        component.plane = (JSAMPLE *)malloc((size_t)component.planeWidth * component.planeHeight);
        if (component.plane == nullptr) {
            return false;
        }
        component.predictor = 0;
    }
    state->bitCount = 0;
    state->markerReached = false;
    long count = 0;
    for (int mcuY = 0; mcuY < mcusDown; mcuY++) {
        for (int mcuX = 0; mcuX < mcusAcross; mcuX++) {
            if (state->restartInterval > 0 && count > 0 && count % state->restartInterval == 0) {
                restart(state);
            }
            for (int i = 0; i < state->componentCount; i++) {
                JpegComponent &component = state->components[i];
                for (int v = 0; v < component.vertical; v++) {
                    for (int h = 0; h < component.horizontal; h++) {
                        if (!decodeBlock(state, component, (mcuX * component.horizontal + h) * 8,
                                         (mcuY * component.vertical + v) * 8)) {
                            return false;
                        }
                    }
                }
            }
            count++;
        }
    }
    return true;
}

// The samples of a component on row y of the image, upsampled to the image width
void upsampleRow(const JpegDecoderState *state, const JpegComponent &component, int y, int *out) {
    int horizontalFactor = state->horizontalMaximum / component.horizontal;
    int verticalFactor = state->verticalMaximum / component.vertical;
    bool exact = horizontalFactor * component.horizontal == state->horizontalMaximum &&
                 verticalFactor * component.vertical == state->verticalMaximum;
    int last = component.width - 1;
    if (exact && horizontalFactor == 1 && verticalFactor == 2) {
        int row = y / 2;
        int farRow = y % 2 == 0 ? row - 1 : row + 1;
        farRow = farRow < 0 ? 0 : farRow > component.height - 1 ? component.height - 1 : farRow;
        const JSAMPLE *near = component.plane + (size_t)row * component.planeWidth;
        const JSAMPLE *far = component.plane + (size_t)farRow * component.planeWidth;
        for (int x = 0; x < state->width; x++) {
            out[x] = (near[x] * 3 + far[x] + (y % 2 == 0 ? 1 : 2)) >> 2;
        }
        return;
    }
    if (exact && horizontalFactor == 2 && verticalFactor <= 2) {
        int row = y / verticalFactor;
        const JSAMPLE *near = component.plane + (size_t)row * component.planeWidth;
        const JSAMPLE *far = near;
        if (verticalFactor == 2) {
            int farRow = y % 2 == 0 ? row - 1 : row + 1;
            farRow = farRow < 0 ? 0 : farRow > component.height - 1 ? component.height - 1 : farRow;
            far = component.plane + (size_t)farRow * component.planeWidth;
        }
        for (int x = 0; x < state->width; x++) {
            int column = x / 2;
            int neighbor = x % 2 == 0 ? (column > 0 ? column - 1 : 0) : (column < last ? column + 1 : last);
            if (verticalFactor == 2) {
                int sum = near[column] * 3 + far[column];
                int neighborSum = near[neighbor] * 3 + far[neighbor];
                out[x] = (sum * 3 + neighborSum + (x % 2 == 0 ? 8 : 7)) >> 4;
            } else {
                out[x] = (near[column] * 3 + near[neighbor] + (x % 2 == 0 ? 1 : 2)) >> 2;
            }
        }
        return;
    }
    int row = y * component.vertical / state->verticalMaximum;
    const JSAMPLE *samples = component.plane + (size_t)row * component.planeWidth;
    for (int x = 0; x < state->width; x++) {
        out[x] = samples[x * component.horizontal / state->horizontalMaximum];
    }
}

bool convert(JpegDecoderState *state, bool rgb) {
    state->channels = state->componentCount == 1 && !rgb ? 1 : 3;
    state->pixels = (JSAMPLE *)malloc((size_t)state->width * state->height * state->channels);
    int *rows = (int *)malloc(sizeof(int) * (size_t)state->width * state->componentCount);
    if (state->pixels == nullptr || rows == nullptr) {
        free(rows);
        return false;
    }
    for (int y = 0; y < state->height; y++) {
        for (int i = 0; i < state->componentCount; i++) {
            upsampleRow(state, state->components[i], y, rows + (size_t)i * state->width);
        }
        JSAMPLE *out = state->pixels + (size_t)y * state->width * state->channels;
        for (int x = 0; x < state->width; x++) {
            int luma = rows[x];
            if (state->componentCount == 1) {
                for (int c = 0; c < state->channels; c++) {
                    *out++ = (JSAMPLE)luma;
                }
                continue;
            }
            long cb = rows[state->width + x] - 128;
            long cr = rows[2 * state->width + x] - 128;
            *out++ = clamp(luma + ((FIX_1_40200 * cr + ONE_HALF) >> SCALE_BITS));
            *out++ = clamp(luma + ((-FIX_0_34414 * cb + ONE_HALF - FIX_0_71414 * cr) >> SCALE_BITS));
            *out++ = clamp(luma + ((FIX_1_77200 * cb + ONE_HALF) >> SCALE_BITS));
        }
    }
    free(rows);
    return true;
}

bool readFrame(JpegDecoderState *state, size_t at, int length) {
    if (length < 6 || state->data[at] != 8) {
        report("only 8 bit samples are supported");
        return false;
    }
    state->height = readUint16(state, at + 1);
    state->width = readUint16(state, at + 3);
    state->componentCount = state->data[at + 5];
    if (state->height == 0 || state->width == 0 || (state->componentCount != 1 && state->componentCount != 3) ||
        length < 6 + 3 * state->componentCount) {
        report("unsupported frame");
        return false;
    }
    state->horizontalMaximum = 1;
    state->verticalMaximum = 1;
    for (int i = 0; i < state->componentCount; i++) {
        JpegComponent &component = state->components[i];
        component.id = state->data[at + 6 + 3 * i];
        component.horizontal = state->data[at + 7 + 3 * i] >> 4;
        component.vertical = state->data[at + 7 + 3 * i] & 15;
        component.quantization = state->data[at + 8 + 3 * i];
        if (component.horizontal < 1 || component.horizontal > 4 || component.vertical < 1 ||
            component.vertical > 4 || component.quantization > 3) {
            report("unsupported frame");
            return false;
        }
        if (component.horizontal > state->horizontalMaximum) {
            state->horizontalMaximum = component.horizontal;
        }
        if (component.vertical > state->verticalMaximum) {
            state->verticalMaximum = component.vertical;
        }
    }
    for (int i = 0; i < state->componentCount; i++) {
        JpegComponent &component = state->components[i];
        component.width = (state->width * component.horizontal + state->horizontalMaximum - 1) /
                          state->horizontalMaximum;
        component.height = (state->height * component.vertical + state->verticalMaximum - 1) /
                           state->verticalMaximum;
    }
    return true;
}

bool readTables(JpegDecoderState *state, int marker, size_t at, size_t end) {
    while (at < end) {
        int table = state->data[at] & 15;
        int kind = state->data[at] >> 4;
        at++;
        if (marker == 0xDB) {
            size_t bytes = kind == 0 ? 64 : 128;
            if (table > 3 || kind > 1 || end - at < bytes) {
                return false;
            }
            for (int k = 0; k < 64; k++) {
                state->quantization[table][NATURAL_ORDER[k]] =
                    (unsigned short)(kind == 0 ? state->data[at + k] : readUint16(state, at + 2 * k));
            }
            at += bytes;
        } else {
            if (table > 3 || kind > 1 || end - at < 16) {
                return false;
            }
            int total = 0;
            for (int i = 0; i < 16; i++) {
                total += state->data[at + i];
            }
            if (end - at < (size_t)(16 + total)) {
                return false;
            }
            JpegHuffmanTable &huffman = kind == 0 ? state->dc[table] : state->ac[table];
            if (!huffman.build(state->data + at, state->data + at + 16, total)) {
                return false;
            }
            at += 16 + (size_t)total;
        }
    }
    return true;
}

bool readScanHeader(JpegDecoderState *state, size_t at, int length) {
    int count = state->data[at];
    if (count != state->componentCount || length < 4 + 2 * count) {
        report("only images in one interleaved scan are supported");
        return false;
    }
    for (int i = 0; i < count; i++) {
        int id = state->data[at + 1 + 2 * i];
        int tables = state->data[at + 2 + 2 * i];
        JpegComponent *component = nullptr;
        for (int j = 0; j < state->componentCount; j++) {
            if (state->components[j].id == id) {
                component = &state->components[j];
            }
        }
        if (component == nullptr || (tables >> 4) > 3 || (tables & 15) > 3 || !state->dc[tables >> 4].isDefined() ||
            !state->ac[tables & 15].isDefined()) {
            report("bad scan header");
            return false;
        }
        component->dcTable = tables >> 4;
        component->acTable = tables & 15;
    }
    return true;
}

// Reads the markers up to the start of the scan
bool readHeader(JpegDecoderState *state) {
    if (state->size < 4 || state->data[0] != 0xFF || state->data[1] != 0xD8) {
        report("not a JPEG file");
        return false;
    }
    bool frameRead = false;
    size_t at = 2;
    while (at + 4 <= state->size) {
        if (state->data[at] != 0xFF) {
            report("marker expected");
            return false;
        }
        int marker = state->data[at + 1];
        if (marker == 0xFF) {
            at++;
            continue;
        }
        int length = readUint16(state, at + 2);
        if (length < 2 || at + 2 + (size_t)length > state->size) {
            report("truncated file");
            return false;
        }
        size_t segment = at + 4;
        size_t end = at + 2 + (size_t)length;
        if (marker == 0xC0 || marker == 0xC1) {
            frameRead = readFrame(state, segment, length - 2);
            if (!frameRead) {
                return false;
            }
        } else if (marker >= 0xC2 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC) {
            report("only baseline and extended sequential Huffman coded images are supported");
            return false;
        } else if (marker == 0xC4 || marker == 0xDB) {
            if (!readTables(state, marker, segment, end)) {
                report("bad table");
                return false;
            }
        } else if (marker == 0xDD) {
            state->restartInterval = readUint16(state, segment);
        } else if (marker == 0xDA) {
            if (!frameRead || !readScanHeader(state, segment, length - 2)) {
                return false;
            }
            state->position = end;
            return true;
        } else if (marker == 0xD9) {
            break;
        }
        at = end;
    }
    report("no image in the file");
    return false;
}

void release(JpegDecoderState *state) {
    for (int i = 0; i < state->componentCount; i++) {
        free(state->components[i].plane);
        state->components[i].plane = nullptr;
    }
    free(state->data);
    state->data = nullptr;
}

void failDecompression(j_decompress_ptr cinfo) {
    cinfo->output_width = 0;
    cinfo->output_height = 0;
    cinfo->image_width = 0;
    cinfo->image_height = 0;
}

}

jpeg_error_mgr *
jpeg_std_error(jpeg_error_mgr *err) {
    err->msg_code = 0;
    return err;
}

void
jpeg_create_decompress(j_decompress_ptr cinfo) {
    jpeg_error_mgr *err = cinfo->err;
    memset(cinfo, 0, sizeof(*cinfo));
    cinfo->err = err;
    cinfo->decoder = new JpegDecoderState();
}

void
jpeg_stdio_src(j_decompress_ptr cinfo, FILE *file) {
    if (cinfo->decoder != nullptr) {
        cinfo->decoder->file = file;
    }
}

int
jpeg_read_header(j_decompress_ptr cinfo, boolean) {
    JpegDecoderState *state = cinfo->decoder;
    if (state == nullptr || state->file == nullptr) {
        failDecompression(cinfo);
        return JPEG_HEADER_OK;
    }
    size_t capacity = 65536;
    state->data = (unsigned char *)malloc(capacity);
    while (state->data != nullptr) {
        if (state->size == capacity) {
            unsigned char *grown = capacity < MAXIMUM_FILE_BYTES ? (unsigned char *)realloc(state->data, capacity * 2)
                                                                 : nullptr;
            if (grown == nullptr) {
                break;
            }
            state->data = grown;
            capacity *= 2;
        }
        size_t count = fread(state->data + state->size, 1, capacity - state->size, state->file);
        if (count == 0) {
            break;
        }
        state->size += count;
    }
    state->scanFound = state->data != nullptr && readHeader(state);
    if (!state->scanFound) {
        failDecompression(cinfo);
        return JPEG_HEADER_OK;
    }
    cinfo->image_width = (JDIMENSION)state->width;
    cinfo->image_height = (JDIMENSION)state->height;
    cinfo->num_components = state->componentCount;
    cinfo->out_color_space = state->componentCount == 1 ? JCS_GRAYSCALE : JCS_RGB;
    return JPEG_HEADER_OK;
}

boolean
jpeg_start_decompress(j_decompress_ptr cinfo) {
    JpegDecoderState *state = cinfo->decoder;
    if (state == nullptr || !state->scanFound) {
        failDecompression(cinfo);
        return FALSE;
    }
    if (!decodeScan(state) || !convert(state, cinfo->out_color_space == JCS_RGB)) {
        report("can not decode the image");
        release(state);
        failDecompression(cinfo);
        return FALSE;
    }
    release(state);
    cinfo->output_width = (JDIMENSION)state->width;
    cinfo->output_height = (JDIMENSION)state->height;
    cinfo->output_components = state->channels;
    cinfo->output_scanline = 0;
    return TRUE;
}

JDIMENSION
jpeg_read_scanlines(j_decompress_ptr cinfo, JSAMPARRAY scanlines, JDIMENSION max_lines) {
    JpegDecoderState *state = cinfo->decoder;
    JDIMENSION lines = 0;
    while (state != nullptr && state->pixels != nullptr && lines < max_lines &&
           cinfo->output_scanline < cinfo->output_height) {
        size_t rowBytes = (size_t)cinfo->output_width * cinfo->output_components;
        memcpy(scanlines[lines], state->pixels + rowBytes * cinfo->output_scanline, rowBytes);
        cinfo->output_scanline++;
        lines++;
    }
    return lines;
}

boolean
jpeg_finish_decompress(j_decompress_ptr) {
    return TRUE;
}

void
jpeg_destroy_decompress(j_decompress_ptr cinfo) {
    if (cinfo->decoder != nullptr) {
        release(cinfo->decoder);
        free(cinfo->decoder->pixels);
        delete cinfo->decoder;
        cinfo->decoder = nullptr;
    }
}
