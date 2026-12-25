#include "java/security/DigestException.h"
#include "java/security/_Sha1MessageDigest.h"

static const unsigned long WORD_MASK = 0xFFFFFFFFUL;

static unsigned long
rotateLeft(unsigned long value, int distance)
{
    return ((value << distance) | (value >> (32 - distance))) & WORD_MASK;
}

/// BORROW: `bytesRef`: valid during the call; never deleted here.
static void
putWord(unsigned char *bytesRef, unsigned long value)
{
    bytesRef[0] = (unsigned char)((value >> 24) & 0xFF);
    bytesRef[1] = (unsigned char)((value >> 16) & 0xFF);
    bytesRef[2] = (unsigned char)((value >> 8) & 0xFF);
    bytesRef[3] = (unsigned char)(value & 0xFF);
}

_Sha1MessageDigest::_Sha1MessageDigest(const String &algorithm) : MessageDigest(algorithm)
{
    engineReset();
}

_Sha1MessageDigest::~_Sha1MessageDigest()
{
}

int
_Sha1MessageDigest::engineGetDigestLength() const
{
    return DIGEST_LENGTH;
}

void
_Sha1MessageDigest::appendToBlock(unsigned char value)
{
    block[blockLength] = value;
    blockLength++;
    if ( blockLength == 64 ) {
        processBlock(block);
        blockLength = 0;
    }
}

void
_Sha1MessageDigest::processBlock(const unsigned char *bytesRef)
{
    int t;
    for ( t = 0; t < 16; t++ ) {
        schedule[t] = ((unsigned long)bytesRef[4 * t] << 24) | ((unsigned long)bytesRef[4 * t + 1] << 16) |
                      ((unsigned long)bytesRef[4 * t + 2] << 8) | (unsigned long)bytesRef[4 * t + 3];
    }
    for ( t = 16; t < 80; t++ ) {
        schedule[t] = rotateLeft(schedule[t - 3] ^ schedule[t - 8] ^ schedule[t - 14] ^ schedule[t - 16], 1);
    }

    unsigned long a = state[0];
    unsigned long b = state[1];
    unsigned long c = state[2];
    unsigned long d = state[3];
    unsigned long e = state[4];
    for ( t = 0; t < 80; t++ ) {
        unsigned long f;
        unsigned long k;
        if ( t < 20 ) {
            f = (b & c) | (~b & d);
            k = 0x5A827999UL;
        }
        else if ( t < 40 ) {
            f = b ^ c ^ d;
            k = 0x6ED9EBA1UL;
        }
        else if ( t < 60 ) {
            f = (b & c) | (b & d) | (c & d);
            k = 0x8F1BBCDCUL;
        }
        else {
            f = b ^ c ^ d;
            k = 0xCA62C1D6UL;
        }
        unsigned long temporary = (rotateLeft(a, 5) + f + e + k + schedule[t]) & WORD_MASK;
        e = d;
        d = c;
        c = rotateLeft(b, 30);
        b = a;
        a = temporary;
    }
    state[0] = (state[0] + a) & WORD_MASK;
    state[1] = (state[1] + b) & WORD_MASK;
    state[2] = (state[2] + c) & WORD_MASK;
    state[3] = (state[3] + d) & WORD_MASK;
    state[4] = (state[4] + e) & WORD_MASK;
}

void
_Sha1MessageDigest::engineUpdate(unsigned char input)
{
    engineUpdate(&input, 0, 1);
}

void
_Sha1MessageDigest::engineUpdate(const unsigned char *inputRef, int offset, int length)
{
    unsigned long previousLow = byteCountLow;
    byteCountLow = (byteCountLow + (unsigned long)length) & WORD_MASK;
    if ( byteCountLow < previousLow ) {
        byteCountHigh = (byteCountHigh + 1) & WORD_MASK;
    }

    int index = offset;
    int end = offset + length;
    while ( index < end ) {
        if ( blockLength == 0 && end - index >= 64 ) {
            processBlock(inputRef + index);
            index += 64;
        }
        else {
            appendToBlock(inputRef[index]);
            index++;
        }
    }
}

int
_Sha1MessageDigest::engineDigest(unsigned char *outputRef, int offset, int length)
{
    if ( length < DIGEST_LENGTH ) {
        throw DigestException("Length must be at least 20 for SHA-1 digests");
    }

    unsigned long bitCountHigh = ((byteCountHigh << 3) | (byteCountLow >> 29)) & WORD_MASK;
    unsigned long bitCountLow = (byteCountLow << 3) & WORD_MASK;
    appendToBlock(0x80);
    while ( blockLength != 56 ) {
        appendToBlock(0);
    }
    putWord(block + 56, bitCountHigh);
    putWord(block + 60, bitCountLow);
    processBlock(block);

    int i;
    for ( i = 0; i < 5; i++ ) {
        putWord(outputRef + offset + 4 * i, state[i]);
    }
    engineReset();
    return DIGEST_LENGTH;
}

void
_Sha1MessageDigest::engineReset()
{
    state[0] = 0x67452301UL;
    state[1] = 0xEFCDAB89UL;
    state[2] = 0x98BADCFEUL;
    state[3] = 0x10325476UL;
    state[4] = 0xC3D2E1F0UL;
    blockLength = 0;
    byteCountLow = 0;
    byteCountHigh = 0;
}
