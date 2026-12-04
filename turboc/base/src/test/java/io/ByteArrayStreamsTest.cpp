#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"

TEST(ByteArrayStreamsTest, inputReadsWithoutCopying)
{
    // 1. Arrange
    unsigned char bytes[] = {10, 20, 30, 40, 50};
    ByteArrayInputStream is(bytes, 1, 3);

    // Action
    const int available = is.available();
    const int first = is.read();
    bytes[2] = 31;
    const int second = is.read();
    is.mark(0);
    const int third = is.read();
    const int atEnd = is.read();
    is.reset();
    const int afterReset = is.read();
    const long skipped = is.skip(5);

    // Assert
    EXPECT_EQ(3, available);
    EXPECT_EQ(20, first);
    EXPECT_EQ(31, second);
    EXPECT_EQ(40, third);
    EXPECT_EQ(-1, atEnd);
    EXPECT_EQ(40, afterReset);
    EXPECT_EQ(0, skipped);
}

TEST(ByteArrayStreamsTest, inputBlockReads)
{
    // 1. Arrange
    const unsigned char bytes[] = {1, 2, 3};
    ByteArrayInputStream is(bytes, 3);
    unsigned char buffer[4] = {0, 0, 0, 0};

    // Action
    const int firstCount = is.read(buffer, 1, 2);

    // Assert
    EXPECT_EQ(2, firstCount);
    EXPECT_EQ(1, buffer[1]);

    // Action
    const int secondCount = is.read(buffer, 0, 4);
    const int countAtEnd = is.read(buffer, 0, 4);

    // Assert
    EXPECT_EQ(1, secondCount);
    EXPECT_EQ(3, buffer[0]);
    EXPECT_EQ(-1, countAtEnd);

    // Action
    // As in Java, closing has no effect
    is.close();
    const int afterClose = is.read();

    // Assert
    EXPECT_EQ(-1, afterClose);
}

TEST(ByteArrayStreamsTest, outputGrows)
{
    // 1. Arrange
    ByteArrayOutputStream os(1);
    unsigned char block[100];
    for ( int i = 0; i < 100; i++ ) {
        block[i] = ((unsigned char)(i));
    }

    // Action
    os.write(7);
    os.write(block, 10, 90);

    // Assert
    EXPECT_EQ(91, os.size());
    EXPECT_EQ(7, os.toByteArray()[0]);
    EXPECT_EQ(10, os.toByteArray()[1]);
    EXPECT_EQ(99, os.toByteArray()[90]);

    // Action
    os.reset();

    // Assert
    EXPECT_EQ(0, os.size());
}

VITRAL_TEST_MAIN()
