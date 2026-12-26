#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __TURBOC__
#include <dir.h>
#else
#include <unistd.h>
#endif

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/FileInputStream.h"
#include "java/io/File.h"
#include "java/io/FileOutputStream.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "java/io/TemporaryFile.h"

// Signed and unsigned values at their limits, in both byte orders

TEST(FilePersistenceElementTest, signedAndUnsigned16)
{
    // 1. Arrange
    const unsigned char bytes[] = {0xff, 0x7f, 0x00, 0x80, 0xff, 0xff};

    // Action
    const long int maximumLE = FilePersistenceElement::byteArray2unsignedShortLE(bytes, 0);
    const long int minimumLE = FilePersistenceElement::byteArray2unsignedShortLE(bytes, 2);
    const long int allOnesLE = FilePersistenceElement::byteArray2unsignedShortLE(bytes, 4);
    const long int maximumBE = FilePersistenceElement::byteArray2unsignedShortBE(bytes, 0);
    const long int minimumBE = FilePersistenceElement::byteArray2unsignedShortBE(bytes, 2);

    // Assert
    EXPECT_EQ(0x7fff, maximumLE);
    EXPECT_EQ(0x8000, minimumLE);
    EXPECT_EQ(0xffff, allOnesLE);
    EXPECT_EQ(0xff7f, maximumBE);
    EXPECT_EQ(0x0080, minimumBE);

    // 1. Arrange
    ByteArrayInputStream is(bytes, 6);
    int maximum = 0;
    int minimum = 0;
    long wide = 0;
    ByteArrayInputStream be(bytes, 6);
    int signedBE = 0;
    long unsignedBE = 0;

    // Action
    const int maximumStatus = FilePersistenceElement::readInt16LE(is, &maximum);
    const int minimumStatus = FilePersistenceElement::readInt16LE(is, &minimum);
    const int wideStatus = FilePersistenceElement::readUnsignedInt16LE(is, &wide);
    const long wideBeforeTheEnd = wide;
    const int endStatus = FilePersistenceElement::readUnsignedInt16LE(is, &wide);
    const int signedStatusBE = FilePersistenceElement::readInt16BE(be, &signedBE);
    const int unsignedStatusBE = FilePersistenceElement::readUnsignedInt16BE(be, &unsignedBE);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, maximumStatus);
    EXPECT_EQ(32767, maximum);
    ASSERT_EQ(PERSISTENCE_OK, minimumStatus);
    EXPECT_EQ(-32768, minimum);
    ASSERT_EQ(PERSISTENCE_OK, wideStatus);
    EXPECT_EQ(65535L, wideBeforeTheEnd);
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, endStatus);
    EXPECT_EQ(65535L, wide);
    ASSERT_EQ(PERSISTENCE_OK, signedStatusBE);
    EXPECT_EQ(-129, signedBE);
    ASSERT_EQ(PERSISTENCE_OK, unsignedStatusBE);
    EXPECT_EQ(0x0080, unsignedBE);
}

