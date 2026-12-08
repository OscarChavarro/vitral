// Inflate (RFC 1951) inside the zlib framing (RFC 1950), written for the least code: the whole input and output are
// in memory, so back references are read from the output itself and no sliding window is kept. Huffman codes are
// decoded one bit at a time from canonical code counts.
#include "zlib.h"
#include <stddef.h>

class ZlibBitReader {
public:
    ZlibBitReader(const unsigned char *data, size_t size);
    unsigned int bits(int count);
    void alignToByte();
    bool hasFailed() const;

private:
    const unsigned char *data;
    size_t size;
    size_t position;
    unsigned int buffer;
    int available;
    bool failed;
};

class ZlibHuffmanTable {
public:
    bool build(const unsigned char *lengths, int count);
    int decode(ZlibBitReader &reader) const;

private:
    static const int MAXIMUM_BITS = 15;
    static const int MAXIMUM_SYMBOLS = 288;
    short counts[MAXIMUM_BITS + 1];
    short symbols[MAXIMUM_SYMBOLS];
};

class ZlibInflater {
public:
    ZlibInflater(const unsigned char *input, size_t inputSize, unsigned char *output, size_t outputCapacity);
    int inflate();
    size_t getOutputSize() const;

private:
    int storedBlock();
    int fixedBlock();
    int dynamicBlock();
    int codes(const ZlibHuffmanTable &lengths, const ZlibHuffmanTable &distances);
    unsigned int adler32() const;

    static const int LENGTH_CODES = 29;
    static const int DISTANCE_CODES = 30;
    static const int CODE_LENGTH_CODES = 19;
    static const unsigned short LENGTH_BASE[LENGTH_CODES];
    static const unsigned char LENGTH_EXTRA[LENGTH_CODES];
    static const unsigned short DISTANCE_BASE[DISTANCE_CODES];
    static const unsigned char DISTANCE_EXTRA[DISTANCE_CODES];
    static const unsigned char CODE_LENGTH_ORDER[CODE_LENGTH_CODES];
    static const unsigned int ADLER_MODULUS = 65521;

    const unsigned char *input;
    size_t inputSize;
    ZlibBitReader reader;
    unsigned char *output;
    size_t outputCapacity;
    size_t outputSize;
};

