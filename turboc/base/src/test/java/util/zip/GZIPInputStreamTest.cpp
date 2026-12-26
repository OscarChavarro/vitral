#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#ifdef VITRAL_WITH_ZLIB
#include "java/io/ByteArrayInputStream.h"
#include "java/io/EOFException.h"
#include "java/lang/StringBuilder.h"
#include "java/util/zip/GZIPInputStream.h"
#include "java/util/zip/ZipException.h"

// The expected values are the ones that JDK 17 gives

// "hello world hello world" as Java's GZIPOutputStream writes it
enum { LENGTH = 34 };
static const unsigned char HELLO[LENGTH] = {31, 139, 8, 0, 0, 0, 0, 0, 0, 255, 203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1, 59, 206, 226, 234, 23, 0, 0, 0};

/// BORROW: `bytesRef`: valid during the call; never deleted here.
static String
inflate(const unsigned char *bytesRef, int length)
{
    ByteArrayInputStream source(bytesRef, length);
    GZIPInputStream input(&source);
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
        EXPECT_THROW(inflate(HELLO, lengths[i]), EOFException);
    }
}

#ifndef VSDK_WITHOUT_EXCEPTIONS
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
            EXPECT_TRUE(FALSE);
        }
        catch ( const ZipException &problem ) {
            EXPECT_STREQ(messages[i], problem.getMessage().c_str());
        }
    }
}
#endif

TEST(GZIPInputStreamTest, given_aClosedStream_when_reading_then_ioException)
{
    ByteArrayInputStream source(HELLO, LENGTH);
    GZIPInputStream input(&source);
    EXPECT_EQ(1, input.available());
    input.close();
    EXPECT_THROW(input.read(), IOException);
    EXPECT_THROW(input.available(), IOException);
}
#endif

VITRAL_TEST_MAIN()