TEST(FilePersistenceElementTest, signedAndUnsigned32)
{
    // 1. Arrange
    const unsigned char bytes[] = {0xff, 0xff, 0xff, 0x7f, 0x00, 0x00, 0x00, 0x80, 0xff, 0xff, 0xff, 0xff};

    // Action
    const long int maximumLE = FilePersistenceElement::byteArray2signedIntLE(bytes, 0);
    const long int minimumLE = FilePersistenceElement::byteArray2signedIntLE(bytes, 4);
    const long int minusOneLE = FilePersistenceElement::byteArray2signedIntLE(bytes, 8);
    const unsigned long allOnesLE = FilePersistenceElement::byteArray2unsignedIntLE(bytes, 8);
    const unsigned long highBitLE = FilePersistenceElement::byteArray2unsignedIntLE(bytes, 4);
    const long int signedValueBE = FilePersistenceElement::byteArray2signedIntBE(bytes, 0);
    const unsigned long unsignedValueBE = FilePersistenceElement::byteArray2unsignedIntBE(bytes, 4);

    // Assert
    EXPECT_EQ(2147483647L, maximumLE);
    EXPECT_EQ(-2147483647L - 1, minimumLE);
    EXPECT_EQ(-1, minusOneLE);
    EXPECT_EQ(0xffffffffUL, allOnesLE);
    EXPECT_EQ(0x80000000UL, highBitLE);
    EXPECT_EQ(-129, signedValueBE);
    EXPECT_EQ(0x00000080UL, unsignedValueBE);

    // 1. Arrange
    ByteArrayInputStream is(bytes, 12);
    long maximum = 0;
    long minimum = 0;
    unsigned long bits = 0;
    long pastTheEnd = 0;
    ByteArrayInputStream be(bytes, 12);
    long signedBE = 0;
    unsigned long unsignedBE = 0;

    // Action
    const int maximumStatus = FilePersistenceElement::readInt32LE(is, &maximum);
    const int minimumStatus = FilePersistenceElement::readInt32LE(is, &minimum);
    const int bitsStatus = FilePersistenceElement::readUnsignedInt32LE(is, &bits);
    const int endStatus = FilePersistenceElement::readInt32LE(is, &pastTheEnd);
    const int signedStatusBE = FilePersistenceElement::readInt32BE(be, &signedBE);
    const int unsignedStatusBE = FilePersistenceElement::readUnsignedInt32BE(be, &unsignedBE);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, maximumStatus);
    EXPECT_EQ(2147483647L, maximum);
    ASSERT_EQ(PERSISTENCE_OK, minimumStatus);
    EXPECT_EQ(-2147483647L - 1, minimum);
    ASSERT_EQ(PERSISTENCE_OK, bitsStatus);
    EXPECT_EQ(0xffffffffUL, bits);
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, endStatus);
    ASSERT_EQ(PERSISTENCE_OK, signedStatusBE);
    EXPECT_EQ(-129, signedBE);
    ASSERT_EQ(PERSISTENCE_OK, unsignedStatusBE);
    EXPECT_EQ(0x00000080UL, unsignedBE);
}

TEST(FilePersistenceElementTest, bytes)
{
    // 1. Arrange
    const unsigned char bytes[] = {0x80, 0x7f};
    ByteArrayInputStream is(bytes, 2);
    int signedValue = 0;
    int unsignedValue = 0;
    int pastTheEnd = 0;

    // Action
    const int signedFromArray = FilePersistenceElement::byteArray2signedByte(bytes, 0);
    const int unsignedFromArray = FilePersistenceElement::byteArray2unsignedByte(bytes, 0);
    const int signedStatus = FilePersistenceElement::readInt8(is, &signedValue);
    const int unsignedStatus = FilePersistenceElement::readUnsignedInt8(is, &unsignedValue);
    const int endStatus = FilePersistenceElement::readUnsignedInt8(is, &pastTheEnd);
    const int nullStatus = FilePersistenceElement::readInt8(is, NULL);

    // Assert
    EXPECT_EQ(-128, signedFromArray);
    EXPECT_EQ(128, unsignedFromArray);
    ASSERT_EQ(PERSISTENCE_OK, signedStatus);
    EXPECT_EQ(-128, signedValue);
    ASSERT_EQ(PERSISTENCE_OK, unsignedStatus);
    EXPECT_EQ(127, unsignedValue);
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, endStatus);
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, nullStatus);
}

// Writers and readers agree

TEST(FilePersistenceElementTest, writeThenRead)
{
    // 1. Arrange
    ByteArrayOutputStream os;

    // Action
    unsigned char arr[4];
    FilePersistenceElement::writeInt32LE(os, -2);
    FilePersistenceElement::writeInt32BE(os, -2);
    FilePersistenceElement::writeUnsignedInt32LE(os, 0xfedcba98UL);
    FilePersistenceElement::writeUnsignedInt32BE(os, 0xfedcba98UL);
    FilePersistenceElement::writeUnsignedShortLE(os, 0xbeefL);
    FilePersistenceElement::writeUnsignedShortBE(os, 0xbeefL);

    // Assert
    ASSERT_EQ(20, os.size());

    // Action
    FilePersistenceElement::signedInt2byteArrayLE(arr, 0, -2);

    // Assert
    EXPECT_EQ(0xfe, arr[0]);
    EXPECT_EQ(0xff, arr[3]);

    // Action
    FilePersistenceElement::signedInt2byteArrayBE(arr, 0, -2);

    // Assert
    EXPECT_EQ(0xff, arr[0]);
    EXPECT_EQ(0xfe, arr[3]);

    // 1. Arrange
    ByteArrayInputStream is(os.toByteArray(), os.size());
    long signedLE = 0;
    long signedBE = 0;
    unsigned long bitsLE = 0;
    unsigned long bitsBE = 0;
    long shortLE = 0;
    long shortBE = 0;

    // Action
    const int signedStatusLE = FilePersistenceElement::readInt32LE(is, &signedLE);
    const int signedStatusBE = FilePersistenceElement::readInt32BE(is, &signedBE);
    const int bitsStatusLE = FilePersistenceElement::readUnsignedInt32LE(is, &bitsLE);
    const int bitsStatusBE = FilePersistenceElement::readUnsignedInt32BE(is, &bitsBE);
    const int shortStatusLE = FilePersistenceElement::readUnsignedInt16LE(is, &shortLE);
    const int shortStatusBE = FilePersistenceElement::readUnsignedInt16BE(is, &shortBE);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, signedStatusLE);
    EXPECT_EQ(-2, signedLE);
    ASSERT_EQ(PERSISTENCE_OK, signedStatusBE);
    EXPECT_EQ(-2, signedBE);
    ASSERT_EQ(PERSISTENCE_OK, bitsStatusLE);
    EXPECT_EQ(0xfedcba98UL, bitsLE);
    ASSERT_EQ(PERSISTENCE_OK, bitsStatusBE);
    EXPECT_EQ(0xfedcba98UL, bitsBE);
    ASSERT_EQ(PERSISTENCE_OK, shortStatusLE);
    EXPECT_EQ(0xbeefL, shortLE);
    ASSERT_EQ(PERSISTENCE_OK, shortStatusBE);
    EXPECT_EQ(0xbeefL, shortBE);
}

