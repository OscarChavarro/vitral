#include <gtest/gtest.h>

#include "java/io/ByteArrayInputStream.h"
#include "java/io/BufferedInputStream.h"
#include "java/io/BufferedOutputStream.h"
#include "java/io/InputStream.h"
#include "java/io/InputStreamReader.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/ResourceLimit.h"
#include "java/lang/RuntimeException.h"

TEST(ByteArrayStreamsTest, inputReadsWithoutCopying)
{
    // 1. Arrange
    unsigned char bytes[] = {10, 20, 30, 40, 50};
    java::ByteArrayInputStream is(bytes, 1, 3);
    bytes[2] = 31;

    // Action
    const int available = is.available();
    const int readValue1 = is.read();
    const int readValue2 = is.read();
    is.mark(0);
    const int readValue3 = is.read();
    const int readValue4 = is.read();
    is.reset();
    const int readValue5 = is.read();
    const long skipped = is.skip(5);

    // Assert
    EXPECT_EQ(3, available);
    EXPECT_EQ(20, readValue1);
    EXPECT_EQ(31, readValue2);
    EXPECT_EQ(40, readValue3);
    EXPECT_EQ(-1, readValue4);
    EXPECT_EQ(40, readValue5);
    EXPECT_EQ(0, skipped);
}

TEST(ByteArrayStreamsTest, inputBlockReads)
{
    // 1. Arrange
    const unsigned char bytes[] = {1, 2, 3};
    java::ByteArrayInputStream is(bytes, 3);
    unsigned char buffer[4] = {0, 0, 0, 0};

    // Action
    const int readValue1 = is.read(buffer, 1, 2);

    // Assert
    EXPECT_EQ(2, readValue1);
    EXPECT_EQ(1, buffer[1]);

    // Action
    const int readValue2 = is.read(buffer, 0, 4);

    // Assert
    EXPECT_EQ(1, readValue2);
    EXPECT_EQ(3, buffer[0]);

    // Action
    const int readValue3 = is.read(buffer, 0, 4);
    // As in Java, closing has no effect
    is.close();
    const int readValue4 = is.read();

    // Assert
    EXPECT_EQ(-1, readValue3);
    EXPECT_EQ(-1, readValue4);
}

TEST(ByteArrayStreamsTest, outputGrows)
{
    // 1. Arrange
    java::ByteArrayOutputStream os(1);
    unsigned char block[100];
    for ( int i = 0; i < 100; i++ ) {
        block[i] = static_cast<unsigned char>(i);
    }

    // Action
    os.write(7);
    os.write(block, 10, 90);
    const unsigned char* bytes1 = os.toByteArray();
    const unsigned char* bytes2 = os.toByteArray();
    const unsigned char* bytes3 = os.toByteArray();

    // Assert
    EXPECT_EQ(91, os.size());
    EXPECT_EQ(7, bytes1[0]);
    EXPECT_EQ(10, bytes2[1]);
    EXPECT_EQ(99, bytes3[90]);

    // Action
    os.reset();

    // Assert
    EXPECT_EQ(0, os.size());
}

TEST(ByteArrayStreamsTest, inputLimits)
{
    // 1. Arrange
    unsigned char bytes[] = {1, 2, 3};
    unsigned char buffer[4] = {};
    java::ByteArrayInputStream input(bytes, 3);

    // Action / Assert
    EXPECT_TRUE(input.markSupported());
    EXPECT_EQ(0, input.read(buffer, 0, 0));
    EXPECT_EQ(-1, input.read(nullptr, 0, 1));
    EXPECT_EQ(0, input.skip(-2));
    EXPECT_EQ(1, input.skip(1));
    EXPECT_EQ(2, input.read());
    EXPECT_EQ(1, input.skip(10));
    EXPECT_EQ(-1, input.read());
}

TEST(ByteArrayStreamsTest, outputIgnoresMissingBytes)
{
    // 1. Arrange
    java::ByteArrayOutputStream output;
    const unsigned char bytes[] = {1, 2, 3};

    // Action
    output.write(nullptr, 0, 3);
    output.write(bytes, 1, 0);
    output.write(bytes, 1, 2);
    output.dispose();

    // Assert
    ASSERT_EQ(2, output.size());
    EXPECT_EQ(2, static_cast<unsigned char>(output.toByteArray()[0]));
    EXPECT_EQ(3, static_cast<unsigned char>(output.toByteArray()[1]));
}

namespace {

/// A stream of numbers 0, 1, 2, ... that only defines what a stream has to
class CountingStream : public java::InputStream {
  private:
    int next;
    int end;

  public:
    bool isClosed;

