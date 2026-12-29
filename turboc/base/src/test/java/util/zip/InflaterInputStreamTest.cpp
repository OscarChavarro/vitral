#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#ifdef VITRAL_WITH_ZLIB
#include "java/io/ByteArrayInputStream.h"
#include "java/io/EOFException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/NullPointerException.h"
#include "java/lang/StringBuilder.h"
#include "java/util/zip/InflaterInputStream.h"
#include "java/util/zip/ZipException.h"

// The expected values are the ones that JDK 17 gives

// "hello world hello world" as Java's Deflater writes it, with the format of zlib and alone, and other three bytes
enum { LENGTH = 22 };
static const unsigned char HELLO[] = {120, 156, 203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1,
    105, 231, 8, 217, 0, 0, 0};
enum { RAW_LENGTH = 16 };
static const unsigned char RAW[] = {203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1, 0, 0, 0};
static const char TEXT[] = "hello world hello world";

static String
textOf(InputStream &input)
{
    StringBuilder text;
    unsigned char block[5];
    int count = input.read(block, 0, 5);
    while ( count >= 0 ) {
        text.append(((const char *)(block)), 0, count);
        count = input.read(block, 0, 5);
    }
    EXPECT_EQ(0, input.available());
    return text.toString();
}

/// BORROW: `bytesRef`: valid during the call; never deleted here.
static String
inflate(const unsigned char *bytesRef, int length)
{
    ByteArrayInputStream source(bytesRef, length);
    InflaterInputStream input(&source);
    return textOf(input);
}

TEST(InflaterInputStreamTest, given_compressedData_when_reading_then_itsText)
{
    EXPECT_STREQ(TEXT, inflate(HELLO, LENGTH).c_str());
    EXPECT_STREQ(TEXT, inflate(HELLO, LENGTH + 3).c_str());
}

TEST(InflaterInputStreamTest, given_theInflaterOfTheCaller_when_closing_then_itGoesOn)
{
    // Arrange
    ByteArrayInputStream source(RAW, RAW_LENGTH + 3);
    Inflater inflater(TRUE);
    InflaterInputStream input(&source, &inflater, 4);

    // Action
    const String text = textOf(input);
    input.close();

    // Assert: the stream read by blocks of 4 bytes, and the last one had no more of the data
    EXPECT_STREQ(TEXT, text.c_str());
    EXPECT_EQ(RAW_LENGTH, inflater.getTotalIn());
    EXPECT_EQ(3, source.available());
}

TEST(InflaterInputStreamTest, given_aTruncatedStream_when_reading_then_eofException)
{
    const int lengths[] = {0, 1, 2, 10, LENGTH - 1};
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_THROW(inflate(HELLO, lengths[i]), EOFException);
    }
}

#ifndef VSDK_WITHOUT_EXCEPTIONS
TEST(InflaterInputStreamTest, given_damagedBytes_when_reading_then_zipExceptionWithTheMessageOfJava)
{
    const int places[] = {0, 2, 8, 21};
    const char *const messages[] = {"incorrect header check", "invalid block type", "invalid distance too far back",
        "incorrect data check"};
    for ( int i = 0; i < 4; i++ ) {
        unsigned char bytes[LENGTH];
        for ( int j = 0; j < LENGTH; j++ ) {
            bytes[j] = HELLO[j];
        }
        bytes[places[i]] ^= 0x55;
        try {
            inflate(bytes, LENGTH);
            EXPECT_TRUE(FALSE);
        }
        catch ( const ZipException &problem ) {
            EXPECT_STREQ(messages[i], problem.getMessage().c_str());
        }
    }
}
#endif

TEST(InflaterInputStreamTest, given_aStream_when_skipping_then_theNextByteAndTheEnd)
{
    ByteArrayInputStream source(HELLO, LENGTH);
    InflaterInputStream input(&source);
    EXPECT_THROW(input.skip(-1), IllegalArgumentException);
    EXPECT_EQ(6, input.skip(6));
    EXPECT_EQ('w', input.read());
    EXPECT_EQ(1, input.available());
    EXPECT_EQ(16, input.skip(1000));
    EXPECT_EQ(0, input.available());
    EXPECT_EQ(-1, input.read());
}

TEST(InflaterInputStreamTest, given_aClosedStreamOrAMark_when_using_then_ioException)
{
    ByteArrayInputStream source(HELLO, LENGTH);
    InflaterInputStream input(&source);
    EXPECT_FALSE(input.markSupported());
    input.mark(10);
    EXPECT_THROW(input.reset(), IOException);
    EXPECT_EQ('h', input.read());
    input.close();
    input.close();
    EXPECT_THROW(input.read(), IOException);
    EXPECT_THROW(input.available(), IOException);
    EXPECT_THROW(input.skip(1), IOException);
}

TEST(InflaterInputStreamTest, given_wrongArguments_when_constructing_then_theExceptionsOfJava)
{
    ByteArrayInputStream source(HELLO, LENGTH);
    Inflater inflater;
    EXPECT_THROW(InflaterInputStream input(((InputStream *)(NULL))), NullPointerException);
    EXPECT_THROW(InflaterInputStream input(&source, ((Inflater *)(NULL))), NullPointerException);
    EXPECT_THROW(InflaterInputStream input(&source, &inflater, 0), IllegalArgumentException);
}
#endif

VITRAL_TEST_MAIN()
