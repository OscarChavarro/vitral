#include <cerrno>
#include <cstdlib>
#include <cstring>

#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/FileInputStream.h"
#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/lang/System.h"
#include "java/nio/channels/FileChannel.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/common/logging/Logger.h"

int
FilePersistenceElement::signedByte2unsignedInteger(unsigned char value) {
    return static_cast<int>(value);
}

int
FilePersistenceElement::readByteInt(java::InputStream &is) {
    unsigned char byteBuffer1byte[1] = {0};
    readBytes(is, byteBuffer1byte, 1);
    return static_cast<int>(static_cast<signed char>(byteBuffer1byte[0]));
}

int
FilePersistenceElement::readByteUnsignedInt(java::InputStream &is) {
    unsigned char byteBuffer1byte[1] = {0};
    readBytes(is, byteBuffer1byte, 1);
    return signedByte2unsignedInteger(byteBuffer1byte[0]);
}

void
FilePersistenceElement::writeByte(java::OutputStream &os, unsigned char value) {
    writeBytes(os, &value, 1);
}

void
FilePersistenceElement::writeBool(java::OutputStream &os, bool value) {
    writeByte(os, static_cast<unsigned char>(value ? 1 : 0));
}

/**
Given a previously initialized array of bytes, this method fills it
with information readed from the given input stream.  If it is not
enough information to read (or a read fails), the rest of the array is
zero-filled and the error is logged.
@param is
@param bytesBufferRef
*/
void
FilePersistenceElement::readBytes(java::InputStream &is, unsigned char *bytesBufferRef, int length) {
    if ( bytesBufferRef == nullptr || length < 0 ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readBytes", "invalid buffer");
        return;
    }
    int offset = 0;
    int numRead = 0;
    try {
        do {
            numRead = is.read(bytesBufferRef, offset, (length - offset));
            if ( numRead <= 0 ) {
                break;
            }
            offset += numRead;
        } while ( offset < length && numRead >= 0 );
    }
    catch ( const java::IOException & ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readBytes", "read error");
    }

    if ( offset < length ) {
        std::memset(bytesBufferRef + offset, 0, static_cast<size_t>(length - offset));
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readBytes", "could not read requested length");
    }
}

/**
Given a previously initialized array of bytes, this method writes it
to the given output stream.  A failed write is logged (use
`writeBytesChecked` to know about it).
@param os
@param bytesBufferRef
*/
void
FilePersistenceElement::writeBytes(java::OutputStream &os, const unsigned char *bytesBufferRef, int length) {
    if ( bytesBufferRef == nullptr || length < 0 ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "writeBytes", "invalid arguments");
        return;
    }
    if ( length == 0 ) {
        return;
    }
    try {
        os.write(bytesBufferRef, 0, length);
    }
    catch ( const java::IOException & ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "writeBytes", "write error");
    }
}

/**
Receives an signed 16 bits integer (C++ short) and exports its data to a
signed 8 bit byte array in direct endianess order.
@param outArrayToBeExportedRef     byte array to be exported
@param inStartIndexInsideArray  index inside byte array to export data from
@param inNumberToConvert        signed 16 bits integer

Pending to check: verify if inNumberToConvert parameter could be used
of short type.
*/
void
FilePersistenceElement::signedShort2byteArrayDirect(
    unsigned char *outArrayToBeExportedRef,
    const int inStartIndexInsideArray,
    const int inNumberToConvert)
{
    unsigned char byteBuffer2byte[2] = {0};
    int i;
    const int length = 2;

    for ( i = 0; i < length; i++ ) {
        byteBuffer2byte[i] = static_cast<unsigned char>((inNumberToConvert & (0xFF << 8 * i)) >> (8 * i));
    }

    int cnt;
    for ( i = inStartIndexInsideArray, cnt = 0;
          i < (inStartIndexInsideArray + length);
          i++, cnt++ ) {
        outArrayToBeExportedRef[i] = byteBuffer2byte[cnt];
    }
}

/**
Receives an signed 16 bits integer (C++ short) and exports its data to a
signed 8 bit byte array in reverse endianess order.
@param outArrayToBeExportedRef     byte array to be exported
@param inStartIndexInsideArray  index inside byte array to export data from
@param inNumberToConvert        signed 16 bits integer

Pending to check: verify if inNumberToConvert parameter could be used
of short type.
*/
void
FilePersistenceElement::signedShort2byteArrayInvert(
    unsigned char *outArrayToBeExportedRef,
    int inStartIndexInsideArray,
    int inNumberToConvert)
{
    unsigned char byteBuffer2byte[2] = {0};
    int i;
    const int length = 2;

    for ( i = 0; i < length; i++ ) {
        byteBuffer2byte[length - i - 1] = static_cast<unsigned char>((inNumberToConvert & (0xFF << 8 * i)) >> (8 * i));
    }

    int cnt;
    for ( i = inStartIndexInsideArray, cnt = 0;
          i < (inStartIndexInsideArray + length);
          i++, cnt++ ) {
        outArrayToBeExportedRef[i] = byteBuffer2byte[cnt];
    }
}

int
FilePersistenceElement::byteArray2signedShortDirect(const unsigned char *arrRef, int start) {
    const int low = arrRef[start] & 0xff;
    const int high = arrRef[start + 1] & 0xff;
    return (high << 8 | low);
}

int
FilePersistenceElement::byteArray2signedShortInvert(const unsigned char *arrRef, int start) {
    const int low = arrRef[start] & 0xff;
    const int high = arrRef[start + 1] & 0xff;
    return (low << 8 | high);
}

long
FilePersistenceElement::byteArray2longDirect(const unsigned char *arrRef, int start) {
    int i;
    const int len = 4;
    int cnt = 0;
    unsigned char tmp[len];

    for ( i = start; i < (start + len); i++ ) {
        tmp[cnt] = arrRef[i];
        cnt++;
    }

    long accum = 0;
    i = 0;
    for ( int shiftBy = 0; shiftBy < 32; shiftBy += 8 ) {
        accum |= (static_cast<long>(tmp[i] & 0xff)) << shiftBy;
        i++;
    }
    return accum;
}

void
FilePersistenceElement::signedInt2byteArrayDirect(unsigned char *arrRef, int start, long num) {
    int i;
    const int len = 4;
    unsigned char tmp[len];

    for ( i = 0; i < len; i++ ) {
        tmp[i] = static_cast<unsigned char>((num & (0xFFL << (8 * i))) >> (8 * i));
    }

    int cnt;
    for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
        arrRef[i] = tmp[cnt];
    }
}

void
FilePersistenceElement::signedInt2byteArrayInvert(unsigned char *arrRef, int start, long num) {
    int i;
    const int len = 4;
    unsigned char tmp[len];

    for ( i = 0; i < len; i++ ) {
        tmp[len - i - 1] = static_cast<unsigned char>((num & (0xFFL << (8 * i))) >> (8 * i));
    }

    int cnt;
    for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
        arrRef[i] = tmp[cnt];
    }
}

long
FilePersistenceElement::byteArray2longInvert(const unsigned char *arrRef, int start) {
    int i;
    const int len = 4;
    int cnt = 3;
    unsigned char tmp[len];

    for ( i = start; i < (start + len); i++ ) {
        tmp[cnt] = arrRef[i];
        cnt--;
    }

    long accum = 0;
    i = 0;
    for ( int shiftBy = 0; shiftBy < 32; shiftBy += 8 ) {
        accum |= (static_cast<long>(tmp[i] & 0xff)) << shiftBy;
        i++;
    }
    return accum;
}

