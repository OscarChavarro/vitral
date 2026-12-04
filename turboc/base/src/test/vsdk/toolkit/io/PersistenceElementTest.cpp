#include <stdlib.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/FileInputStream.h"
#include "java/io/FileOutputStream.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "java/io/TemporaryFile.h"

// Signed and unsigned values at their limits, in both byte orders

TEST(PersistenceElementTest, signedAndUnsigned16)
{
    // 1. Arrange
    const unsigned char bytes[] = {0xff, 0x7f, 0x00, 0x80, 0xff, 0xff};

    // Action
    const long int maximumLE = PersistenceElement::byteArray2unsignedShortLE(bytes, 0);
    const long int minimumLE = PersistenceElement::byteArray2unsignedShortLE(bytes, 2);
    const long int allOnesLE = PersistenceElement::byteArray2unsignedShortLE(bytes, 4);
    const long int maximumBE = PersistenceElement::byteArray2unsignedShortBE(bytes, 0);
    const long int minimumBE = PersistenceElement::byteArray2unsignedShortBE(bytes, 2);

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
    const int maximumStatus = PersistenceElement::readInt16LE(is, &maximum);
    const int minimumStatus = PersistenceElement::readInt16LE(is, &minimum);
    const int wideStatus = PersistenceElement::readUnsignedInt16LE(is, &wide);
    const long wideBeforeTheEnd = wide;
    const int endStatus = PersistenceElement::readUnsignedInt16LE(is, &wide);
    const int signedStatusBE = PersistenceElement::readInt16BE(be, &signedBE);
    const int unsignedStatusBE = PersistenceElement::readUnsignedInt16BE(be, &unsignedBE);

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

TEST(PersistenceElementTest, signedAndUnsigned32)
{
    // 1. Arrange
    const unsigned char bytes[] = {0xff, 0xff, 0xff, 0x7f, 0x00, 0x00, 0x00, 0x80, 0xff, 0xff, 0xff, 0xff};

    // Action
    const long int maximumLE = PersistenceElement::byteArray2signedIntLE(bytes, 0);
    const long int minimumLE = PersistenceElement::byteArray2signedIntLE(bytes, 4);
    const long int minusOneLE = PersistenceElement::byteArray2signedIntLE(bytes, 8);
    const unsigned long allOnesLE = PersistenceElement::byteArray2unsignedIntLE(bytes, 8);
    const unsigned long highBitLE = PersistenceElement::byteArray2unsignedIntLE(bytes, 4);
    const long int signedValueBE = PersistenceElement::byteArray2signedIntBE(bytes, 0);
    const unsigned long unsignedValueBE = PersistenceElement::byteArray2unsignedIntBE(bytes, 4);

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
    const int maximumStatus = PersistenceElement::readInt32LE(is, &maximum);
    const int minimumStatus = PersistenceElement::readInt32LE(is, &minimum);
    const int bitsStatus = PersistenceElement::readUnsignedInt32LE(is, &bits);
    const int endStatus = PersistenceElement::readInt32LE(is, &pastTheEnd);
    const int signedStatusBE = PersistenceElement::readInt32BE(be, &signedBE);
    const int unsignedStatusBE = PersistenceElement::readUnsignedInt32BE(be, &unsignedBE);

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

TEST(PersistenceElementTest, bytes)
{
    // 1. Arrange
    const unsigned char bytes[] = {0x80, 0x7f};
    ByteArrayInputStream is(bytes, 2);
    int signedValue = 0;
    int unsignedValue = 0;
    int pastTheEnd = 0;

    // Action
    const int signedFromArray = PersistenceElement::byteArray2signedByte(bytes, 0);
    const int unsignedFromArray = PersistenceElement::byteArray2unsignedByte(bytes, 0);
    const int signedStatus = PersistenceElement::readInt8(is, &signedValue);
    const int unsignedStatus = PersistenceElement::readUnsignedInt8(is, &unsignedValue);
    const int endStatus = PersistenceElement::readUnsignedInt8(is, &pastTheEnd);
    const int nullStatus = PersistenceElement::readInt8(is, NULL);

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

TEST(PersistenceElementTest, writeThenRead)
{
    // 1. Arrange
    ByteArrayOutputStream os;

    // Action
    unsigned char arr[4];
    PersistenceElement::writeInt32LE(os, -2);
    PersistenceElement::writeInt32BE(os, -2);
    PersistenceElement::writeUnsignedInt32LE(os, 0xfedcba98UL);
    PersistenceElement::writeUnsignedInt32BE(os, 0xfedcba98UL);
    PersistenceElement::writeUnsignedShortLE(os, 0xbeefL);
    PersistenceElement::writeUnsignedShortBE(os, 0xbeefL);

    // Assert
    ASSERT_EQ(20, os.size());

    // Action
    PersistenceElement::signedInt2byteArrayLE(arr, 0, -2);

    // Assert
    EXPECT_EQ(0xfe, arr[0]);
    EXPECT_EQ(0xff, arr[3]);

    // Action
    PersistenceElement::signedInt2byteArrayBE(arr, 0, -2);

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
    const int signedStatusLE = PersistenceElement::readInt32LE(is, &signedLE);
    const int signedStatusBE = PersistenceElement::readInt32BE(is, &signedBE);
    const int bitsStatusLE = PersistenceElement::readUnsignedInt32LE(is, &bitsLE);
    const int bitsStatusBE = PersistenceElement::readUnsignedInt32BE(is, &bitsBE);
    const int shortStatusLE = PersistenceElement::readUnsignedInt16LE(is, &shortLE);
    const int shortStatusBE = PersistenceElement::readUnsignedInt16BE(is, &shortBE);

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

TEST(PersistenceElementTest, shortRead)
{
    // 1. Arrange
    const unsigned char bytes[] = {1, 2, 3};
    ByteArrayInputStream is(bytes, 3);
    unsigned char buffer[8] = {9, 9, 9, 9, 9, 9, 9, 9};
    int got = -1;

    // Action
    const int shortReadStatus = PersistenceElement::readBytesChecked(is, buffer, 8, &got);
    const int nullStatus = PersistenceElement::readBytesChecked(is, NULL, 1);

    // Assert
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, shortReadStatus);
    EXPECT_EQ(3, got);
    EXPECT_EQ(3, buffer[2]);
    EXPECT_EQ(9, buffer[3]);
    EXPECT_EQ(PERSISTENCE_INVALID_ARGUMENT, nullStatus);
}

TEST(PersistenceElementTest, missingFileIsAnError)
{
    // 1. Arrange
    FileInputStream is("/nonexistent/vitral/file");
    unsigned char buffer[4];
    FileOutputStream os("/nonexistent/vitral/file");

    // Action
    const int readStatus = PersistenceElement::readBytesChecked(is, buffer, 4);
    const int writeStatus = PersistenceElement::writeBytesChecked(os, buffer, 4);
    const int flushStatus = PersistenceElement::flushChecked(os);
    const int closeStatus = PersistenceElement::closeChecked(os);

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, readStatus);
    EXPECT_EQ(PERSISTENCE_IO_ERROR, writeStatus);
    EXPECT_EQ(PERSISTENCE_IO_ERROR, flushStatus);
    EXPECT_EQ(PERSISTENCE_IO_ERROR, closeStatus);
}

// A failed write (full device) is reported, not thrown

TEST(PersistenceElementTest, writeErrorIsAnError)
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
        status = PersistenceElement::writeBytesChecked(os, buffer, 8192);
    }
    if ( status == PERSISTENCE_OK ) {
        status = PersistenceElement::flushChecked(os);
    }

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, status);

    // Action
    PersistenceElement::closeChecked(os);

    // Assert
    EXPECT_FALSE(os.getFD().valid());
}

