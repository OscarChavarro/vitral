// Inflate (RFC 1951), alone or inside the zlib (RFC 1950) or gzip (RFC 1952) framing, written for the least code. The decoder
// is a state machine that stops wherever the input or the output runs out and goes on in the next call: a step reads
// the bits it needs into a 64 bit buffer, filled one byte at a time only when they are missing, and takes them out of
// the buffer only when the whole step can be done (a literal, or a length with its distance), so a step that lacks
// input is started again later. Huffman codes are decoded one bit at a time from canonical code counts, and the last
// 32 KiB of output are kept for the back references.
#include "zlib.h"
#include <stdlib.h>
#include <string.h>

class ZlibHuffmanTable {
public:
    // With `loneCode`, a set with a single code of one bit is accepted, as the other incomplete ones are not.
    bool build(const unsigned char *lengths, int count, bool loneCode);
    // Decodes the code that starts at bit `offset` of the buffer: 1 with the symbol and its length in bits, 0 when
    // more input is needed, -1 for a code that the table does not have.
    int decode(z_streamp stream, int offset, int *symbol, int *length) const;

private:
    static const int MAXIMUM_BITS = 15;
    static const int MAXIMUM_SYMBOLS = 288;
    short counts[MAXIMUM_BITS + 1];
    short symbols[MAXIMUM_SYMBOLS];
};

struct ZlibInflateState {
    enum Mode {
        ZLIB_HEADER, DICTIONARY_CHECK, DICTIONARY, GZIP_HEADER, GZIP_FIELDS, GZIP_EXTRA_LENGTH, GZIP_EXTRA, GZIP_NAME, GZIP_COMMENT, GZIP_HEADER_CRC,
        BLOCK, STORED, STORED_BYTES, TABLE, CODE_LENGTH_LENGTHS, CODE_LENGTHS, CODES, COPY, TRAILER, DONE, BAD
    };
    static const unsigned int WINDOW_SIZE = 32768;

    bool gzip;
    bool raw;
    Mode mode;
    unsigned long long hold;
    int bits;
    unsigned int flags;
    unsigned int left;
    bool last;
    int literalCount;
    int distanceCount;
    int codeLengthCount;
    int have;
    unsigned char lengths[320];
    ZlibHuffmanTable literals;
    ZlibHuffmanTable distances;
    ZlibHuffmanTable codeLengths;
    unsigned int copyLength;
    unsigned int copyDistance;
    unsigned char window[WINDOW_SIZE];
    unsigned int windowPosition;
    unsigned long output;
    // How many bytes of the window can be copied, up to its size
    unsigned int history;
    unsigned long check;
};