float
FilePersistenceElement::byteArray2floatDirect(const unsigned char *arrRef, int start) {
    int i;
    const int len = 4;
    int cnt;
    unsigned char tmp[len];

    for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
        tmp[cnt] = arrRef[i];
    }

    unsigned int accum = 0;
    i = 0;
    for ( int shiftBy = 0; shiftBy < 32; shiftBy += 8 ) {
        accum |= static_cast<unsigned int>(tmp[i] & 0xff) << shiftBy;
        i++;
    }

    float out = 0.0F;
    std::memcpy(&out, &accum, sizeof(float));
    return out;
}

double
FilePersistenceElement::byteArray2doubleDirect(const unsigned char *arrRef, int start) {
    int i;
    const int len = 8;
    int cnt;
    unsigned char tmp[len];

    for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
        tmp[cnt] = arrRef[i];
    }

    unsigned long long accum = 0;
    i = 0;
    for ( int shiftBy = 0; shiftBy < 64; shiftBy += 8 ) {
        accum |= static_cast<unsigned long long>(tmp[i] & 0xff) << shiftBy;
        i++;
    }

    double out = 0.0;
    std::memcpy(&out, &accum, sizeof(double));
    return out;
}

float
FilePersistenceElement::byteArray2floatInvert(const unsigned char *arrRef, int start) {
    int i;
    const int len = 4;
    int cnt = 3;
    unsigned char tmp[len];
    for ( i = start; i < (start + len); i++ ) {
        tmp[cnt] = arrRef[i];
        cnt--;
    }

    unsigned int accum = 0;
    i = 0;
    for ( int shiftBy = 0; shiftBy < 32; shiftBy += 8 ) {
        accum |= static_cast<unsigned int>(tmp[i] & 0xff) << shiftBy;
        i++;
    }

    float out = 0.0F;
    std::memcpy(&out, &accum, sizeof(float));
    return out;
}

double
FilePersistenceElement::byteArray2doubleInvert(const unsigned char *arrRef, int start) {
    int i;
    const int len = 8;
    int cnt = 7;
    unsigned char tmp[len];
    for ( i = start; i < (start + len); i++ ) {
        tmp[cnt] = arrRef[i];
        cnt--;
    }

    unsigned long long accum = 0;
    i = 0;
    for ( int shiftBy = 0; shiftBy < 64; shiftBy += 8 ) {
        accum |= static_cast<unsigned long long>(tmp[i] & 0xff) << shiftBy;
        i++;
    }

    double out = 0.0;
    std::memcpy(&out, &accum, sizeof(double));
    return out;
}

int
FilePersistenceElement::byteArray2signedShortBE(const unsigned char *arrRef, int start) {
    return byteArray2signedShortInvert(arrRef, start);
}

void
FilePersistenceElement::signedShort2byteArrayBE(unsigned char *arrRef, int start, int num) {
    signedShort2byteArrayInvert(arrRef, start, num);
}

void
FilePersistenceElement::signedShort2byteArrayLE(unsigned char *arrRef, int start, int num) {
    signedShort2byteArrayDirect(arrRef, start, num);
}

int
FilePersistenceElement::byteArray2signedShortLE(const unsigned char *arrRef, int start) {
    return byteArray2signedShortDirect(arrRef, start);
}

long
FilePersistenceElement::byteArray2longBE(const unsigned char *arrRef, int start) {
    return byteArray2longInvert(arrRef, start);
}

long
FilePersistenceElement::byteArray2longLE(const unsigned char *arrRef, int start) {
    return byteArray2longDirect(arrRef, start);
}

float
FilePersistenceElement::byteArray2floatBE(const unsigned char *arrRef, int start) {
    return byteArray2floatInvert(arrRef, start);
}

void
FilePersistenceElement::float2byteArrayBE(unsigned char *arrRef, int start, float num) {
    unsigned int bits = 0;
    std::memcpy(&bits, &num, sizeof(unsigned int));
    const long a = static_cast<long>(bits);
    signedInt2byteArrayInvert(arrRef, start, a);
}

void
FilePersistenceElement::float2byteArrayLE(unsigned char *arrRef, int start, float num) {
    unsigned int bits = 0;
    std::memcpy(&bits, &num, sizeof(unsigned int));
    const long a = static_cast<long>(bits);
    signedInt2byteArrayDirect(arrRef, start, a);
}

float
FilePersistenceElement::byteArray2floatLE(const unsigned char *arrRef, int start) {
    return byteArray2floatDirect(arrRef, start);
}

double
FilePersistenceElement::byteArray2doubleLE(const unsigned char *arrRef, int start) {
    return byteArray2doubleDirect(arrRef, start);
}

double
FilePersistenceElement::byteArray2doubleBE(const unsigned char *arrRef, int start) {
    return byteArray2doubleInvert(arrRef, start);
}

int
FilePersistenceElement::readSignedShortLE(java::InputStream &is) {
    unsigned char byteBuffer2byte[2] = {0};
    readBytes(is, byteBuffer2byte, 2);
    return byteArray2signedShortLE(byteBuffer2byte, 0);
}

int
FilePersistenceElement::readSignedShortBE(java::InputStream &is) {
    unsigned char arr[2] = {0, 0};
    readBytes(is, arr, 2);
    return byteArray2signedShortBE(arr, 0);
}

void
FilePersistenceElement::writeSignedShortBE(java::OutputStream &os, int num) {
    unsigned char byteBuffer2byte[2] = {0};
    signedShort2byteArrayBE(byteBuffer2byte, 0, num);
    writeBytes(os, byteBuffer2byte, 2);
}

void
FilePersistenceElement::writeSignedShortLE(java::OutputStream &os, int num) {
    unsigned char byteBuffer2byte[2] = {0};
    signedShort2byteArrayLE(byteBuffer2byte, 0, num);
    writeBytes(os, byteBuffer2byte, 2);
}

/**
Pending to check. Is this really managing 64 bit long integers?
@param is
@return
*/
long
FilePersistenceElement::readLongLE(java::InputStream &is) {
    unsigned char bytesForLong[4] = {0};
    readBytes(is, bytesForLong, 4);
    return byteArray2longLE(bytesForLong, 0);
}

void
FilePersistenceElement::writeInt32LE(java::OutputStream &os, int num) {
    writeLongLE(os, static_cast<long>(num));
}

void
FilePersistenceElement::writeInt64LE(java::OutputStream &os, long long num) {
    const unsigned long long bits = static_cast<unsigned long long>(num);
    const int low = static_cast<int>(bits & 0xFFFFFFFFULL);
    const int high = static_cast<int>((bits >> 32) & 0xFFFFFFFFULL);
    writeInt32LE(os, low);
    writeInt32LE(os, high);
}

void
FilePersistenceElement::writeDoubleLE(java::OutputStream &os, double num) {
    unsigned long long bits = 0;
    std::memcpy(&bits, &num, sizeof(double));
    writeInt64LE(os, static_cast<long long>(bits));
}

/**
Pending to check. Is this really managing 64 bit long integers?
@param is
@return
*/
long
FilePersistenceElement::readLongBE(java::InputStream &is) {
    unsigned char bytesForLong[4] = {0};
    readBytes(is, bytesForLong, 4);
    return byteArray2longBE(bytesForLong, 0);
}

float
FilePersistenceElement::readFloatLE(java::InputStream &is) {
    unsigned char byteBuffer4byte[4] = {0};
    readBytes(is, byteBuffer4byte, 4);
    return byteArray2floatLE(byteBuffer4byte, 0);
}

double
FilePersistenceElement::readDoubleLE(java::InputStream &is) {
    unsigned char byteBuffer8byte[8] = {0};
    readBytes(is, byteBuffer8byte, 8);
    return byteArray2doubleLE(byteBuffer8byte, 0);
}

