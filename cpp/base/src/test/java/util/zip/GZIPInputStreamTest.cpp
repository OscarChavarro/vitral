#ifdef VITRAL_WITH_ZLIB
#include <gtest/gtest.h>
#include "java/io/ByteArrayInputStream.h"
#include "java/io/EOFException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/NullPointerException.h"
#include "java/lang/StringBuilder.h"
#include "java/util/zip/GZIPInputStream.h"
#include "java/util/zip/ZipException.h"

// The expected values are the ones that JDK 17 gives

// "hello world hello world" as Java's GZIPOutputStream writes it
static const int LENGTH = 34;
static const unsigned char HELLO[LENGTH] = {31, 139, 8, 0, 0, 0, 0, 0, 0, 255, 203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1, 59, 206, 226, 234, 23, 0, 0, 0};

/// BORROW: `bytesRef`: valid during the call; never deleted here.
static java::String
inflate(const unsigned char *bytesRef, int length)
{
    java::ByteArrayInputStream source(bytesRef, length);
    java::GZIPInputStream input(&source);
    java::StringBuilder text;
    unsigned char block[5];
    int count = input.read(block, 0, 5);
    while ( count >= 0 ) {
        text.append(reinterpret_cast<const char *>(block), 0, count);
        count = input.read(block, 0, 5);
    }
    EXPECT_EQ(0, input.available());
    return text.toString();
}

TEST(GZIPInputStreamTest, given_oneOrTwoMembers_when_reading_then_theirText)
{
    // Arrange: the second member is followed by other bytes
    unsigned char two[2 * LENGTH + 3] = {0};
    for ( int i = 0; i < 2 * LENGTH; i++ ) {
        two[i] = HELLO[i % LENGTH];
    }

    // Action, Assert
    EXPECT_STREQ("hello world hello world", inflate(HELLO, LENGTH).c_str());
    EXPECT_EQ(46, inflate(two, 2 * LENGTH + 3).length());
}

TEST(GZIPInputStreamTest, given_aTruncatedStream_when_reading_then_eofException)
{
    const int lengths[] = {0, 1, 2, 3, 9, 10, 15, LENGTH - 8, LENGTH - 1};
    for ( int i = 0; i < 9; i++ ) {
        EXPECT_THROW(inflate(HELLO, lengths[i]), java::EOFException) << lengths[i];
    }
}

TEST(GZIPInputStreamTest, given_damagedBytes_when_reading_then_zipExceptionWithTheMessageOfJava)
{
    const int places[] = {0, 2, 12, LENGTH - 8, LENGTH - 1};
    const char *const messages[] = {"Not in GZIP format", "Unsupported compression method",
        "invalid distance too far back", "Corrupt GZIP trailer", "Corrupt GZIP trailer"};
    for ( int i = 0; i < 5; i++ ) {
        unsigned char bytes[LENGTH];
        for ( int j = 0; j < LENGTH; j++ ) {
            bytes[j] = HELLO[j];
        }
        bytes[places[i]] ^= 0x55;
        try {
            inflate(bytes, LENGTH);
            FAIL() << places[i];
        }
        catch ( const java::ZipException &problem ) {
            EXPECT_STREQ(messages[i], problem.getMessage().c_str());
        }
    }
}

TEST(GZIPInputStreamTest, given_aClosedStream_when_reading_then_ioException)
{
    java::ByteArrayInputStream source(HELLO, LENGTH);
    java::GZIPInputStream input(&source);
    EXPECT_EQ(1, input.available());
    input.close();
    EXPECT_THROW(input.read(), java::IOException);
    EXPECT_THROW(input.available(), java::IOException);
}
TEST(GZIPInputStreamTest, given_aHeaderWithAllItsFields_when_reading_then_theTextOrACorruptHeader)
{
    // Arrange: extra field, name, comment and checksum
    static const unsigned char header[] = {31, 139, 8, 2 | 4 | 8 | 16, 0, 0, 0, 0, 0, 255, 3, 0, 'a', 'b', 'c', 'n', '.',
        't', 0, 'h', 'i', 0, 28, 110};
    const int headerLength = sizeof(header);
    unsigned char bytes[sizeof(header) + LENGTH - 10];
    for ( int i = 0; i < headerLength; i++ ) {
        bytes[i] = header[i];
    }
    for ( int i = 10; i < LENGTH; i++ ) {
        bytes[headerLength + i - 10] = HELLO[i];
    }

    // Action, Assert
    java::ByteArrayInputStream source(bytes, sizeof(bytes));
    java::GZIPInputStream input(&source, 7);
    java::StringBuilder text;
    for ( int value = input.read(); value != -1; value = input.read() ) {
        text.append(static_cast<char>(value));
    }
    EXPECT_STREQ("hello world hello world", text.toString().c_str());

    // Action, Assert
    bytes[headerLength - 2]++;
    try {
        inflate(bytes, sizeof(bytes));
        FAIL();
    }
    catch ( const java::ZipException &problem ) {
        EXPECT_STREQ("Corrupt GZIP header", problem.getMessage().c_str());
    }
}

TEST(GZIPInputStreamTest, given_manyOtherBytesAfterTheMember_when_reading_then_theyAreIgnored)
{
    unsigned char bytes[LENGTH + 40] = {0};
    for ( int i = 0; i < LENGTH; i++ ) {
        bytes[i] = HELLO[i];
    }
    EXPECT_STREQ("hello world hello world", inflate(bytes, sizeof(bytes)).c_str());
}

TEST(GZIPInputStreamTest, given_noInputOrNoBuffer_when_constructing_then_theExceptionsOfJava)
{
    java::ByteArrayInputStream source(HELLO, LENGTH);
    EXPECT_THROW(java::GZIPInputStream input(nullptr), java::NullPointerException);
    EXPECT_THROW(java::GZIPInputStream input(&source, 0), java::IllegalArgumentException);
    EXPECT_STREQ("", java::ZipException().getMessage().c_str());
}
#endif