const unsigned short ZlibInflater::LENGTH_BASE[LENGTH_CODES] = {
    3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
const unsigned char ZlibInflater::LENGTH_EXTRA[LENGTH_CODES] = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
const unsigned short ZlibInflater::DISTANCE_BASE[DISTANCE_CODES] = {
    1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097,
    6145, 8193, 12289, 16385, 24577};
const unsigned char ZlibInflater::DISTANCE_EXTRA[DISTANCE_CODES] = {
    0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
const unsigned char ZlibInflater::CODE_LENGTH_ORDER[CODE_LENGTH_CODES] = {
    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

ZlibBitReader::ZlibBitReader(const unsigned char *data, size_t size) :
    data(data), size(size), position(0), buffer(0), available(0), failed(false) {
}

// Takes count (at most 16) bits, the first one read as the lowest one. Past the end of the input it answers 0 and
// remembers the failure.
unsigned int
ZlibBitReader::bits(int count) {
    while (available < count) {
        if (position >= size) {
            failed = true;
            return 0;
        }
        buffer |= (unsigned int)data[position++] << available;
        available += 8;
    }
    unsigned int value = buffer & ((1U << count) - 1U);
    buffer >>= count;
    available -= count;
    return value;
}

void
ZlibBitReader::alignToByte() {
    int dropped = available % 8;
    buffer >>= dropped;
    available -= dropped;
}

bool
ZlibBitReader::hasFailed() const {
    return failed;
}

// Builds the canonical code of the given code lengths (0 for an unused symbol). An over-subscribed set of lengths
// is rejected; an incomplete one is accepted, and its missing codes are rejected by decode.
bool
ZlibHuffmanTable::build(const unsigned char *lengths, int count) {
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
ZlibHuffmanTable::decode(ZlibBitReader &reader) const {
    int code = 0;
    int first = 0;
    int index = 0;
    for (int length = 1; length <= MAXIMUM_BITS; length++) {
        code |= (int)reader.bits(1);
        int count = counts[length];
        if (code - first < count) {
            return symbols[index + code - first];
        }
        index += count;
        first = (first + count) * 2;
        code *= 2;
    }
    return -1;
}

ZlibInflater::ZlibInflater(const unsigned char *input, size_t inputSize, unsigned char *output,
                           size_t outputCapacity) :
    input(input), inputSize(inputSize), reader(input + 2, inputSize < 2 ? 0 : inputSize - 2), output(output),
    outputCapacity(outputCapacity), outputSize(0) {
}

size_t
ZlibInflater::getOutputSize() const {
    return outputSize;
}

int
ZlibInflater::inflate() {
    if (inputSize < 6) {
        return Z_DATA_ERROR;
    }
    unsigned int method = input[0];
    unsigned int flags = input[1];
    if ((method & 15U) != 8 || (method >> 4) > 7 || (method * 256 + flags) % 31 != 0 || (flags & 0x20U) != 0) {
        return Z_DATA_ERROR;
    }
    unsigned int last;
    do {
        last = reader.bits(1);
        unsigned int type = reader.bits(2);
        int result = type == 0 ? storedBlock() : type == 1 ? fixedBlock() : type == 2 ? dynamicBlock() : Z_DATA_ERROR;
        if (result != Z_OK) {
            return result;
        }
    } while (last == 0);
    reader.alignToByte();
    unsigned int checksum = 0;
    for (int i = 0; i < 4; i++) {
        checksum = checksum << 8 | reader.bits(8);
    }
    return reader.hasFailed() || checksum != adler32() ? Z_DATA_ERROR : Z_OK;
}

int
ZlibInflater::storedBlock() {
    reader.alignToByte();
    unsigned int length = reader.bits(16);
    unsigned int complement = reader.bits(16);
    if (reader.hasFailed() || length != (~complement & 0xFFFFU)) {
        return Z_DATA_ERROR;
    }
    if (length > outputCapacity - outputSize) {
        return Z_BUF_ERROR;
    }
    for (unsigned int i = 0; i < length; i++) {
        output[outputSize++] = (unsigned char)reader.bits(8);
    }
    return reader.hasFailed() ? Z_DATA_ERROR : Z_OK;
}

int
ZlibInflater::fixedBlock() {
    unsigned char lengths[288];
    for (int symbol = 0; symbol < 288; symbol++) {
        lengths[symbol] = symbol < 144 ? 8 : symbol < 256 ? 9 : symbol < 280 ? 7 : 8;
    }
    ZlibHuffmanTable literals;
    literals.build(lengths, 288);
    for (int symbol = 0; symbol < DISTANCE_CODES; symbol++) {
        lengths[symbol] = 5;
    }
    ZlibHuffmanTable distances;
    distances.build(lengths, DISTANCE_CODES);
    return codes(literals, distances);
}

int
ZlibInflater::dynamicBlock() {
    int literalCount = (int)reader.bits(5) + 257;
    int distanceCount = (int)reader.bits(5) + 1;
    int codeLengthCount = (int)reader.bits(4) + 4;
    if (literalCount > 286 || distanceCount > DISTANCE_CODES) {
        return Z_DATA_ERROR;
    }
    unsigned char lengths[286 + DISTANCE_CODES];
    for (int i = 0; i < CODE_LENGTH_CODES; i++) {
        lengths[CODE_LENGTH_ORDER[i]] = i < codeLengthCount ? (unsigned char)reader.bits(3) : 0;
    }
    ZlibHuffmanTable codeLengths;
    if (!codeLengths.build(lengths, CODE_LENGTH_CODES)) {
        return Z_DATA_ERROR;
    }
    int total = literalCount + distanceCount;
    int index = 0;
    while (index < total) {
        int symbol = codeLengths.decode(reader);
        if (symbol < 0 || reader.hasFailed()) {
            return Z_DATA_ERROR;
        }
        if (symbol < 16) {
            lengths[index++] = (unsigned char)symbol;
            continue;
        }
        unsigned char value = 0;
        int repeat;
        if (symbol == 16) {
            if (index == 0) {
                return Z_DATA_ERROR;
            }
            value = lengths[index - 1];
            repeat = 3 + (int)reader.bits(2);
        } else if (symbol == 17) {
            repeat = 3 + (int)reader.bits(3);
        } else {
            repeat = 11 + (int)reader.bits(7);
        }
        if (repeat > total - index) {
            return Z_DATA_ERROR;
        }
        while (repeat-- > 0) {
            lengths[index++] = value;
        }
    }
    ZlibHuffmanTable literals;
    ZlibHuffmanTable distances;
    if (lengths[256] == 0 || !literals.build(lengths, literalCount) ||
        !distances.build(lengths + literalCount, distanceCount)) {
        return Z_DATA_ERROR;
    }
    return codes(literals, distances);
}

int
ZlibInflater::codes(const ZlibHuffmanTable &lengths, const ZlibHuffmanTable &distances) {
    for (;;) {
        int symbol = lengths.decode(reader);
        if (symbol < 0 || reader.hasFailed()) {
            return Z_DATA_ERROR;
        }
        if (symbol < 256) {
            if (outputSize == outputCapacity) {
                return Z_BUF_ERROR;
            }
            output[outputSize++] = (unsigned char)symbol;
            continue;
        }
        if (symbol == 256) {
            return Z_OK;
        }
        symbol -= 257;
        if (symbol >= LENGTH_CODES) {
            return Z_DATA_ERROR;
        }
        size_t length = LENGTH_BASE[symbol] + reader.bits(LENGTH_EXTRA[symbol]);
        int distanceSymbol = distances.decode(reader);
        if (distanceSymbol < 0) {
            return Z_DATA_ERROR;
        }
        size_t distance = DISTANCE_BASE[distanceSymbol] + reader.bits(DISTANCE_EXTRA[distanceSymbol]);
        if (reader.hasFailed() || distance > outputSize) {
            return Z_DATA_ERROR;
        }
        if (length > outputCapacity - outputSize) {
            return Z_BUF_ERROR;
        }
        while (length-- > 0) {
            output[outputSize] = output[outputSize - distance];
            outputSize++;
        }
    }
}

unsigned int
ZlibInflater::adler32() const {
    unsigned int low = 1;
    unsigned int high = 0;
    for (size_t i = 0; i < outputSize; i++) {
        low = (low + output[i]) % ADLER_MODULUS;
        high = (high + low) % ADLER_MODULUS;
    }
    return high << 16 | low;
}

int
uncompress(Bytef *dest, uLongf *destLen, const Bytef *source, uLong sourceLen) {
    ZlibInflater inflater(source, sourceLen, dest, *destLen);
    int result = inflater.inflate();
    *destLen = inflater.getOutputSize();
    return result;
}