double
FilePersistenceElement::readDoubleBE(java::InputStream &is) {
    unsigned char byteBuffer8byte[8] = {0};
    readBytes(is, byteBuffer8byte, 8);
    return byteArray2doubleBE(byteBuffer8byte, 0);
}

float
FilePersistenceElement::readFloatBE(java::InputStream &is) {
    unsigned char byteBuffer4byte[4] = {0};
    readBytes(is, byteBuffer4byte, 4);
    return byteArray2floatBE(byteBuffer4byte, 0);
}

void
FilePersistenceElement::writeFloatBE(java::OutputStream &os, float num) {
    unsigned char byteBuffer4byte[4] = {0};
    float2byteArrayBE(byteBuffer4byte, 0, num);
    writeBytes(os, byteBuffer4byte, 4);
}

void
FilePersistenceElement::writeFloatLE(java::OutputStream &os, float num) {
    unsigned char byteBuffer4byte[4] = {0};
    float2byteArrayLE(byteBuffer4byte, 0, num);
    writeBytes(os, byteBuffer4byte, 4);
}

void
FilePersistenceElement::writeLongBE(java::OutputStream &os, long num) {
    unsigned char bytesForLong[4] = {0};
    signedInt2byteArrayInvert(bytesForLong, 0, num);
    writeBytes(os, bytesForLong, 4);
}

void
FilePersistenceElement::writeLongLE(java::OutputStream &os, long num) {
    unsigned char bytesForLong[4] = {0};
    signedInt2byteArrayDirect(bytesForLong, 0, num);
    writeBytes(os, bytesForLong, 4);
}

char *
FilePersistenceElement::readAsciiFixedSizeString(java::InputStream &is, int size) {
    if ( size <= 0 ) {
        return duplicateCString("");
    }

    /// OWN: returned to the caller.
    char *msg = static_cast<char *>(std::malloc(static_cast<size_t>(size) + 1));
    if ( msg == nullptr ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiFixedSizeString", "allocation failure");
        return duplicateCString("");
    }
    readBytes(is, reinterpret_cast<unsigned char *>(msg), size);
    msg[size] = '\0';

    unsigned char skip[1] = {0};
    readBytes(is, skip, 1);

    return msg;
}

char *
FilePersistenceElement::readAsciiString(java::InputStream &is) {
    unsigned char character[1] = {0};
    java::ArrayList<unsigned char> bytes(64);

    do {
        readBytes(is, character, 1);
        if ( character[0] != 0x00 ) {
            if ( !bytes.add(character[0]) ) {
                Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiString", "allocation failure");
                return duplicateCString("");
            }
        }
    } while ( character[0] != 0x00 );

    const size_t length = static_cast<size_t>(bytes.size());
    /// OWN: returned to the caller.
    char *msg = static_cast<char *>(std::malloc(length + 1));
    if ( msg == nullptr ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiString", "allocation failure");
        return duplicateCString("");
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = static_cast<char>(bytes.get(i));
    }
    msg[length] = '\0';
    return msg;
}

char *
FilePersistenceElement::readUtf8String(java::InputStream &is) {
    // The bytes of the string are its UTF-8 encoding
    return readAsciiString(is);
}

char *
FilePersistenceElement::readUtf8Line(java::InputStream &is) {
    // The bytes of the line are its UTF-8 encoding
    return readAsciiLine(is);
}

char *
FilePersistenceElement::readAsciiLine(java::InputStream &is) {
    java::ArrayList<unsigned char> bytes(64);

    int character = is.read();
    while ( character >= 0 && character != '\n' ) {
        if ( character != '\r' && !bytes.add(static_cast<unsigned char>(character)) ) {
            Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiLine", "allocation failure");
            return duplicateCString("");
        }
        character = is.read();
    }

    const size_t length = static_cast<size_t>(bytes.size());
    /// OWN: returned to the caller.
    char *msg = static_cast<char *>(std::malloc(length + 1));
    if ( msg == nullptr ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiLine", "allocation failure");
        return duplicateCString("");
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = static_cast<char>(bytes.get(i));
    }
    msg[length] = '\0';
    return msg;
}

bool
FilePersistenceElement::isInSet(unsigned char key, const unsigned char *setRef, int setLength) {
    for ( int i = 0; i < setLength; i++ ) {
        if ( key == setRef[i] ) {
            return true;
        }
    }
    return false;
}

char *
FilePersistenceElement::readAsciiToken(java::InputStream &is, const unsigned char *separatorsRef, int separatorsLength) {
    unsigned char character[1] = {0};
    java::ArrayList<unsigned char> bytes(64);

    do {
        readBytes(is, character, 1);
        if ( character[0] == 0x00 ) {
            break;
        }
        if ( !isInSet(character[0], separatorsRef, separatorsLength) ) {
            if ( !bytes.add(character[0]) ) {
                Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiToken", "allocation failure");
                return duplicateCString("");
            }
        }
    } while ( !isInSet(character[0], separatorsRef, separatorsLength) );

    const size_t length = static_cast<size_t>(bytes.size());
    /// OWN: returned to the caller.
    char *msg = static_cast<char *>(std::malloc(length + 1));
    if ( msg == nullptr ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiToken", "allocation failure");
        return duplicateCString("");
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = static_cast<char>(bytes.get(i));
    }
    msg[length] = '\0';
    return msg;
}

void
FilePersistenceElement::writeAsciiString(java::OutputStream &writer, const char *cadRef) {
    /// BORROW: parameter `cadRef`, string constant; valid in this function; never deleted here.
    const char *textRef = cadRef == nullptr ? "" : cadRef;
    const int textLength = static_cast<int>(std::strlen(textRef));
    if ( textLength > 0 ) {
        writeBytes(writer, reinterpret_cast<const unsigned char *>(textRef), textLength);
    }
    unsigned char end[1] = {'\0'};
    writeBytes(writer, end, 1);
}

void
FilePersistenceElement::writeUtf8String(java::OutputStream &writer, const char *cadRef) {
    /// BORROW: parameter `cadRef`, string constant; valid in this function; never deleted here.
    const char *textRef = cadRef == nullptr ? "" : cadRef;
    const int textLength = static_cast<int>(std::strlen(textRef));
    if ( textLength > 0 ) {
        writeBytes(writer, reinterpret_cast<const unsigned char *>(textRef), textLength);
    }
    unsigned char end[1] = {'\0'};
    writeBytes(writer, end, 1);
}

void
FilePersistenceElement::writeAsciiLine(java::OutputStream &writer, const char *cadRef) {
    /// BORROW: parameter `cadRef`, string constant; valid in this function; never deleted here.
    const char *textRef = cadRef == nullptr ? "" : cadRef;
    const int textLength = static_cast<int>(std::strlen(textRef));
    if ( textLength > 0 ) {
        writeBytes(writer, reinterpret_cast<const unsigned char *>(textRef), textLength);
    }
    unsigned char end[1] = {'\n'};
    writeBytes(writer, end, 1);
}

void
FilePersistenceElement::writeUtf8Line(java::OutputStream &writer, const char *cadRef) {
    /// BORROW: parameter `cadRef`, string constant; valid in this function; never deleted here.
    const char *textRef = cadRef == nullptr ? "" : cadRef;
    const int textLength = static_cast<int>(std::strlen(textRef));
    if ( textLength > 0 ) {
        writeBytes(writer, reinterpret_cast<const unsigned char *>(textRef), textLength);
    }
    unsigned char end[1] = {'\n'};
    writeBytes(writer, end, 1);
}