// Short reads are reported, with the number of bytes read

TEST(FilePersistenceElementTest, shortRead)
{
    // 1. Arrange
    const unsigned char bytes[] = {1, 2, 3};
    ByteArrayInputStream is(bytes, 3);
    unsigned char buffer[8] = {9, 9, 9, 9, 9, 9, 9, 9};
    int got = -1;

    // Action
    const int shortReadStatus = FilePersistenceElement::readBytesChecked(is, buffer, 8, &got);
    const int nullStatus = FilePersistenceElement::readBytesChecked(is, NULL, 1);

    // Assert
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, shortReadStatus);
    EXPECT_EQ(3, got);
    EXPECT_EQ(3, buffer[2]);
    EXPECT_EQ(9, buffer[3]);
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, nullStatus);
}

TEST(FilePersistenceElementTest, closedFileIsAnError)
{
    // 1. Arrange
    FileInputStream is("/dev/null");
    is.close();
    unsigned char buffer[4];
    FileOutputStream os("/dev/null");
    os.close();

    // Action
    const int readStatus = FilePersistenceElement::readBytesChecked(is, buffer, 4);
    const int writeStatus = FilePersistenceElement::writeBytesChecked(os, buffer, 4);
    const int flushStatus = FilePersistenceElement::flushChecked(os);
    const int closeStatus = FilePersistenceElement::closeChecked(os);

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, readStatus);
    EXPECT_EQ(PERSISTENCE_IO_ERROR, writeStatus);
    EXPECT_EQ(PERSISTENCE_IO_ERROR, flushStatus);
    EXPECT_EQ(PERSISTENCE_IO_ERROR, closeStatus);
}

// A failed write (full device) is reported, not thrown

TEST(FilePersistenceElementTest, writeErrorIsAnError)
{
    // 1. Arrange
    FileOutputStream os("/dev/full");
    if ( !os.getFD().valid() ) {
        // /dev/full is not available
        GTEST_SKIP();
    }
    unsigned char buffer[8192] = {0};

    // Action
    int status = PERSISTENCE_OK;
    for ( int i = 0; i < 4 && status == PERSISTENCE_OK; i++ ) {
        status = FilePersistenceElement::writeBytesChecked(os, buffer, 8192);
    }
    if ( status == PERSISTENCE_OK ) {
        status = FilePersistenceElement::flushChecked(os);
    }

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, status);

    // Action
    FilePersistenceElement::closeChecked(os);

    // Assert
    EXPECT_FALSE(os.getFD().valid());
}

// Positioning