// Positioning

TEST(PersistenceElementTest, seekTellSkipLength)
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
        const int lengthStatus = PersistenceElement::length(is, &total);
        const int seekStatus = PersistenceElement::seek(is, 6);
        const int afterSeekStatus = PersistenceElement::readUnsignedInt8(is, &afterSeek);
        const int tellStatus = PersistenceElement::tell(is, &where);
        const int skipStatus = PersistenceElement::skipBytes(is, 2);
        const int afterSkipStatus = PersistenceElement::readUnsignedInt8(is, &afterSkip);
        const int skipPastTheEndStatus = PersistenceElement::skipBytes(is, 1);
        const int rewindStatus = PersistenceElement::seek(is, 0);
        const int afterRewindStatus = PersistenceElement::readUnsignedInt8(is, &afterRewind);
        const int negativeSeekStatus = PersistenceElement::seek(is, -1);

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

TEST(PersistenceElementTest, outputPosition)
{
    // 1. Arrange
    TemporaryFile file;
    FileOutputStream os(file.name());
    long where = -1;

    // Action
    PersistenceElement::writeInt32LE(os, 7);
    const int writtenStatus = PersistenceElement::tellOutput(os, &where);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, writtenStatus);
    EXPECT_EQ(4, where);

    // Action
    const int seekStatus = PersistenceElement::seekOutput(os, 1);
    PersistenceElement::writeByte(os, 9);
    const int overwrittenStatus = PersistenceElement::tellOutput(os, &where);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, seekStatus);
    ASSERT_EQ(PERSISTENCE_OK, overwrittenStatus);
    EXPECT_EQ(2, where);

    // Action
    os.close();
    const int closedStatus = PersistenceElement::tellOutput(os, &where);

    // Assert
    EXPECT_EQ(PERSISTENCE_IO_ERROR, closedStatus);
}