char *
FilePersistenceElement::duplicateCString(const char *textRef) {
    /// BORROW: parameter `textRef`, string constant; valid in this function; never deleted here.
    const char *sourceRef = textRef == nullptr ? "" : textRef;
    const size_t length = std::strlen(sourceRef);
    /// OWN: returned to the caller.
    char *copy = static_cast<char *>(std::malloc(length + 1));
    if ( copy == nullptr ) {
        return nullptr;
    }
    std::memcpy(copy, sourceRef, length + 1);
    return copy;
}


char *
FilePersistenceElement::joinCString3(const char *firstRef, const char *secondRef, const char *thirdRef) {
    /// BORROW: parameter `firstRef`, string constant; valid in this function; never deleted here.
    const char *firstTextRef = firstRef == nullptr ? "" : firstRef;
    /// BORROW: parameter `secondRef`, string constant; valid in this function; never deleted here.
    const char *secondTextRef = secondRef == nullptr ? "" : secondRef;
    /// BORROW: parameter `thirdRef`, string constant; valid in this function; never deleted here.
    const char *thirdTextRef = thirdRef == nullptr ? "" : thirdRef;

    const size_t firstLength = std::strlen(firstTextRef);
    const size_t secondLength = std::strlen(secondTextRef);
    const size_t thirdLength = std::strlen(thirdTextRef);
    /// OWN: returned to the caller.
    char *joined = static_cast<char *>(std::malloc(firstLength + secondLength + thirdLength + 1));
    if ( joined == nullptr ) {
        return nullptr;
    }

    std::memcpy(joined, firstTextRef, firstLength);
    std::memcpy(joined + firstLength, secondTextRef, secondLength);
    std::memcpy(joined + firstLength + secondLength, thirdTextRef, thirdLength);
    joined[firstLength + secondLength + thirdLength] = '\0';
    return joined;
}




bool
FilePersistenceElement::containsExistingLibrary(const char *pathListRef, char pathSeparator, const char *nativeLibnameRef) {
    if ( pathListRef == nullptr || nativeLibnameRef == nullptr || nativeLibnameRef[0] == '\0' ) {
        return false;
    }

    /// BORROW: `cursorRef`, parameter `pathListRef`; valid in this function; never deleted here.
    const char *tokenStartRef = pathListRef;
    while ( tokenStartRef != nullptr ) {
        /// BORROW: `tokenStartRef`; valid in this function; never deleted here.
        const char *cursorRef = tokenStartRef;
        while ( *cursorRef != '\0' && *cursorRef != pathSeparator ) {
            cursorRef++;
        }

        const size_t tokenLength = static_cast<size_t>(cursorRef - tokenStartRef);
        if ( tokenLength > 0 ) {
            /// OWN: deleted in this function.
            char *token = static_cast<char *>(std::malloc(tokenLength + 1));
            if ( token != nullptr ) {
                std::memcpy(token, tokenStartRef, tokenLength);
                token[tokenLength] = '\0';

                /// OWN: deleted in this function.
                char *fullPath = joinCString3(token, "/", nativeLibnameRef);
                if ( fullPath != nullptr ) {
                    java::File candidate(fullPath);
                    if ( candidate.exists() && candidate.canRead() && candidate.isFile() ) {
                        std::free(fullPath);
                        std::free(token);
                        return true;
                    }
                    std::free(fullPath);
                }
                std::free(token);
            }
        }

        if ( *cursorRef == '\0' ) {
            break;
        }
        tokenStartRef = cursorRef + 1;
    }

    return false;
}

bool
FilePersistenceElement::verifyLibrary(const char *libnameRef) {
    if ( libnameRef == nullptr || libnameRef[0] == '\0' ) {
        return false;
    }

    /// BORROW: string constant; valid in this function; never deleted here.
    const char *prefixRef = "";
    /// BORROW: string constant; valid in this function; never deleted here.
    const char *suffixRef = "";
    char separator = ':';
#if defined(_WIN32)
    suffixRef = ".dll";
    separator = ';';
#elif defined(__APPLE__)
    prefixRef = "lib";
    suffixRef = ".dylib";
#else
    prefixRef = "lib";
    suffixRef = ".so";
#endif

    /// OWN: deleted in this function.
    char *nativeLibname = joinCString3(prefixRef, libnameRef, suffixRef);
    if ( nativeLibname == nullptr ) {
        return false;
    }

    /// BORROW: result of `getenv`; valid in this function; never deleted here.
    const char *pathsRef = std::getenv("JAVA_LIBRARY_PATH");
    if ( pathsRef == nullptr || pathsRef[0] == '\0' ) {
        pathsRef = std::getenv("LD_LIBRARY_PATH");
    }

    bool exists = false;
    if ( pathsRef != nullptr && pathsRef[0] != '\0' ) {
        exists = containsExistingLibrary(pathsRef, separator, nativeLibname);
    }

#if !defined(_WIN32)
    if ( !exists ) {
        /// BORROW: string constants; never deleted.
        const char *fallbackUnixPathsRef[] = {
            "/lib", "/usr/lib", "/usr/local/lib", "/usr/X11R6/lib",
            "/usr/X11R6/lib64", "/usr/openwin/lib", "/usr/dt/lib",
            "/lib64", "/usr/lib64", "/usr/local/lib64"
        };
        for ( size_t i = 0; i < sizeof(fallbackUnixPathsRef) / sizeof(fallbackUnixPathsRef[0]); i++ ) {
            /// OWN: deleted in this function.
            char *candidate = joinCString3(fallbackUnixPathsRef[i], "/", nativeLibname);
            if ( candidate != nullptr ) {
                java::File file(candidate);
                if ( file.exists() && file.canRead() && file.isFile() ) {
                    exists = true;
                    std::free(candidate);
                    break;
                }
                std::free(candidate);
            }
        }
    }
#endif

    std::free(nativeLibname);
    return exists;
}

bool
FilePersistenceElement::checkDirectory(const char *dirNameRef) {
    if ( dirNameRef == nullptr || dirNameRef[0] == '\0' ) {
        java::System::err.print("Directory name is empty.\n");
        return false;
    }

    java::File directory(dirNameRef);
    if ( directory.exists() && !directory.isDirectory() ) {
        java::System::err.printf(
            "Directory %s can not be created, because a file with that name already exists (not overwriten).\n",
            dirNameRef);
        return false;
    }

    if ( !directory.exists() ) {
        if ( !directory.mkdirs() ) {
            java::System::err.printf(
                "Directory %s can not be created, check permisions and available free disk space.\n",
                dirNameRef);
            return false;
        }
    }

    if ( !directory.canRead() || !directory.canWrite() ) {
        java::System::err.printf(
            "Directory %s is not accessible for read/write operations.\n",
            dirNameRef);
        return false;
    }

    return true;
}

/**
Given a filename, this method extract its extension and return it.
\todo : This method will fail when directory path or filename contains
more than one dot.  Needs to be fixed.
@param fd
@return file extension
*/
char *
FilePersistenceElement::extractExtensionFromFile(const java::File &fd) {
    java::String javaFilename = fd.getName();
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *rawRef = javaFilename.c_str();
    if ( rawRef == nullptr || rawRef[0] == '\0' ) {
        javaFilename.dispose();
        return duplicateCString("");
    }

    /// BORROW: `rawRef`, `dotRef`; valid in this function; never deleted here.
    const char *extensionRef = rawRef;
    /// BORROW: `rawRef`, `dotRef`; valid in this function; never deleted here.
    const char *cursorRef = rawRef;
    while ( true ) {
        /// BORROW: result of `strchr`; valid in this function; never deleted here.
        const char *dotRef = std::strchr(cursorRef, '.');
        if ( dotRef == nullptr ) {
            break;
        }
        extensionRef = dotRef + 1;
        cursorRef = dotRef + 1;
    }

    /// OWN: returned to the caller.
    char *output = duplicateCString(extensionRef);
    javaFilename.dispose();
    return output;
}