TEST(FilePersistenceElementTest, seekTellSkipLength)
{
    // 1. Arrange
    const unsigned char bytes[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    TemporaryFile file;
    file.write(bytes, 10);

    FileInputStream fis(file.name());
    ByteArrayInputStream bis(bytes, 10);
    InputStream *streams[2] = {&fis, &bis};
    for ( int i = 0; i < 2; i++ ) {
        InputStream &is = *streams[i];
        long where = -1;
        long total = -1;
        int afterSeek = 0;
        int afterSkip = 0;
        int afterRewind = 0;

        // Action
        const int lengthStatus = FilePersistenceElement::length(is, &total);
        const int seekStatus = FilePersistenceElement::seek(is, 6);
        const int afterSeekStatus = FilePersistenceElement::readUnsignedInt8(is, &afterSeek);
        const int tellStatus = FilePersistenceElement::tell(is, &where);
        const int skipStatus = FilePersistenceElement::skipBytes(is, 2);
        const int afterSkipStatus = FilePersistenceElement::readUnsignedInt8(is, &afterSkip);
        const int skipPastTheEndStatus = FilePersistenceElement::skipBytes(is, 1);
        const int rewindStatus = FilePersistenceElement::seek(is, 0);
        const int afterRewindStatus = FilePersistenceElement::readUnsignedInt8(is, &afterRewind);
        const int negativeSeekStatus = FilePersistenceElement::seek(is, -1);

        // Assert
        ASSERT_EQ(PERSISTENCE_OK, lengthStatus);
        EXPECT_EQ(10, total);
        ASSERT_EQ(PERSISTENCE_OK, seekStatus);
        ASSERT_EQ(PERSISTENCE_OK, afterSeekStatus);
        EXPECT_EQ(6, afterSeek);
        ASSERT_EQ(PERSISTENCE_OK, tellStatus);
        EXPECT_EQ(7, where);
        ASSERT_EQ(PERSISTENCE_OK, skipStatus);
        ASSERT_EQ(PERSISTENCE_OK, afterSkipStatus);
        EXPECT_EQ(9, afterSkip);
        EXPECT_EQ(PERSISTENCE_END_OF_STREAM, skipPastTheEndStatus);
        ASSERT_EQ(PERSISTENCE_OK, rewindStatus);
        ASSERT_EQ(PERSISTENCE_OK, afterRewindStatus);
        EXPECT_EQ(0, afterRewind);
        EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, negativeSeekStatus);
    }
}

TEST(FilePersistenceElementTest, outputPosition)
{
    // 1. Arrange
    TemporaryFile file;
    FileOutputStream os(file.name());
    long where = -1;

    // Action
    FilePersistenceElement::writeInt32LE(os, 7);
    const int writtenStatus = FilePersistenceElement::tellOutput(os, &where);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, writtenStatus);
    EXPECT_EQ(4, where);

    // Action
    const int seekStatus = FilePersistenceElement::seekOutput(os, 1);
    FilePersistenceElement::writeByte(os, 9);
    const int overwrittenStatus = FilePersistenceElement::tellOutput(os, &where);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, seekStatus);
    ASSERT_EQ(PERSISTENCE_OK, overwrittenStatus);
    EXPECT_EQ(2, where);

    // Action
    os.close();
    const int closedStatus = FilePersistenceElement::tellOutput(os, &where);

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, closedStatus);
}

TEST(FilePersistenceElementTest, memoryOutputPositionIsNotSeekable)
{
    // 1. Arrange
    ByteArrayOutputStream bos;
    long where = -1;

    // Action
    FilePersistenceElement::writeUnsignedShortLE(bos, 1);
    const int tellStatus = FilePersistenceElement::tellOutput(bos, &where);
    const int seekStatus = FilePersistenceElement::seekOutput(bos, 0);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, tellStatus);
    EXPECT_EQ(2, where);
    EXPECT_EQ(PERSISTENCE_NOT_SEEKABLE, seekStatus);
}

// Lines: '\r' dropped, an empty line is not the end, the last line may lack
// its '\n'

TEST(FilePersistenceElementTest, asciiLines)
{
    // 1. Arrange
    const char *text = "first\r\n\nlast";
    ByteArrayInputStream is(((const unsigned char *)(text)), 12);
    String first;
    String empty;
    String last;

    // Action
    const int firstStatus = FilePersistenceElement::readAsciiLineChecked(is, &first);
    const int emptyStatus = FilePersistenceElement::readAsciiLineChecked(is, &empty);
    const int lastStatus = FilePersistenceElement::readAsciiLineChecked(is, &last);
    const String lastBeforeTheEnd = last;
    const int endStatus = FilePersistenceElement::readAsciiLineChecked(is, &last);
    const int nullStatus = FilePersistenceElement::readAsciiLineChecked(is, NULL);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, firstStatus);
    EXPECT_TRUE(first.equals("first"));
    ASSERT_EQ(PERSISTENCE_OK, emptyStatus);
    EXPECT_TRUE(empty.equals(""));
    ASSERT_EQ(PERSISTENCE_OK, lastStatus);
    EXPECT_TRUE(lastBeforeTheEnd.equals("last"));
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, endStatus);
    EXPECT_TRUE(last.equals("last"));
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, nullStatus);
}