TEST(PersistenceElementTest, memoryOutputPositionIsNotSeekable)
{
    // 1. Arrange
    ByteArrayOutputStream bos;
    long where = -1;

    // Action
    PersistenceElement::writeUnsignedShortLE(bos, 1);
    const int tellStatus = PersistenceElement::tellOutput(bos, &where);
    const int seekStatus = PersistenceElement::seekOutput(bos, 0);

    // Assert
    ASSERT_EQ(PERSISTENCE_OK, tellStatus);
    EXPECT_EQ(2, where);
    EXPECT_EQ(PERSISTENCE_NOT_SEEKABLE, seekStatus);
}

// Lines: '\r' dropped, an empty line is not the end, the last line may lack
// its '\n'

TEST(PersistenceElementTest, asciiLines)
{
    // 1. Arrange
    const char *text = "first\r\n\nlast";
    ByteArrayInputStream is(((const unsigned char *)(text)), 12);
    String first;
    String empty;
    String last;

    // Action
    const int firstStatus = PersistenceElement::readAsciiLineChecked(is, &first);
    const int emptyStatus = PersistenceElement::readAsciiLineChecked(is, &empty);
    const int lastStatus = PersistenceElement::readAsciiLineChecked(is, &last);
    const String lastBeforeTheEnd = last;
    const int endStatus = PersistenceElement::readAsciiLineChecked(is, &last);
    const int nullStatus = PersistenceElement::readAsciiLineChecked(is, NULL);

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

TEST(PersistenceElementTest, asciiFixedSizeString)
{
    // 1. Arrange
    const unsigned char bytes[] = {'w', 'h', 'e', 'e', 'l', 0, 'a', 'b', 0, 0, 7, 42};
    ByteArrayInputStream is(bytes, 12);

    // Action
    char *text = PersistenceElement::readAsciiFixedSizeString(is, 5);

    // Assert
    ASSERT_TRUE(text != NULL);
    EXPECT_STREQ("wheel", text);
    free(text);
    EXPECT_EQ(6, is.available());

    // Action
    // Padded with null characters
    text = PersistenceElement::readAsciiFixedSizeString(is, 4);
    const int nextByte = is.read();

    // Assert
    ASSERT_TRUE(text != NULL);
    EXPECT_EQ(0, memcmp("ab\0\0", text, 5));
    free(text);
    EXPECT_EQ(42, nextByte);
}

TEST(PersistenceElementTest, asciiFixedSizeStringWithoutSize)
{
    // 1. Arrange
    const unsigned char bytes[] = {1, 2};
    ByteArrayInputStream is(bytes, 2);

    // Action
    char *text = PersistenceElement::readAsciiFixedSizeString(is, 0);

    // Assert
    ASSERT_TRUE(text != NULL);
    EXPECT_STREQ("", text);
    free(text);

    // Action
    text = PersistenceElement::readAsciiFixedSizeString(is, -1);

    // Assert
    ASSERT_TRUE(text != NULL);
    EXPECT_STREQ("", text);
    free(text);
    EXPECT_EQ(2, is.available());
}

// The bytes after the end of the stream are read as null characters

TEST(PersistenceElementTest, asciiFixedSizeStringAtTheEndOfTheStream)
{
    // 1. Arrange
    const unsigned char bytes[] = {'a', 'b', 'c'};
    ByteArrayInputStream is(bytes, 3);

    // Action
    char *text = PersistenceElement::readAsciiFixedSizeString(is, 6);
    const int nextByte = is.read();

    // Assert
    ASSERT_TRUE(text != NULL);
    EXPECT_EQ(0, memcmp("abc\0\0\0", text, 7));
    free(text);
    EXPECT_EQ(-1, nextByte);
}

VITRAL_TEST_MAIN()