// Checked operations (see PersistenceStatus)

namespace {

// Access to the protected fields of `java::ByteArrayInputStream` (the index
// of the next byte and the end of the data), which Java gives to subclasses.
class ByteArrayInputStreamFields : public java::ByteArrayInputStream {
  public:
    static int java::ByteArrayInputStream::*position() { return &ByteArrayInputStreamFields::pos; }
    static int java::ByteArrayInputStream::*end() { return &ByteArrayInputStreamFields::count; }
};

// The channel of a file stream, or nullptr for other streams
/// BORROW (return): channel of the file stream, or null for other streams; valid while the stream
/// lives; never deleted.
java::FileChannel *
channelOf(java::InputStream &is) {
    /// BORROW: `is`; valid in this function; never deleted here.
    java::FileInputStream *fileRef = dynamic_cast<java::FileInputStream *>(&is);
    return fileRef != nullptr ? fileRef->getChannel() : nullptr;
}

/// BORROW (return): channel of the file stream, or null for other streams; valid while the stream
/// lives; never deleted.
java::FileChannel *
channelOf(java::OutputStream &os) {
    /// BORROW: `os`; valid in this function; never deleted here.
    java::FileOutputStream *fileRef = dynamic_cast<java::FileOutputStream *>(&os);
    return fileRef != nullptr ? fileRef->getChannel() : nullptr;
}

// False for a file stream whose file could not be opened
bool
isOpen(java::InputStream &is) {
    /// BORROW: `is`; valid in this function; never deleted here.
    java::FileInputStream *fileRef = dynamic_cast<java::FileInputStream *>(&is);
    return fileRef == nullptr || fileRef->getFD().valid();
}

bool
isOpen(java::OutputStream &os) {
    /// BORROW: `os`; valid in this function; never deleted here.
    java::FileOutputStream *fileRef = dynamic_cast<java::FileOutputStream *>(&os);
    return fileRef == nullptr || fileRef->getFD().valid();
}

}