    explicit CountingStream(int inEnd) : next(0), end(inEnd), isClosed(false) {}
    int read() override { return next < end ? next++ & 0xff : -1; }
    int read(unsigned char *buffer, int offset, int length) override
    {
        int i = 0;
        while ( i < length && next < end ) {
            buffer[offset + i++] = static_cast<unsigned char>(next++);
        }
        return i == 0 && length > 0 ? -1 : i;
    }
    void close() override { isClosed = true; }
};

}

TEST(ByteArrayStreamsTest, defaultMethodsOfAnInputStream)
{
    // 1. Arrange
    CountingStream input(10000);

    // Action
    const long first = input.skip(5000);
    const int next = input.read();
    const long last = input.skip(100000);

    // Assert
    EXPECT_EQ(5000, first);
    EXPECT_EQ(5000 & 0xff, next);
    EXPECT_EQ(10000 - 5001, last);
    EXPECT_EQ(0, input.available());
    input.dispose();
    EXPECT_TRUE(input.isClosed);
}

TEST(ByteArrayStreamsTest, readerOverAStream)
{
    // 1. Arrange
    CountingStream input(3);
    java::InputStreamReader reader(input);

    // Action
    const int first = reader.read();
    const int second = reader.read();
    reader.close();

    // Assert
    EXPECT_EQ(0, first);
    EXPECT_EQ(1, second);
    EXPECT_TRUE(input.isClosed);
}

TEST(ByteArrayStreamsTest, bufferedStreamsUseTheirStream)
{
    // 1. Arrange
    java::ByteArrayOutputStream bytes;
    java::BufferedOutputStream output(&bytes);
    java::BufferedOutputStream withoutStream(nullptr);
    java::BufferedInputStream withoutInput(nullptr);
    const unsigned char values[] = {7, 8, 9};
    unsigned char buffer[3];

    // Action
    output.write(6);
    output.write(values, 1, 2);
    output.flush();
    output.close();
    output.write(1);
    withoutStream.write(1);
    withoutStream.write(values, 0, 3);
    withoutStream.flush();
    withoutStream.close();

    // Assert
    EXPECT_EQ(-1, withoutInput.read());
    EXPECT_EQ(-1, withoutInput.read(buffer, 0, 3));
    ASSERT_GE(bytes.size(), 3);
    EXPECT_EQ(6, static_cast<unsigned char>(bytes.toByteArray()[0]));
    EXPECT_EQ(8, static_cast<unsigned char>(bytes.toByteArray()[1]));
    EXPECT_EQ(9, static_cast<unsigned char>(bytes.toByteArray()[2]));
}

TEST(ByteArrayStreamsTest, given_aSizeOutOfRange_when_makingAnOutput_then_asInJava)
{
    try {
        java::ByteArrayOutputStream output(-1);
        FAIL();
    }
    catch ( const java::IllegalArgumentException &problem ) {
        EXPECT_STREQ("Negative initial size: -1", problem.getMessage().c_str());
    }
    java::ByteArrayOutputStream empty(0);
    empty.write(4);
    EXPECT_EQ(1, empty.size());
}

/// The memory is not used, so the system does not give it
TEST(ByteArrayStreamsTest, given_aSizeThatCanNotBeDoubled_when_makingAnOutput_then_itHasIt)
{
    java::ByteArrayOutputStream output(0x40000001);
    output.write(4);
    EXPECT_EQ(1, output.size());
    EXPECT_EQ(4, output.toByteArray()[0]);
}

/// Java throws `OutOfMemoryError`
TEST(ByteArrayStreamsTest, given_noMemory_when_makingAnOutput_then_exception)
{
#if defined(__SANITIZE_ADDRESS__)
    GTEST_SKIP() << "the sanitizer reserves more memory than the limit";
#endif
    const ResourceLimit limit(RLIMIT_AS, 1UL << 30);
    EXPECT_THROW(java::ByteArrayOutputStream(0x7ffffff0), java::RuntimeException);
}

TEST(ByteArrayStreamsTest, given_blocks_when_readingThroughAReader_then_theyAreTheOnesOfTheStream)
{
    CountingStream input(70);
    java::InputStreamReader reader(input);
    char block[70] = {};
    EXPECT_EQ(66, reader.read(block, 1, 66));
    EXPECT_EQ('A', block[66]);
    EXPECT_EQ(4, reader.read(block, 0, 70));
    EXPECT_EQ(-1, reader.read(block, 0, 70));
}

TEST(ByteArrayStreamsTest, given_aStream_when_disposing_then_itsBytesCanBeRead)
{
    const unsigned char bytes[] = {3};
    java::ByteArrayInputStream input(bytes, 1);
    input.dispose();
    EXPECT_EQ(3, input.read());
}