namespace {

const int LENGTH_CODES = 29;
const int DISTANCE_CODES = 30;
const int CODE_LENGTH_CODES = 19;
const unsigned short LENGTH_BASE[LENGTH_CODES] = {
    3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
const unsigned char LENGTH_EXTRA[LENGTH_CODES] = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
const unsigned short DISTANCE_BASE[DISTANCE_CODES] = {
    1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097,
    6145, 8193, 12289, 16385, 24577};
const unsigned char DISTANCE_EXTRA[DISTANCE_CODES] = {
    0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
const unsigned char CODE_LENGTH_ORDER[CODE_LENGTH_CODES] = {
    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
const unsigned long ADLER_MODULUS = 65521;
const unsigned int GZIP_HEADER_CRC = 2;
const unsigned int GZIP_EXTRA = 4;
const unsigned int GZIP_NAME = 8;
const unsigned int GZIP_COMMENT = 16;
const unsigned int GZIP_RESERVED = 0xE0;

// Makes the buffer hold at least count (at most 64) bits; false when the input ends first.
bool need(z_streamp stream, int count) {
    ZlibInflateState *state = stream->state;
    while (state->bits < count) {
        if (stream->avail_in == 0) {
            return false;
        }
        state->hold |= (unsigned long long)*stream->next_in++ << state->bits;
        stream->avail_in--;
        stream->total_in++;
        state->bits += 8;
    }
    return true;
}

// count bits (at most 16) from bit offset of the buffer
unsigned int peek(const ZlibInflateState *state, int offset, int count) {
    return (unsigned int)(state->hold >> offset) & ((1U << count) - 1U);
}

void drop(ZlibInflateState *state, int count) {
    state->hold = count >= 64 ? 0 : state->hold >> count;
    state->bits -= count;
}

unsigned long crcTable[256];
bool crcTableReady = false;

void prepareCrcTable() {
    for (unsigned long n = 0; n < 256; n++) {
        unsigned long c = n;
        for (int k = 0; k < 8; k++) {
            c = (c & 1UL) != 0 ? 0xEDB88320UL ^ (c >> 1) : c >> 1;
        }
        crcTable[n] = c;
    }
    crcTableReady = true;
}

void put(z_streamp stream, unsigned char value) {
    ZlibInflateState *state = stream->state;
    *stream->next_out++ = value;
    stream->avail_out--;
    stream->total_out++;
    state->window[state->windowPosition] = value;
    state->windowPosition = (state->windowPosition + 1) & (ZlibInflateState::WINDOW_SIZE - 1);
    if (state->history < ZlibInflateState::WINDOW_SIZE) {
        state->history++;
    }
    state->output++;
    if (state->raw) {
        return;
    }
    if (state->gzip) {
        state->check = crcTable[(state->check ^ value) & 0xFFUL] ^ (state->check >> 8);
    } else {
        unsigned long low = ((state->check & 0xFFFFUL) + value) % ADLER_MODULUS;
        unsigned long high = ((state->check >> 16) + low) % ADLER_MODULUS;
        state->check = high << 16 | low;
    }
}

// Tells the caller the checksum
void keepCheck(z_streamp stream) {
    const ZlibInflateState *state = stream->state;
    if (!state->raw) {
        stream->adler = state->gzip ? state->check ^ 0xFFFFFFFFUL : state->check;
    }
}

int fail(z_streamp stream, const char *message) {
    stream->msg = message;
    stream->state->mode = ZlibInflateState::BAD;
    return Z_DATA_ERROR;
}

void buildFixedTables(ZlibInflateState *state) {
    unsigned char lengths[288];
    for (int symbol = 0; symbol < 288; symbol++) {
        lengths[symbol] = symbol < 144 ? 8 : symbol < 256 ? 9 : symbol < 280 ? 7 : 8;
    }
    state->literals.build(lengths, 288, false);
    // The last two have codes, but no meaning
    for (int symbol = 0; symbol < 32; symbol++) {
        lengths[symbol] = 5;
    }
    state->distances.build(lengths, 32, false);
}

// The steps of the machine; each one answers 1 to go on, 0 when the input or the output ran out, or an error code.
int header(z_streamp stream) {
    ZlibInflateState *state = stream->state;
    switch (state->mode) {
    case ZlibInflateState::ZLIB_HEADER: {
        if (!need(stream, 16)) {
            return 0;
        }
        unsigned int method = peek(state, 0, 8);
        unsigned int flags = peek(state, 8, 8);
        if ((method * 256 + flags) % 31 != 0) {
            return fail(stream, "incorrect header check");
        }
        if ((method & 15U) != 8) {
            return fail(stream, "unknown compression method");
        }
        if ((method >> 4) > 7) {
            return fail(stream, "invalid window size");
        }
        drop(state, 16);
        state->mode = (flags & 0x20U) != 0 ? ZlibInflateState::DICTIONARY_CHECK : ZlibInflateState::BLOCK;
        return 1;
    }
    case ZlibInflateState::DICTIONARY_CHECK:
        if (!need(stream, 32)) {
            return 0;
        }
        state->check = 0;
        for (int i = 0; i < 4; i++) {
            state->check = state->check << 8 | peek(state, 8 * i, 8);
        }
        drop(state, 32);
        state->mode = ZlibInflateState::DICTIONARY;
        return 1;
    case ZlibInflateState::GZIP_HEADER:
        if (!need(stream, 32)) {
            return 0;
        }
        if (peek(state, 0, 16) != 0x8B1FU) {
            return fail(stream, "incorrect header check");
        }
        if (peek(state, 16, 8) != 8 || (peek(state, 24, 8) & GZIP_RESERVED) != 0) {
            return fail(stream, "unknown compression method or flags");
        }
        state->flags = peek(state, 24, 8);
        drop(state, 32);
        state->mode = ZlibInflateState::GZIP_FIELDS;
        return 1;
    case ZlibInflateState::GZIP_FIELDS:
        // Modification time, extra flags and operating system
        if (!need(stream, 48)) {
            return 0;
        }
        drop(state, 48);
        state->mode = ZlibInflateState::GZIP_EXTRA_LENGTH;
        return 1;
    case ZlibInflateState::GZIP_EXTRA_LENGTH:
        state->left = 0;
        if ((state->flags & GZIP_EXTRA) != 0) {
            if (!need(stream, 16)) {
                return 0;
            }
            state->left = peek(state, 0, 16);
            drop(state, 16);
        }
        state->mode = ZlibInflateState::GZIP_EXTRA;
        return 1;
    case ZlibInflateState::GZIP_EXTRA:
        for (; state->left > 0; state->left--) {
            if (!need(stream, 8)) {
                return 0;
            }
            drop(state, 8);
        }
        state->mode = ZlibInflateState::GZIP_NAME;
        return 1;
    case ZlibInflateState::GZIP_NAME:
    case ZlibInflateState::GZIP_COMMENT: {
        // Zero terminated texts, skipped
        unsigned int flag = state->mode == ZlibInflateState::GZIP_NAME ? GZIP_NAME : GZIP_COMMENT;
        while ((state->flags & flag) != 0) {
            if (!need(stream, 8)) {
                return 0;
            }
            if (peek(state, 0, 8) == 0) {
                state->flags &= ~flag;
            }
            drop(state, 8);
        }
        state->mode = state->mode == ZlibInflateState::GZIP_NAME ? ZlibInflateState::GZIP_COMMENT
                                                                 : ZlibInflateState::GZIP_HEADER_CRC;
        return 1;
    }
    default:
        if ((state->flags & GZIP_HEADER_CRC) != 0) {
            if (!need(stream, 16)) {
                return 0;
            }
            drop(state, 16);
        }
        state->mode = ZlibInflateState::BLOCK;
        return 1;
    }
}

int block(z_streamp stream) {
    ZlibInflateState *state = stream->state;
    if (state->last) {
        drop(state, state->bits % 8);
        state->mode = ZlibInflateState::TRAILER;
        return 1;
    }
    if (!need(stream, 3)) {
        return 0;
    }
    state->last = peek(state, 0, 1) != 0;
    unsigned int type = peek(state, 1, 2);
    drop(state, 3);
    if (type == 0) {
        state->mode = ZlibInflateState::STORED;
    } else if (type == 1) {
        buildFixedTables(state);
        state->mode = ZlibInflateState::CODES;
    } else if (type == 2) {
        state->mode = ZlibInflateState::TABLE;
    } else {
        return fail(stream, "invalid block type");
    }
    return 1;
}

int stored(z_streamp stream) {
    ZlibInflateState *state = stream->state;
    if (state->mode == ZlibInflateState::STORED) {
        drop(state, state->bits % 8);
        if (!need(stream, 32)) {
            return 0;
        }
        unsigned int length = peek(state, 0, 16);
        if (length != (~peek(state, 16, 16) & 0xFFFFU)) {
            return fail(stream, "invalid stored block lengths");
        }
        drop(state, 32);
        state->left = length;
        state->mode = ZlibInflateState::STORED_BYTES;
    }
    for (; state->left > 0; state->left--) {
        if (stream->avail_out == 0 || !need(stream, 8)) {
            return 0;
        }
        put(stream, (unsigned char)peek(state, 0, 8));
        drop(state, 8);
    }
    state->mode = ZlibInflateState::BLOCK;
    return 1;
}

int table(z_streamp stream) {
    ZlibInflateState *state = stream->state;
    if (state->mode == ZlibInflateState::TABLE) {
        if (!need(stream, 14)) {
            return 0;
        }
        state->literalCount = (int)peek(state, 0, 5) + 257;
        state->distanceCount = (int)peek(state, 5, 5) + 1;
        state->codeLengthCount = (int)peek(state, 10, 4) + 4;
        drop(state, 14);
        if (state->literalCount > 286 || state->distanceCount > DISTANCE_CODES) {
            return fail(stream, "too many length or distance symbols");
        }
        state->have = 0;
        state->mode = ZlibInflateState::CODE_LENGTH_LENGTHS;
    }
    if (state->mode == ZlibInflateState::CODE_LENGTH_LENGTHS) {
        for (; state->have < state->codeLengthCount; state->have++) {
            if (!need(stream, 3)) {
                return 0;
            }
            state->lengths[CODE_LENGTH_ORDER[state->have]] = (unsigned char)peek(state, 0, 3);
            drop(state, 3);
        }
        for (; state->have < CODE_LENGTH_CODES; state->have++) {
            state->lengths[CODE_LENGTH_ORDER[state->have]] = 0;
        }
        if (!state->codeLengths.build(state->lengths, CODE_LENGTH_CODES, false)) {
            return fail(stream, "invalid code lengths set");
        }
        state->have = 0;
        state->mode = ZlibInflateState::CODE_LENGTHS;
    }
    int total = state->literalCount + state->distanceCount;
    while (state->have < total) {
        int symbol;
        int length;
        int result = state->codeLengths.decode(stream, 0, &symbol, &length);
        if (result <= 0) {
            return result == 0 ? 0 : fail(stream, "invalid code lengths set");
        }
        if (symbol < 16) {
            drop(state, length);
            state->lengths[state->have++] = (unsigned char)symbol;
            continue;
        }
        int extra = symbol == 16 ? 2 : symbol == 17 ? 3 : 7;
        if (!need(stream, length + extra)) {
            return 0;
        }
        int repeat = (symbol == 18 ? 11 : 3) + (int)peek(state, length, extra);
        unsigned char value = 0;
        if (symbol == 16) {
            if (state->have == 0) {
                return fail(stream, "invalid bit length repeat");
            }
            value = state->lengths[state->have - 1];
        }
        if (repeat > total - state->have) {
            return fail(stream, "invalid bit length repeat");
        }
        drop(state, length + extra);
        while (repeat-- > 0) {
            state->lengths[state->have++] = value;
        }
    }
    if (state->lengths[256] == 0) {
        return fail(stream, "invalid code -- missing end-of-block");
    }
    if (!state->literals.build(state->lengths, state->literalCount, true)) {
        return fail(stream, "invalid literal/lengths set");
    }
    if (!state->distances.build(state->lengths + state->literalCount, state->distanceCount, true)) {
        return fail(stream, "invalid distances set");
    }
    state->mode = ZlibInflateState::CODES;
    return 1;
}

int codes(z_streamp stream) {
    ZlibInflateState *state = stream->state;
    for (;;) {
        if (state->mode == ZlibInflateState::COPY) {
            for (; state->copyLength > 0; state->copyLength--) {
                if (stream->avail_out == 0) {
                    return 0;
                }
                // Not before there is space for the output, as zlib does
                if (state->copyDistance > state->history) {
                    return fail(stream, "invalid distance too far back");
                }
                put(stream, state->window[(state->windowPosition - state->copyDistance) &
                                          (ZlibInflateState::WINDOW_SIZE - 1)]);
            }
            state->mode = ZlibInflateState::CODES;
        }
        int symbol;
        int length;
        int result = state->literals.decode(stream, 0, &symbol, &length);
        if (result <= 0) {
            return result == 0 ? 0 : fail(stream, "invalid literal/length code");
        }
        if (symbol < 256) {
            if (stream->avail_out == 0) {
                return 0;
            }
            drop(state, length);
            put(stream, (unsigned char)symbol);
            continue;
        }
        if (symbol == 256) {
            drop(state, length);
            state->mode = ZlibInflateState::BLOCK;
            return 1;
        }
        symbol -= 257;
        if (symbol >= LENGTH_CODES) {
            return fail(stream, "invalid literal/length code");
        }
        // The length, its extra bits, the distance and its extra bits are taken together: at most 48 bits
        int lengthExtra = LENGTH_EXTRA[symbol];
        if (!need(stream, length + lengthExtra)) {
            return 0;
        }
        unsigned int copyLength = LENGTH_BASE[symbol] + peek(state, length, lengthExtra);
        int offset = length + lengthExtra;
        int distanceSymbol;
        int distanceLength;
        result = state->distances.decode(stream, offset, &distanceSymbol, &distanceLength);
        if (result <= 0) {
            return result == 0 ? 0 : fail(stream, "invalid distance code");
        }
        if (distanceSymbol >= DISTANCE_CODES) {
            return fail(stream, "invalid distance code");
        }
        int distanceExtra = DISTANCE_EXTRA[distanceSymbol];
        if (!need(stream, offset + distanceLength + distanceExtra)) {
            return 0;
        }
        unsigned int distance = DISTANCE_BASE[distanceSymbol] + peek(state, offset + distanceLength, distanceExtra);
        drop(state, offset + distanceLength + distanceExtra);
        state->copyLength = copyLength;
        state->copyDistance = distance;
        state->mode = ZlibInflateState::COPY;
    }
}

// The buffer starts at a byte boundary here
int trailer(z_streamp stream) {
    ZlibInflateState *state = stream->state;
    if (state->raw) {
        state->mode = ZlibInflateState::DONE;
        return 1;
    }
    if (state->gzip) {
        // CRC-32 then the size modulo 2^32, both least significant byte first
        if (!need(stream, 64)) {
            return 0;
        }
        unsigned long crc = state->check ^ 0xFFFFFFFFUL;
        if (peek(state, 0, 16) != (crc & 0xFFFFUL) || peek(state, 16, 16) != (crc >> 16)) {
            return fail(stream, "incorrect data check");
        }
        if (peek(state, 32, 16) != (state->output & 0xFFFFUL) ||
            peek(state, 48, 16) != ((state->output >> 16) & 0xFFFFUL)) {
            return fail(stream, "incorrect length check");
        }
        drop(state, 64);
    } else {
        // Adler-32, most significant byte first
        if (!need(stream, 32)) {
            return 0;
        }
        unsigned long value = 0;
        for (int i = 0; i < 4; i++) {
            value = value << 8 | peek(state, 8 * i, 8);
        }
        if (value != state->check) {
            return fail(stream, "incorrect data check");
        }
        drop(state, 32);
    }
    state->mode = ZlibInflateState::DONE;
    return 1;
}

}

// Builds the canonical code of the given code lengths (0 for an unused symbol). An over-subscribed set of lengths
// is rejected, and also an incomplete one, but the ones that zlib accepts: no codes, or one of one bit. The codes
// that they lack are rejected by decode.
bool
ZlibHuffmanTable::build(const unsigned char *lengths, int count, bool loneCode) {
    for (int length = 0; length <= MAXIMUM_BITS; length++) {
        counts[length] = 0;
    }
    for (int symbol = 0; symbol < count; symbol++) {
        counts[lengths[symbol]]++;
    }
    int left = 1;
    for (int length = 1; length <= MAXIMUM_BITS; length++) {
        left = left * 2 - counts[length];
        if (left < 0) {
            return false;
        }
    }
    bool isEmpty = counts[0] == count;
    bool isLoneCode = counts[1] == 1 && counts[0] == count - 1;
    if (left > 0 && !isEmpty && !(loneCode && isLoneCode)) {
        return false;
    }
    short offsets[MAXIMUM_BITS + 1];
    offsets[1] = 0;
    for (int length = 1; length < MAXIMUM_BITS; length++) {
        offsets[length + 1] = (short)(offsets[length] + counts[length]);
    }
    for (int symbol = 0; symbol < count; symbol++) {
        if (lengths[symbol] != 0) {
            symbols[offsets[lengths[symbol]]++] = (short)symbol;
        }
    }
    return true;
}

// Codes of one length are consecutive numbers, and those of the next length start at twice the following number:
// the code is read bit by bit until it falls among the codes of its length.
int
ZlibHuffmanTable::decode(z_streamp stream, int offset, int *symbol, int *length) const {
    int code = 0;
    int first = 0;
    int index = 0;
    for (int bits = 1; bits <= MAXIMUM_BITS; bits++) {
        if (!need(stream, offset + bits)) {
            return 0;
        }
        code |= (int)peek(stream->state, offset + bits - 1, 1);
        int count = counts[bits];
        if (code - first < count) {
            *symbol = symbols[index + code - first];
            *length = bits;
            return 1;
        }
        index += count;
        first = (first + count) * 2;
        code *= 2;
    }
    return -1;
}

int
inflateReset(z_streamp stream) {
    if (stream == Z_NULL || stream->state == Z_NULL) {
        return Z_STREAM_ERROR;
    }
    ZlibInflateState *state = stream->state;
    state->mode = state->raw    ? ZlibInflateState::BLOCK
                  : state->gzip ? ZlibInflateState::GZIP_HEADER
                                : ZlibInflateState::ZLIB_HEADER;
    state->hold = 0;
    state->bits = 0;
    state->flags = 0;
    state->last = false;
    state->copyLength = 0;
    state->windowPosition = 0;
    state->output = 0;
    state->history = 0;
    state->check = state->gzip ? 0xFFFFFFFFUL : 1UL;
    if (!state->raw) {
        stream->adler = state->gzip ? 0UL : 1UL;
    }
    stream->total_in = 0;
    stream->total_out = 0;
    stream->msg = Z_NULL;
    return Z_OK;
}

int
inflateInit2(z_streamp stream, int windowBits) {
    if (stream == Z_NULL) {
        return Z_STREAM_ERROR;
    }
    bool gzip = windowBits >= 16;
    bool raw = windowBits < 0;
    int bits = gzip ? windowBits - 16 : raw ? -windowBits : windowBits;
    if (bits < 8 || bits > MAX_WBITS) {
        return Z_STREAM_ERROR;
    }
    if (!crcTableReady) {
        prepareCrcTable();
    }
    stream->state = (ZlibInflateState *)malloc(sizeof(ZlibInflateState));
    if (stream->state == Z_NULL) {
        return Z_MEM_ERROR;
    }
    stream->state->gzip = gzip;
    stream->state->raw = raw;
    return inflateReset(stream);
}

int
inflateSetDictionary(z_streamp stream, const Bytef *dictionary, uInt length) {
    if (stream == Z_NULL || stream->state == Z_NULL || (dictionary == Z_NULL && length != 0)) {
        return Z_STREAM_ERROR;
    }
    ZlibInflateState *state = stream->state;
    if (!state->raw) {
        if (state->mode != ZlibInflateState::DICTIONARY) {
            return Z_STREAM_ERROR;
        }
        if (adler32(1UL, dictionary, length) != state->check) {
            return Z_DATA_ERROR;
        }
        state->check = 1UL;
        state->mode = ZlibInflateState::BLOCK;
    }
    for (uInt i = 0; i < length; i++) {
        state->window[state->windowPosition] = dictionary[i];
        state->windowPosition = (state->windowPosition + 1) & (ZlibInflateState::WINDOW_SIZE - 1);
        if (state->history < ZlibInflateState::WINDOW_SIZE) {
            state->history++;
        }
    }
    return Z_OK;
}

int
inflate(z_streamp stream, int flush) {
    (void)flush;
    if (stream == Z_NULL || stream->state == Z_NULL || stream->next_out == Z_NULL ||
        (stream->next_in == Z_NULL && stream->avail_in != 0)) {
        return Z_STREAM_ERROR;
    }
    ZlibInflateState *state = stream->state;
    uLong inputBefore = stream->total_in;
    uLong outputBefore = stream->total_out;
    int result = 1;
    while (result == 1) {
        switch (state->mode) {
        case ZlibInflateState::BLOCK:
            result = block(stream);
            break;
        case ZlibInflateState::STORED:
        case ZlibInflateState::STORED_BYTES:
            result = stored(stream);
            break;
        case ZlibInflateState::TABLE:
        case ZlibInflateState::CODE_LENGTH_LENGTHS:
        case ZlibInflateState::CODE_LENGTHS:
            result = table(stream);
            break;
        case ZlibInflateState::CODES:
        case ZlibInflateState::COPY:
            result = codes(stream);
            break;
        case ZlibInflateState::TRAILER:
            result = trailer(stream);
            break;
        case ZlibInflateState::DONE: {
            // Whole bytes taken into the buffer past the trailer go back to the input (only those of this call
            // can: the trailer is read exactly, so there are none in practice)
            uLong back = (uLong)(state->bits / 8);
            if (back > stream->total_in - inputBefore) {
                back = stream->total_in - inputBefore;
            }
            stream->next_in -= back;
            stream->avail_in += (uInt)back;
            stream->total_in -= back;
            drop(state, state->bits);
            keepCheck(stream);
            return Z_STREAM_END;
        }
        case ZlibInflateState::DICTIONARY:
            keepCheck(stream);
            return Z_NEED_DICT;
        case ZlibInflateState::BAD:
            return Z_DATA_ERROR;
        default:
            result = header(stream);
            break;
        }
    }
    keepCheck(stream);
    if (result < 0) {
        return result;
    }
    return stream->total_in != inputBefore || stream->total_out != outputBefore ? Z_OK : Z_BUF_ERROR;
}

int
inflateEnd(z_streamp stream) {
    if (stream == Z_NULL || stream->state == Z_NULL) {
        return Z_STREAM_ERROR;
    }
    free(stream->state);
    stream->state = Z_NULL;
    return Z_OK;
}

int
uncompress(Bytef *dest, uLongf *destLen, const Bytef *source, uLong sourceLen) {
    z_stream stream;
    memset(&stream, 0, sizeof(stream));
    int result = inflateInit2(&stream, MAX_WBITS);
    if (result != Z_OK) {
        return result;
    }
    stream.next_in = source;
    stream.avail_in = (uInt)sourceLen;
    stream.next_out = dest;
    stream.avail_out = (uInt)*destLen;
    result = inflate(&stream, Z_FINISH);
    *destLen = stream.total_out;
    inflateEnd(&stream);
    if (result == Z_STREAM_END) {
        return Z_OK;
    }
    if (result == Z_DATA_ERROR || result == Z_STREAM_ERROR) {
        return Z_DATA_ERROR;
    }
    // Stopped by the output when it is full, else by the end of the input
    return stream.avail_out == 0 ? Z_BUF_ERROR : Z_DATA_ERROR;
}

uLong
adler32(uLong adler, const Bytef *buffer, uInt length) {
    if (buffer == Z_NULL) {
        return 1;
    }
    unsigned long low = adler & 0xFFFFUL;
    unsigned long high = (adler >> 16) & 0xFFFFUL;
    for (uInt i = 0; i < length; i++) {
        low = (low + buffer[i]) % ADLER_MODULUS;
        high = (high + low) % ADLER_MODULUS;
    }
    return high << 16 | low;
}

uLong
crc32(uLong crc, const Bytef *buffer, uInt length) {
    if (buffer == Z_NULL) {
        return 0;
    }
    if (!crcTableReady) {
        prepareCrcTable();
    }
    unsigned long c = (crc & 0xFFFFFFFFUL) ^ 0xFFFFFFFFUL;
    for (uInt i = 0; i < length; i++) {
        c = crcTable[(c ^ buffer[i]) & 0xFFUL] ^ (c >> 8);
    }
    return c ^ 0xFFFFFFFFUL;
}