// Strings of fixed size: `size` bytes and one more that is skipped

TEST(FilePersistenceElementTest, asciiFixedSizeString)
{
    // 1. Arrange
    const unsigned char bytes[] = {'w', 'h', 'e', 'e', 'l', 0, 'a', 'b', 0, 0, 7, 42};
    ByteArrayInputStream is(bytes, 12);

    // Action
    char *text = FilePersistenceElement::readAsciiFixedSizeString(is, 5);

    // Assert
    ASSERT_TRUE(text != NULL);
    EXPECT_STREQ("wheel", text);
    free(text);
    EXPECT_EQ(6, is.available());

    // Action
    // Padded with null characters
    text = FilePersistenceElement::readAsciiFixedSizeString(is, 4);
    const int nextByte = is.read();

    // Assert
    ASSERT_TRUE(text != NULL);
    EXPECT_EQ(0, memcmp("ab\0\0", text, 5));
    free(text);
    EXPECT_EQ(42, nextByte);
}

TEST(FilePersistenceElementTest, asciiFixedSizeStringWithoutSize)
{
    // 1. Arrange
    const unsigned char bytes[] = {1, 2};
    ByteArrayInputStream is(bytes, 2);

    // Action
    char *text = FilePersistenceElement::readAsciiFixedSizeString(is, 0);

    // Assert
    ASSERT_TRUE(text != NULL);
    EXPECT_STREQ("", text);
    free(text);

    // Action
    text = FilePersistenceElement::readAsciiFixedSizeString(is, -1);

    // Assert
    ASSERT_TRUE(text != NULL);
    EXPECT_STREQ("", text);
    free(text);
    EXPECT_EQ(2, is.available());
}

// The bytes after the end of the stream are read as null characters

TEST(FilePersistenceElementTest, asciiFixedSizeStringAtTheEndOfTheStream)
{
    // 1. Arrange
    const unsigned char bytes[] = {'a', 'b', 'c'};
    ByteArrayInputStream is(bytes, 3);

    // Action
    char *text = FilePersistenceElement::readAsciiFixedSizeString(is, 6);
    const int nextByte = is.read();

    // Assert
    ASSERT_TRUE(text != NULL);
    EXPECT_EQ(0, memcmp("abc\0\0\0", text, 7));
    free(text);
    EXPECT_EQ(-1, nextByte);
}


// Numbers and texts written and read in their binary encodings, and the file
// system helpers

// Access to the protected `extractExtensionFromFile`
class PersistenceElementFiles : public FilePersistenceElement {
  public:
    static char *extension(const File &fd) {
        return extractExtensionFromFile(fd);
    }
};

// True when the text returned by a reader, which is freed, is the expected
static BOOLEAN
takenEquals(char *text, const char *expected)
{
    const BOOLEAN equal = strcmp(text, expected) == 0 ? TRUE : FALSE;
    free(text);
    return equal;
}

static BOOLEAN
createFile(const char *name)
{
    FILE *fd = fopen(name, "w");
    if ( fd == NULL ) {
        return FALSE;
    }
    fputs("x", fd);
    fclose(fd);
    return TRUE;
}

