#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/IOException.h"
#include "java/io/RandomAccessFile.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/io/TemporaryFile.h"

TEST(RandomAccessFileTest, missingFileInReadMode)
{
    // Action
    RandomAccessFile f("/nonexistent/vitral/file", "r");

    // Assert
    EXPECT_FALSE(f.getFD().valid());
    EXPECT_FALSE(f.getChannel()->isOpen());

    // Action / Assert
    EXPECT_THROW(f.read(), IOException);
    EXPECT_THROW(f.length(), IOException);
    f.close();
}

TEST(RandomAccessFileTest, unknownMode)
{
    // Action / Assert
    EXPECT_THROW(RandomAccessFile("/nonexistent/vitral/file", "w"), IllegalArgumentException);
}

TEST(RandomAccessFileTest, readAtAnyPosition)
{
    // 1. Arrange
    const unsigned char bytes[] = {'P', 'W', 'A', 'D', 2, 0, 0, 0, 16, 0, 0, 0};
    TemporaryFile file;
    file.write(bytes, 12);
    RandomAccessFile f(file.name(), "r");
    ASSERT_TRUE(f.getFD().valid());

    // Action
    const long length = f.length();

    // Assert
    EXPECT_EQ(12, length);

    // Action
    f.seek(8);
    const int byteAtEight = f.read();
    const int skipped = f.skipBytes(5);
    const int position = f.getFilePointer();
    const int atEnd = f.read();

    // Assert
    EXPECT_EQ(16, byteAtEight);
    EXPECT_EQ(3, skipped);
    EXPECT_EQ(12, position);
    EXPECT_EQ(-1, atEnd);

    // Action
    f.seek(0);
    unsigned char id[4];
    const int count = f.read(id, 0, 4);

    // Assert
    ASSERT_EQ(4, count);
    EXPECT_EQ('P', id[0]);
    EXPECT_EQ('D', id[3]);
    EXPECT_EQ(4, f.getChannel()->position());

    // Action
    f.getChannel()->position(1);
    const int byteAtOne = f.read();

    // Assert
    EXPECT_EQ('W', byteAtOne);

    // Action / Assert
    EXPECT_THROW(f.write(1), IOException);
    EXPECT_THROW(f.seek(-1), IOException);

    // Action
    f.close();

    // Assert
    EXPECT_FALSE(f.getFD().valid());

    // Action / Assert
    EXPECT_THROW(f.getFilePointer(), IOException);
}

TEST(RandomAccessFileTest, readWriteMode)
{
    // 1. Arrange
    TemporaryFile file;
    const unsigned char first[] = {4, 3, 2, 1, 0xfb, 0xff, 0xff, 0xff};
    {
        RandomAccessFile f(file.name(), "rw");
        ASSERT_TRUE(f.getFD().valid());

        // Action
        f.write(first, 0, 8);
        f.seek(0);
        const int firstByte = f.read();

        // Assert
        EXPECT_EQ(4, firstByte);

        // Action
        f.write(9);   // write right after a read

        // Assert
        EXPECT_EQ(2, f.getFilePointer());
        EXPECT_EQ(8, f.length());
    }
    {
        // Action
        // "rw" does not truncate
        RandomAccessFile f(file.name(), "rw");
        const long length = f.length();
        const int first = f.read();
        const int second = f.read();

        // Assert
        EXPECT_EQ(8, length);
        EXPECT_EQ(4, first);
        EXPECT_EQ(9, second);

        // Action
        f.seek(4);
        const int byteAtFour = f.read();

        // Assert
        EXPECT_EQ(0xfb, byteAtFour);

        // Action
        f.setLength(2);

        // Assert
        EXPECT_EQ(2, f.length());
        EXPECT_EQ(2, f.getFilePointer());
    }
}

VITRAL_TEST_MAIN()