int
FilePersistenceElement::readBytesChecked(java::InputStream &is, unsigned char *bytesBufferRef, int length,
                                     int *bytesReadRef) {
    if ( bytesReadRef != nullptr ) {
        *bytesReadRef = 0;
    }
    if ( bytesBufferRef == nullptr || length < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( !isOpen(is) ) {
        return PERSISTENCE_IO_ERROR;
    }
    int offset = 0;
    int status = PERSISTENCE_OK;
    try {
        while ( offset < length ) {
            const int n = is.read(bytesBufferRef, offset, length - offset);
            if ( n <= 0 ) {
                break;
            }
            offset += n;
        }
        if ( offset < length ) {
            status = PERSISTENCE_END_OF_STREAM;
        }
    }
    catch ( const java::IOException & ) {
        status = PERSISTENCE_IO_ERROR;
    }
    if ( bytesReadRef != nullptr ) {
        *bytesReadRef = offset;
    }
    return status;
}

int
FilePersistenceElement::readAsciiLineChecked(java::InputStream &is, java::String *lineRef) {
    if ( lineRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    java::String text;
    unsigned char character[1] = {0};
    bool anyByte = false;
    while ( true ) {
        const int status = readBytesChecked(is, character, 1);
        if ( status != PERSISTENCE_OK ) {
            if ( status == PERSISTENCE_END_OF_STREAM && anyByte ) {
                break;
            }
            return status;
        }
        anyByte = true;
        if ( character[0] == '\n' ) {
            break;
        }
        if ( character[0] != '\r' && character[0] != 0x00 ) {
            text += static_cast<char>(character[0]);
        }
    }
    *lineRef = text;
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::writeBytesChecked(java::OutputStream &os, const unsigned char *bytesBufferRef, int length) {
    if ( bytesBufferRef == nullptr || length < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( !isOpen(os) ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        os.write(bytesBufferRef, 0, length);
    }
    catch ( const java::IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::flushChecked(java::OutputStream &os) {
    if ( !isOpen(os) ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        os.flush();
    }
    catch ( const java::IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::closeChecked(java::OutputStream &os) {
    if ( !isOpen(os) ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        os.close();
    }
    catch ( const java::IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::readInt8(java::InputStream &is, int *valueRef) {
    unsigned char arr[1] = {0};
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 1);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2signedByte(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt8(java::InputStream &is, int *valueRef) {
    unsigned char arr[1] = {0};
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 1);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedByte(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt16LE(java::InputStream &is, int *valueRef) {
    unsigned char arr[2] = {0, 0};
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = static_cast<int>(static_cast<short>(byteArray2unsignedShortLE(arr, 0)));
    }
    return status;
}

int
FilePersistenceElement::readInt16BE(java::InputStream &is, int *valueRef) {
    unsigned char arr[2] = {0, 0};
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = static_cast<int>(static_cast<short>(byteArray2unsignedShortBE(arr, 0)));
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt16LE(java::InputStream &is, int *valueRef) {
    unsigned char arr[2] = {0, 0};
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedShortLE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt16BE(java::InputStream &is, int *valueRef) {
    unsigned char arr[2] = {0, 0};
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedShortBE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32LE(java::InputStream &is, int *valueRef) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2signedIntLE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32BE(java::InputStream &is, int *valueRef) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2signedIntBE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt32LE(java::InputStream &is, unsigned int *valueRef) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedIntLE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt32BE(java::InputStream &is, unsigned int *valueRef) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedIntBE(arr, 0);
    }
    return status;
}

// Positioning

int
FilePersistenceElement::seek(java::InputStream &is, long position) {
    if ( position < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    /// BORROW: result of `channelOf`; valid in this function; never deleted here.
    java::FileChannel *channelRef = channelOf(is);
    if ( channelRef != nullptr ) {
        if ( !channelRef->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            channelRef->position(position);
        }
        catch ( const java::IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
        return PERSISTENCE_OK;
    }
    /// BORROW: `is`; valid in this function; never deleted here.
    java::ByteArrayInputStream *bytesRef = dynamic_cast<java::ByteArrayInputStream *>(&is);
    if ( bytesRef != nullptr ) {
        if ( position > bytesRef->*ByteArrayInputStreamFields::end() ) {
            return PERSISTENCE_IO_ERROR;
        }
        bytesRef->*ByteArrayInputStreamFields::position() = static_cast<int>(position);
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

int
FilePersistenceElement::tell(java::InputStream &is, long *positionRef) {
    if ( positionRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    /// BORROW: result of `channelOf`; valid in this function; never deleted here.
    java::FileChannel *channelRef = channelOf(is);
    if ( channelRef != nullptr ) {
        if ( !channelRef->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *positionRef = channelRef->position();
        }
        catch ( const java::IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
        return PERSISTENCE_OK;
    }
    /// BORROW: `is`; valid in this function; never deleted here.
    java::ByteArrayInputStream *bytesRef = dynamic_cast<java::ByteArrayInputStream *>(&is);
    if ( bytesRef != nullptr ) {
        *positionRef = bytesRef->*ByteArrayInputStreamFields::position();
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

int
FilePersistenceElement::skipBytes(java::InputStream &is, long count) {
    if ( count < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    long here = 0;
    long total = 0;
    if ( tell(is, &here) == PERSISTENCE_OK && length(is, &total) == PERSISTENCE_OK ) {
        // A seekable stream: stop at the end of the data
        const long target = here + count > total ? total : here + count;
        const int status = seek(is, target);
        if ( status != PERSISTENCE_OK ) {
            return status;
        }
        return target < here + count ? PERSISTENCE_END_OF_STREAM : PERSISTENCE_OK;
    }
    if ( !isOpen(is) ) {
        return PERSISTENCE_IO_ERROR;
    }
    long skipped = 0;
    try {
        while ( skipped < count ) {
            const long n = is.skip(count - skipped);
            if ( n <= 0 ) {
                break;
            }
            skipped += n;
        }
    }
    catch ( const java::IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
    return skipped < count ? PERSISTENCE_END_OF_STREAM : PERSISTENCE_OK;
}

int
FilePersistenceElement::length(java::InputStream &is, long *lengthRef) {
    if ( lengthRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    /// BORROW: result of `channelOf`; valid in this function; never deleted here.
    java::FileChannel *channelRef = channelOf(is);
    if ( channelRef != nullptr ) {
        if ( !channelRef->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *lengthRef = channelRef->size();
        }
        catch ( const java::IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
        return PERSISTENCE_OK;
    }
    /// BORROW: `is`; valid in this function; never deleted here.
    java::ByteArrayInputStream *bytesRef = dynamic_cast<java::ByteArrayInputStream *>(&is);
    if ( bytesRef != nullptr ) {
        *lengthRef = bytesRef->*ByteArrayInputStreamFields::end();
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

int
FilePersistenceElement::seekOutput(java::OutputStream &os, long position) {
    if ( position < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    /// BORROW: result of `channelOf`; valid in this function; never deleted here.
    java::FileChannel *channelRef = channelOf(os);
    if ( channelRef == nullptr ) {
        return PERSISTENCE_NOT_SEEKABLE;
    }
    if ( !channelRef->isOpen() ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        channelRef->position(position);
    }
    catch ( const java::IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::tellOutput(java::OutputStream &os, long *positionRef) {
    if ( positionRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    /// BORROW: result of `channelOf`; valid in this function; never deleted here.
    java::FileChannel *channelRef = channelOf(os);
    if ( channelRef != nullptr ) {
        if ( !channelRef->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *positionRef = channelRef->position();
        }
        catch ( const java::IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
        return PERSISTENCE_OK;
    }
    /// BORROW: `os`; valid in this function; never deleted here.
    java::ByteArrayOutputStream *bytesRef = dynamic_cast<java::ByteArrayOutputStream *>(&os);
    if ( bytesRef != nullptr ) {
        *positionRef = bytesRef->size();
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

// Byte arrays

int
FilePersistenceElement::byteArray2signedByte(const unsigned char *arrRef, int start) {
    return static_cast<int>(static_cast<signed char>(arrRef[start]));
}

int
FilePersistenceElement::byteArray2unsignedByte(const unsigned char *arrRef, int start) {
    return static_cast<int>(arrRef[start]);
}

int
FilePersistenceElement::byteArray2unsignedShortLE(const unsigned char *arrRef, int start) {
    return static_cast<int>(arrRef[start]) | (static_cast<int>(arrRef[start + 1]) << 8);
}

int
FilePersistenceElement::byteArray2unsignedShortBE(const unsigned char *arrRef, int start) {
    return (static_cast<int>(arrRef[start]) << 8) | static_cast<int>(arrRef[start + 1]);
}

unsigned int
FilePersistenceElement::byteArray2unsignedIntLE(const unsigned char *arrRef, int start) {
    return static_cast<unsigned int>(arrRef[start])
        | (static_cast<unsigned int>(arrRef[start + 1]) << 8)
        | (static_cast<unsigned int>(arrRef[start + 2]) << 16)
        | (static_cast<unsigned int>(arrRef[start + 3]) << 24);
}

unsigned int
FilePersistenceElement::byteArray2unsignedIntBE(const unsigned char *arrRef, int start) {
    return (static_cast<unsigned int>(arrRef[start]) << 24)
        | (static_cast<unsigned int>(arrRef[start + 1]) << 16)
        | (static_cast<unsigned int>(arrRef[start + 2]) << 8)
        | static_cast<unsigned int>(arrRef[start + 3]);
}

// Two's complement conversion without implementation-defined casts
static int
unsignedToSignedInt(unsigned int bits) {
    if ( bits <= 0x7fffffffU ) {
        return static_cast<int>(bits);
    }
    return -static_cast<int>(~bits) - 1;
}

int
FilePersistenceElement::byteArray2signedIntLE(const unsigned char *arrRef, int start) {
    return unsignedToSignedInt(byteArray2unsignedIntLE(arrRef, start));
}

int
FilePersistenceElement::byteArray2signedIntBE(const unsigned char *arrRef, int start) {
    return unsignedToSignedInt(byteArray2unsignedIntBE(arrRef, start));
}

void
FilePersistenceElement::signedInt2byteArrayLE(unsigned char *arrRef, int start, int num) {
    const unsigned int bits = static_cast<unsigned int>(num);
    arrRef[start] = static_cast<unsigned char>(bits & 0xff);
    arrRef[start + 1] = static_cast<unsigned char>((bits >> 8) & 0xff);
    arrRef[start + 2] = static_cast<unsigned char>((bits >> 16) & 0xff);
    arrRef[start + 3] = static_cast<unsigned char>((bits >> 24) & 0xff);
}

void
FilePersistenceElement::signedInt2byteArrayBE(unsigned char *arrRef, int start, int num) {
    const unsigned int bits = static_cast<unsigned int>(num);
    arrRef[start] = static_cast<unsigned char>((bits >> 24) & 0xff);
    arrRef[start + 1] = static_cast<unsigned char>((bits >> 16) & 0xff);
    arrRef[start + 2] = static_cast<unsigned char>((bits >> 8) & 0xff);
    arrRef[start + 3] = static_cast<unsigned char>(bits & 0xff);
}

void
FilePersistenceElement::writeUnsignedShortLE(java::OutputStream &os, int num) {
    unsigned char arr[2];
    arr[0] = static_cast<unsigned char>(num & 0xff);
    arr[1] = static_cast<unsigned char>((num >> 8) & 0xff);
    writeBytes(os, arr, 2);
}

void
FilePersistenceElement::writeUnsignedShortBE(java::OutputStream &os, int num) {
    unsigned char arr[2];
    arr[0] = static_cast<unsigned char>((num >> 8) & 0xff);
    arr[1] = static_cast<unsigned char>(num & 0xff);
    writeBytes(os, arr, 2);
}

void
FilePersistenceElement::writeInt32BE(java::OutputStream &os, int num) {
    unsigned char arr[4];
    signedInt2byteArrayBE(arr, 0, num);
    writeBytes(os, arr, 4);
}

void
FilePersistenceElement::writeUnsignedInt32LE(java::OutputStream &os, unsigned int num) {
    unsigned char arr[4];
    arr[0] = static_cast<unsigned char>(num & 0xff);
    arr[1] = static_cast<unsigned char>((num >> 8) & 0xff);
    arr[2] = static_cast<unsigned char>((num >> 16) & 0xff);
    arr[3] = static_cast<unsigned char>((num >> 24) & 0xff);
    writeBytes(os, arr, 4);
}

void
FilePersistenceElement::writeUnsignedInt32BE(java::OutputStream &os, unsigned int num) {
    unsigned char arr[4];
    arr[0] = static_cast<unsigned char>((num >> 24) & 0xff);
    arr[1] = static_cast<unsigned char>((num >> 16) & 0xff);
    arr[2] = static_cast<unsigned char>((num >> 8) & 0xff);
    arr[3] = static_cast<unsigned char>(num & 0xff);
    writeBytes(os, arr, 4);
}

// Instance channel

FilePersistenceElement::FilePersistenceElement():
    channelInputRef(nullptr), channelOutputRef(nullptr),
    ownedInput(nullptr), ownedOutput(nullptr), channelPosition(0)
{
}

FilePersistenceElement::FilePersistenceElement(java::InputStream *inputRef):
    channelInputRef(inputRef), channelOutputRef(nullptr),
    ownedInput(nullptr), ownedOutput(nullptr), channelPosition(0)
{
    long here = 0;
    if ( inputRef != nullptr && tell(*inputRef, &here) == PERSISTENCE_OK ) {
        channelPosition = here;
    }
}

FilePersistenceElement::FilePersistenceElement(java::OutputStream *outputRef):
    channelInputRef(nullptr), channelOutputRef(outputRef),
    ownedInput(nullptr), ownedOutput(nullptr), channelPosition(0)
{
    long here = 0;
    if ( outputRef != nullptr && tellOutput(*outputRef, &here) == PERSISTENCE_OK ) {
        channelPosition = here;
    }
}

FilePersistenceElement::~FilePersistenceElement()
{
    FilePersistenceElement::close();
}

FilePersistenceElement *
FilePersistenceElement::open(const char *fileNameRef, OpenMode mode)
{
    if ( fileNameRef == nullptr ) {
        return nullptr;
    }
    /// OWN: returned to the caller.
    FilePersistenceElement *element = nullptr;
    if ( mode == OPEN_WRITE ) {
        /// OWN: deleted in this function, handed to `ownedOutput`.
        java::FileOutputStream *stream = new java::FileOutputStream(fileNameRef);
        if ( !stream->getFD().valid() ) {
            delete stream;
            return nullptr;
        }
        element = new FilePersistenceElement(stream);
        element->ownedOutput = stream;
    }
    else {
        /// OWN: deleted in this function, handed to `ownedInput`.
        java::FileInputStream *stream = new java::FileInputStream(fileNameRef);
        if ( !stream->getFD().valid() ) {
            delete stream;
            return nullptr;
        }
        element = new FilePersistenceElement(stream);
        element->ownedInput = stream;
    }
    return element;
}

FilePersistenceElement *
FilePersistenceElement::ofBytes(const unsigned char *dataRef, int length)
{
    /// OWN: handed to `ownedInput`.
    java::InputStream *stream = new java::ByteArrayInputStream(dataRef, length);
    /// OWN: returned to the caller.
    FilePersistenceElement *element = new FilePersistenceElement(stream);
    element->ownedInput = stream;
    return element;
}

bool
FilePersistenceElement::isSeekable()
{
    long here = 0;
    if ( channelInputRef != nullptr ) {
        return length(*channelInputRef, &here) == PERSISTENCE_OK;
    }
    return channelOutputRef != nullptr && channelOf(*channelOutputRef) != nullptr;
}

int
FilePersistenceElement::position(long *offsetRef)
{
    if ( offsetRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    *offsetRef = channelPosition;
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::seek(long offset)
{
    if ( offset < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    int status = PERSISTENCE_IO_ERROR;
    if ( channelInputRef != nullptr ) {
        long total = 0;
        if ( length(*channelInputRef, &total) == PERSISTENCE_OK && offset > total ) {
            return PERSISTENCE_END_OF_STREAM;
        }
        status = seek(*channelInputRef, offset);
    }
    else if ( channelOutputRef != nullptr ) {
        status = seekOutput(*channelOutputRef, offset);
    }
    if ( status == PERSISTENCE_OK ) {
        channelPosition = offset;
    }
    return status;
}

int
FilePersistenceElement::skip(long count)
{
    if ( count < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( channelInputRef == nullptr ) {
        return PERSISTENCE_IO_ERROR;
    }
    long total = 0;
    if ( length(*channelInputRef, &total) == PERSISTENCE_OK ) {
        if ( channelPosition + count > total ) {
            seek(total);
            return PERSISTENCE_END_OF_STREAM;
        }
        return seek(channelPosition + count);
    }
    long skipped = 0;
    while ( skipped < count ) {
        long done = channelInputRef->skip(count - skipped);
        if ( done <= 0 ) {
            if ( channelInputRef->read() < 0 ) {
                break;
            }
            done = 1;
        }
        skipped += done;
    }
    channelPosition += skipped;
    return skipped < count ? PERSISTENCE_END_OF_STREAM : PERSISTENCE_OK;
}

int
FilePersistenceElement::length(long *sizeRef)
{
    if ( sizeRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    *sizeRef = -1;
    if ( channelInputRef != nullptr ) {
        if ( length(*channelInputRef, sizeRef) != PERSISTENCE_OK ) {
            *sizeRef = -1;
        }
        return PERSISTENCE_OK;
    }
    /// BORROW: result of `channelOf`; valid in this function; never deleted here.
    java::FileChannel *channelRef = channelOutputRef == nullptr ? nullptr : channelOf(*channelOutputRef);
    if ( channelRef != nullptr && channelRef->isOpen() ) {
        try {
            *sizeRef = channelRef->size();
        }
        catch ( const java::IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
    }
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::readFully(unsigned char *bufferRef, int count)
{
    if ( channelInputRef == nullptr ) {
        return PERSISTENCE_IO_ERROR;
    }
    int done = 0;
    const int status = readBytesChecked(*channelInputRef, bufferRef, count, &done);
    channelPosition += done;
    return status;
}

int
FilePersistenceElement::readByteOrEnd()
{
    if ( channelInputRef == nullptr ) {
        return -1;
    }
    const int value = channelInputRef->read();
    if ( value >= 0 ) {
        channelPosition++;
    }
    return value;
}

int
FilePersistenceElement::writeFully(const unsigned char *bufferRef, int count)
{
    if ( channelOutputRef == nullptr ) {
        return PERSISTENCE_IO_ERROR;
    }
    const int status = writeBytesChecked(*channelOutputRef, bufferRef, count);
    if ( status == PERSISTENCE_OK ) {
        channelPosition += count;
    }
    return status;
}

void
FilePersistenceElement::reverseScalar(unsigned char *arrRef, int size)
{
    int i;
    for ( i = 0; i < size / 2; i++ ) {
        const unsigned char swap = arrRef[i];
        arrRef[i] = arrRef[size - 1 - i];
        arrRef[size - 1 - i] = swap;
    }
}

void
FilePersistenceElement::double2byteArrayLE(unsigned char *arrRef, int start, double num)
{
    unsigned long long bits = 0;
    std::memcpy(&bits, &num, sizeof(double));
    int i;
    for ( i = 0; i < 8; i++ ) {
        arrRef[start + i] = static_cast<unsigned char>((bits >> (8 * i)) & 0xff);
    }
}

int
FilePersistenceElement::readInt8(int *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 1);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2signedByte(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt8(int *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 1);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedByte(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt16LE(int *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        // As Java, `(short)`: the helper does not extend the sign
        *valueRef = static_cast<short>(byteArray2signedShortLE(scalar, 0));
    }
    return status;
}

int
FilePersistenceElement::readInt16BE(int *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        // As Java, `(short)`: the helper does not extend the sign
        *valueRef = static_cast<short>(byteArray2signedShortBE(scalar, 0));
    }
    return status;
}

int
FilePersistenceElement::readUInt16LE(int *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedShortLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt16BE(int *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedShortBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32LE(int *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2signedIntLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32BE(int *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2signedIntBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt32LE(unsigned int *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedIntLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt32BE(unsigned int *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedIntBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt64LE(long long *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
        const unsigned long long low = byteArray2unsignedIntLE(scalar, 0);
        const unsigned long long high = byteArray2unsignedIntLE(scalar, 4);
        *valueRef = static_cast<long long>((high << 32) | low);
    }
    return status;
}

int
FilePersistenceElement::readInt64BE(long long *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
        const unsigned long long high = byteArray2unsignedIntBE(scalar, 0);
        const unsigned long long low = byteArray2unsignedIntBE(scalar, 4);
        *valueRef = static_cast<long long>((high << 32) | low);
    }
    return status;
}

int
FilePersistenceElement::readFloat32LE(float *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2floatLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readFloat32BE(float *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2floatBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readFloat64LE(double *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2doubleLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readFloat64BE(double *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2doubleBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readBoolean(bool *valueRef)
{
    if ( valueRef == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 1);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = scalar[0] != 0;
    }
    return status;
}

int
FilePersistenceElement::readBytes(unsigned char *bufferRef, int offset, int count)
{
    if ( bufferRef == nullptr || offset < 0 || count < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    return readFully(bufferRef + offset, count);
}

int
FilePersistenceElement::readFixedSizeAsciiString(int size, java::String *textRef)
{
    if ( textRef == nullptr || size < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    /// OWN: deleted in this function.
    char *bytes = static_cast<char *>(std::malloc(static_cast<size_t>(size) + 1));
    if ( bytes == nullptr ) {
        return PERSISTENCE_IO_ERROR;
    }
    const int status = readFully(reinterpret_cast<unsigned char *>(bytes), size);
    bytes[size] = '\0';
    if ( status == PERSISTENCE_OK ) {
        *textRef = bytes;
    }
    std::free(bytes);
    return status;
}

int
FilePersistenceElement::readDelimited(const unsigned char *separatorsRef, int separatorsLength, bool untilEnd,
                                      java::String *textRef)
{
    if ( textRef == nullptr || separatorsRef == nullptr || separatorsLength < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    java::ArrayList<unsigned char> bytes(64);
    int value = readByteOrEnd();
    const bool empty = value < 0;
    while ( value >= 0 && !isInSet(static_cast<unsigned char>(value), separatorsRef, separatorsLength) ) {
        if ( value != '\r' || separatorsRef[0] != '\n' ) {
            if ( !bytes.add(static_cast<unsigned char>(value)) ) {
                return PERSISTENCE_IO_ERROR;
            }
        }
        value = readByteOrEnd();
    }
    if ( value < 0 && (!untilEnd || empty) ) {
        return PERSISTENCE_END_OF_STREAM;
    }
    const size_t count = static_cast<size_t>(bytes.size());
    /// OWN: deleted in this function.
    char *msg = static_cast<char *>(std::malloc(count + 1));
    if ( msg == nullptr ) {
        return PERSISTENCE_IO_ERROR;
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = static_cast<char>(bytes.get(i));
    }
    msg[count] = '\0';
    *textRef = msg;
    std::free(msg);
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::readAsciiString(java::String *textRef)
{
    const unsigned char terminator[1] = {0x00};
    return readDelimited(terminator, 1, false, textRef);
}

int
FilePersistenceElement::readUtf8String(java::String *textRef)
{
    return readAsciiString(textRef);
}

int
FilePersistenceElement::readAsciiLine(java::String *textRef)
{
    const unsigned char terminator[1] = {'\n'};
    return readDelimited(terminator, 1, true, textRef);
}

int
FilePersistenceElement::readUtf8Line(java::String *textRef)
{
    return readAsciiLine(textRef);
}

int
FilePersistenceElement::readAsciiToken(const unsigned char *separatorsRef, int separatorsLength, java::String *textRef)
{
    return readDelimited(separatorsRef, separatorsLength, true, textRef);
}

int
FilePersistenceElement::writeInt8(int value)
{
    scalar[0] = static_cast<unsigned char>(value & 0xff);
    return writeFully(scalar, 1);
}

int
FilePersistenceElement::writeInt16LE(int value)
{
    signedShort2byteArrayLE(scalar, 0, value);
    return writeFully(scalar, 2);
}

int
FilePersistenceElement::writeInt16BE(int value)
{
    signedShort2byteArrayBE(scalar, 0, value);
    return writeFully(scalar, 2);
}

int
FilePersistenceElement::writeInt32LE(int value)
{
    signedInt2byteArrayLE(scalar, 0, value);
    return writeFully(scalar, 4);
}

int
FilePersistenceElement::writeInt32BE(int value)
{
    signedInt2byteArrayBE(scalar, 0, value);
    return writeFully(scalar, 4);
}

int
FilePersistenceElement::writeInt64LE(long long value)
{
    const unsigned long long bits = static_cast<unsigned long long>(value);
    signedInt2byteArrayLE(scalar, 0, static_cast<int>(bits & 0xFFFFFFFFULL));
    signedInt2byteArrayLE(scalar, 4, static_cast<int>((bits >> 32) & 0xFFFFFFFFULL));
    return writeFully(scalar, 8);
}

int
FilePersistenceElement::writeInt64BE(long long value)
{
    const unsigned long long bits = static_cast<unsigned long long>(value);
    signedInt2byteArrayBE(scalar, 0, static_cast<int>((bits >> 32) & 0xFFFFFFFFULL));
    signedInt2byteArrayBE(scalar, 4, static_cast<int>(bits & 0xFFFFFFFFULL));
    return writeFully(scalar, 8);
}

int
FilePersistenceElement::writeFloat32LE(float value)
{
    float2byteArrayLE(scalar, 0, value);
    return writeFully(scalar, 4);
}

int
FilePersistenceElement::writeFloat32BE(float value)
{
    float2byteArrayBE(scalar, 0, value);
    return writeFully(scalar, 4);
}

int
FilePersistenceElement::writeFloat64LE(double value)
{
    double2byteArrayLE(scalar, 0, value);
    return writeFully(scalar, 8);
}

int
FilePersistenceElement::writeFloat64BE(double value)
{
    double2byteArrayLE(scalar, 0, value);
    reverseScalar(scalar, 8);
    return writeFully(scalar, 8);
}

int
FilePersistenceElement::writeBoolean(bool value)
{
    scalar[0] = value ? 1 : 0;
    return writeFully(scalar, 1);
}

int
FilePersistenceElement::writeBytes(const unsigned char *bufferRef, int offset, int count)
{
    if ( bufferRef == nullptr || offset < 0 || count < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    return writeFully(bufferRef + offset, count);
}

int
FilePersistenceElement::writeText(const char *textRef, unsigned char terminator)
{
    const int count = textRef == nullptr ? 0 : static_cast<int>(std::strlen(textRef));
    int status = writeFully(reinterpret_cast<const unsigned char *>(textRef == nullptr ? "" : textRef), count);
    if ( status == PERSISTENCE_OK ) {
        scalar[0] = terminator;
        status = writeFully(scalar, 1);
    }
    return status;
}

int
FilePersistenceElement::writeAsciiString(const char *textRef)
{
    return writeText(textRef, 0x00);
}

int
FilePersistenceElement::writeUtf8String(const char *textRef)
{
    return writeText(textRef, 0x00);
}

int
FilePersistenceElement::writeAsciiLine(const char *textRef)
{
    return writeText(textRef, '\n');
}

int
FilePersistenceElement::writeUtf8Line(const char *textRef)
{
    return writeText(textRef, '\n');
}

int
FilePersistenceElement::flush()
{
    return channelOutputRef == nullptr ? PERSISTENCE_OK : flushChecked(*channelOutputRef);
}

int
FilePersistenceElement::close()
{
    int status = PERSISTENCE_OK;
    if ( channelInputRef != nullptr ) {
        channelInputRef->close();
        delete ownedInput;
    }
    if ( channelOutputRef != nullptr ) {
        status = closeChecked(*channelOutputRef);
        delete ownedOutput;
    }
    channelInputRef = nullptr;
    channelOutputRef = nullptr;
    ownedInput = nullptr;
    ownedOutput = nullptr;
    return status;
}