TEST(FilePersistenceElementTest, given_numbers_when_writingThemInBothByteOrders_then_haveTheirBytesAndAreReadBack)
{
    // 1. Arrange
    ByteArrayOutputStream os;
#ifdef VSDK_HAS_LONG_LONG
    const long long wide = VSDK_LL(0x0102030405060708);
    const unsigned char wideBytes[] = {0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01};
    const long wideLow = 0x05060708L;
    const long wideHigh = 0x01020304L;
#else
    // A long long of 32 bits
    const long long wide = -2L;
    const unsigned char wideBytes[] = {0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
    const long wideLow = -2L;
    const long wideHigh = -1L;
#endif

    // Action
    FilePersistenceElement::writeSignedShortLE(os, 0x1234);
    FilePersistenceElement::writeSignedShortBE(os, 0x1234);
    FilePersistenceElement::writeInt32LE(os, 0x12345678L);
    FilePersistenceElement::writeLongBE(os, 0x01020304L);
    FilePersistenceElement::writeFloatLE(os, 1.5F);
    FilePersistenceElement::writeFloatBE(os, -2.0F);
    FilePersistenceElement::writeInt64LE(os, wide);
    FilePersistenceElement::writeDoubleLE(os, 0.1);
    FilePersistenceElement::writeBool(os, TRUE);
    FilePersistenceElement::writeByte(os, 0x80);

    // Assert
    const unsigned char expected[] = {
        0x34, 0x12, 0x12, 0x34,
        0x78, 0x56, 0x34, 0x12, 0x01, 0x02, 0x03, 0x04,
        0x00, 0x00, 0xc0, 0x3f, 0xc0, 0x00, 0x00, 0x00};
    const unsigned char expectedEnd[] = {
        0x9a, 0x99, 0x99, 0x99, 0x99, 0x99, 0xb9, 0x3f,
        0x01, 0x80};
    ASSERT_EQ(38, os.size());
    EXPECT_EQ(0, memcmp(expected, os.toByteArray(), 20));
    EXPECT_EQ(0, memcmp(wideBytes, os.toByteArray() + 20, 8));
    EXPECT_EQ(0, memcmp(expectedEnd, os.toByteArray() + 28, 10));

    // Action
    ByteArrayInputStream is(os.toByteArray(), os.size());

    // Assert
    EXPECT_EQ(0x1234, FilePersistenceElement::readSignedShortLE(is));
    EXPECT_EQ(0x1234, FilePersistenceElement::readSignedShortBE(is));
    EXPECT_EQ(0x12345678L, FilePersistenceElement::readLongLE(is));
    EXPECT_EQ(0x01020304L, FilePersistenceElement::readLongBE(is));
    EXPECT_EQ(1.5F, FilePersistenceElement::readFloatLE(is));
    EXPECT_EQ(-2.0F, FilePersistenceElement::readFloatBE(is));
    EXPECT_EQ(wideLow, FilePersistenceElement::readLongLE(is));
    EXPECT_EQ(wideHigh, FilePersistenceElement::readLongLE(is));
    EXPECT_EQ(0.1, FilePersistenceElement::readDoubleLE(is));
    EXPECT_EQ(1, FilePersistenceElement::readByteUnsignedInt(is));
    EXPECT_EQ(-128, FilePersistenceElement::readByteInt(is));
}

TEST(FilePersistenceElementTest, given_bytesOfNumbers_when_convertingThem_then_giveTheNumbersInEachByteOrder)
{
    // 1. Arrange
    const unsigned char floatBE[] = {0x3f, 0x80, 0x00, 0x00};
    const unsigned char floatLE[] = {0x00, 0x00, 0x80, 0x3f};
    const unsigned char doubleBE[] = {0x3f, 0xf0, 0, 0, 0, 0, 0, 0};
    const unsigned char doubleLE[] = {0, 0, 0, 0, 0, 0, 0xf0, 0x3f};
    const unsigned char integers[] = {0x01, 0x02, 0x03, 0x04};
    unsigned char written[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    ByteArrayInputStream doubleStream(doubleBE, 8);

    // Action
    FilePersistenceElement::float2byteArrayBE(written, 0, 1.0F);
    FilePersistenceElement::float2byteArrayLE(written, 4, 1.0F);

    // Assert
    EXPECT_EQ(1.0F, FilePersistenceElement::byteArray2floatBE(floatBE, 0));
    EXPECT_EQ(1.0F, FilePersistenceElement::byteArray2floatLE(floatLE, 0));
    EXPECT_EQ(1.0, FilePersistenceElement::byteArray2doubleBE(doubleBE, 0));
    EXPECT_EQ(1.0, FilePersistenceElement::byteArray2doubleLE(doubleLE, 0));
    EXPECT_EQ(0x01020304L, FilePersistenceElement::byteArray2longBE(integers, 0));
    EXPECT_EQ(0x04030201L, FilePersistenceElement::byteArray2longLE(integers, 0));
    EXPECT_EQ(0x0203, FilePersistenceElement::byteArray2signedShortBE(integers, 1));
    EXPECT_EQ(0x0302, FilePersistenceElement::byteArray2signedShortLE(integers, 1));
    EXPECT_EQ(1.0, FilePersistenceElement::readDoubleBE(doubleStream));
    const unsigned char expected[] = {0x3f, 0x80, 0, 0, 0, 0, 0x80, 0x3f};
    EXPECT_EQ(0, memcmp(expected, written, 8));

    // Action
    FilePersistenceElement::signedShort2byteArrayBE(written, 0, 0x0102);
    FilePersistenceElement::signedShort2byteArrayLE(written, 2, 0x0102);

    // Assert
    const unsigned char shorts[] = {0x01, 0x02, 0x02, 0x01};
    EXPECT_EQ(0, memcmp(shorts, written, 4));
}

TEST(FilePersistenceElementTest, given_textLines_when_readingThem_then_dropTheirEndsAndKeepTheLastLineWithoutEnd)
{
    // 1. Arrange
    const unsigned char text[] = {'f', 'i', 'r', 's', 't', '\r', '\n', '\n',
                                  'l', 'a', 's', 't', ' ', 0xe9};
    ByteArrayInputStream is(text, 14);

    // Action
    char *first = FilePersistenceElement::readAsciiLine(is);
    char *empty = FilePersistenceElement::readAsciiLine(is);
    char *last = FilePersistenceElement::readAsciiLine(is);

    // Assert
    EXPECT_TRUE(takenEquals(first, "first"));
    EXPECT_TRUE(takenEquals(empty, ""));
    EXPECT_TRUE(takenEquals(last, "last \xe9"));
}

// Java throws EOFException

TEST(FilePersistenceElementTest, given_streamAtItsEnd_when_readingALine_then_givesAnEmptyLine)
{
    // 1. Arrange
    const unsigned char nothing[1] = {0};
    ByteArrayInputStream is(nothing, 0);

    // Action
    char *asciiLine = FilePersistenceElement::readAsciiLine(is);
    char *utf8Line = FilePersistenceElement::readUtf8Line(is);

    // Assert
    EXPECT_TRUE(takenEquals(asciiLine, ""));
    EXPECT_TRUE(takenEquals(utf8Line, ""));
}

TEST(FilePersistenceElementTest, given_writtenTexts_when_readingThem_then_haveTheirCharacters)
{
    // 1. Arrange
    ByteArrayOutputStream os;
    FilePersistenceElement::writeUtf8Line(os, "a\xc3\xb1o 5\xe2\x82\xac");
    FilePersistenceElement::writeUtf8String(os, "\xc3\xb1" "and\xc3\xba");
    FilePersistenceElement::writeAsciiString(os, "abc");
    FilePersistenceElement::writeAsciiLine(os, NULL);
    FilePersistenceElement::writeUtf8Line(os, NULL);
    const unsigned char last[] = {0xc3, 0xa9, 't', 0xc3, 0xa9};
    FilePersistenceElement::writeBytes(os, last, 5);
    ByteArrayInputStream is(os.toByteArray(), os.size());

    // Action
    char *utf8Line = FilePersistenceElement::readUtf8Line(is);
    char *utf8String = FilePersistenceElement::readUtf8String(is);
    char *asciiString = FilePersistenceElement::readAsciiString(is);
    char *emptyAsciiLine = FilePersistenceElement::readAsciiLine(is);
    char *emptyUtf8Line = FilePersistenceElement::readUtf8Line(is);
    char *lastUtf8Line = FilePersistenceElement::readUtf8Line(is);

    // Assert
    EXPECT_TRUE(takenEquals(utf8Line, "a\xc3\xb1o 5\xe2\x82\xac"));
    EXPECT_TRUE(takenEquals(utf8String, "\xc3\xb1" "and\xc3\xba"));
    EXPECT_TRUE(takenEquals(asciiString, "abc"));
    EXPECT_TRUE(takenEquals(emptyAsciiLine, ""));
    EXPECT_TRUE(takenEquals(emptyUtf8Line, ""));
    EXPECT_TRUE(takenEquals(lastUtf8Line, "\xc3\xa9t\xc3\xa9"));
}

// Java throws EOFException

TEST(FilePersistenceElementTest, given_stringWithoutItsNullCharacter_when_readingIt_then_readsUpToTheEnd)
{
    // 1. Arrange
    const unsigned char text[] = {'a', 'b', 'c'};
    ByteArrayInputStream asciiStream(text, 3);
    ByteArrayInputStream utf8Stream(text, 3);

    // Action
    char *ascii = FilePersistenceElement::readAsciiString(asciiStream);
    char *utf8 = FilePersistenceElement::readUtf8String(utf8Stream);

    // Assert
    EXPECT_TRUE(takenEquals(ascii, "abc"));
    EXPECT_TRUE(takenEquals(utf8, "abc"));
}

TEST(FilePersistenceElementTest, given_separatedTokens_when_readingThem_then_stopAtEachSeparatorNullCharacterAndEnd)
{
    // 1. Arrange
    const unsigned char text[] = {'a', 'b', ' ', 'c', ';', 0xe9, ',', ',', 'e', 0, 'f'};
    ByteArrayInputStream is(text, 11);
    const unsigned char separators[] = {' ', ',', ';'};

    // Action
    // The ';' is out of the first two separators
    char *first = FilePersistenceElement::readAsciiToken(is, separators, 1);
    char *second = FilePersistenceElement::readAsciiToken(is, separators, 2);
    char *empty = FilePersistenceElement::readAsciiToken(is, separators, 2);
    char *beforeNull = FilePersistenceElement::readAsciiToken(is, separators, 2);
    char *last = FilePersistenceElement::readAsciiToken(is, separators, 2);

    // Assert
    EXPECT_TRUE(takenEquals(first, "ab"));
    EXPECT_TRUE(takenEquals(second, "c;\xe9"));
    EXPECT_TRUE(takenEquals(empty, ""));
    EXPECT_TRUE(takenEquals(beforeNull, "e"));
    EXPECT_TRUE(takenEquals(last, "f"));
}

TEST(FilePersistenceElementTest, given_fileNames_when_extractingTheirExtensions_then_giveTheTextAfterTheirLastDot)
{
    // 1. Arrange
    const File archive("dir.d/scene.tar.gz");
    const File image("image.PNG");
    const File withoutDot("README");

    // Action
    char *archiveExtension = PersistenceElementFiles::extension(archive);
    char *imageExtension = PersistenceElementFiles::extension(image);
    char *withoutDotExtension = PersistenceElementFiles::extension(withoutDot);

    // Assert
    EXPECT_TRUE(takenEquals(archiveExtension, "gz"));
    EXPECT_TRUE(takenEquals(imageExtension, "PNG"));
    EXPECT_TRUE(takenEquals(withoutDotExtension, "README"));
}

// The folders are made in the folder of the temporary files, with 8.3 names

TEST(FilePersistenceElementTest, given_directoryNames_when_checkingThem_then_createTheMissingOnesAndRejectFiles)
{
    // 1. Arrange
    const String temporary = vitralTestTempDir() + "pedirs";
    const String parent = temporary + "/a";
    const String missing = parent + "/b";
    const String file = temporary + "/file";
    ASSERT_TRUE(FilePersistenceElement::checkDirectory(temporary.c_str()));
    ASSERT_TRUE(createFile(file.c_str()));

    // Action
    const BOOLEAN missingAccepted = FilePersistenceElement::checkDirectory(missing.c_str());
    const BOOLEAN existingAccepted = FilePersistenceElement::checkDirectory(temporary.c_str());
    const BOOLEAN fileAccepted = FilePersistenceElement::checkDirectory(file.c_str());
    const BOOLEAN emptyAccepted = FilePersistenceElement::checkDirectory("");
    const BOOLEAN missingIsDirectory = File(missing.c_str()).isDirectory();
    remove(file.c_str());
    rmdir(missing.c_str());
    rmdir(parent.c_str());
    rmdir(temporary.c_str());

    // Assert
    EXPECT_TRUE(missingAccepted);
    EXPECT_TRUE(missingIsDirectory);
    EXPECT_TRUE(existingAccepted);
    EXPECT_FALSE(fileAccepted);
    EXPECT_FALSE(emptyAccepted);
}

TEST(FilePersistenceElementTest, given_libraryPath_when_verifyingLibraries_then_findOnlyTheFilesInIt)
{
    // 1. Arrange
    // putenv keeps the texts
    static char paths[256];
    static char restored[512];
    const String temporary = vitralTestTempDir() + "pelibs";
    const String directory = temporary + "/lib";
    const String library = directory + "/libvtest.so";
    ASSERT_TRUE(FilePersistenceElement::checkDirectory(directory.c_str()));
    ASSERT_TRUE(createFile(library.c_str()));
    const char *previous = getenv("JAVA_LIBRARY_PATH");
    sprintf(restored, "JAVA_LIBRARY_PATH=%.480s", previous == NULL ? "" : previous);
    sprintf(paths, "JAVA_LIBRARY_PATH=%.100s:%.100s", temporary.c_str(), directory.c_str());
    putenv(paths);

    // Action
    const BOOLEAN present = FilePersistenceElement::verifyLibrary("vtest");
    const BOOLEAN missing = FilePersistenceElement::verifyLibrary("vmiss");
    putenv(restored);
    remove(library.c_str());
    rmdir(directory.c_str());
    rmdir(temporary.c_str());

    // Assert
    EXPECT_TRUE(present);
    EXPECT_FALSE(missing);
}

VITRAL_TEST_MAIN()
