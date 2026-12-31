#include <unistd.h>

#include <gtest/gtest.h>

#include "java/io/FileNotFoundException.h"
#include "java/io/IOException.h"
#include "java/io/RandomAccessFile.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/io/File.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/io/TemporaryFile.h"

TEST(RandomAccessFileTest, missingFileInReadMode)
{
    EXPECT_THROW(java::RandomAccessFile("/nonexistent/vitral/file", "r"), java::FileNotFoundException);
    EXPECT_THROW(java::RandomAccessFile("/nonexistent/vitral/file", "rw"), java::FileNotFoundException);
    EXPECT_THROW(java::RandomAccessFile("/tmp", "r"), java::FileNotFoundException);
    EXPECT_THROW(java::RandomAccessFile("", "r"), java::FileNotFoundException);
}

TEST(RandomAccessFileTest, unknownMode)
{
    // Action / Assert
    EXPECT_THROW(java::RandomAccessFile("/nonexistent/vitral/file", "w"), java::IllegalArgumentException);
}

TEST(RandomAccessFileTest, readAtAnyPosition)
{
    // 1. Arrange
    const unsigned char bytes[] = {'P', 'W', 'A', 'D', 2, 0, 0, 0, 16, 0, 0, 0};
    TemporaryFile file;
    unsigned char id[4];
    file.write(bytes, 12);

    // Action
    java::RandomAccessFile f(file.name(), "r");
    const bool valid1 = f.getFD().valid();

    // Assert
    ASSERT_TRUE(valid1);
    EXPECT_EQ(12, f.length());

    // Action
    f.seek(8);
    const int readValue1 = f.read();

    // Assert
    EXPECT_EQ(16, readValue1);

    // Action
    const int skipped = f.skipBytes(5);

    // Assert
    EXPECT_EQ(3, skipped);
    EXPECT_EQ(12, f.getFilePointer());

    // Action
    const int readValue2 = f.read();

    // Assert
    EXPECT_EQ(-1, readValue2);

    // Action
    f.seek(0);
    const int readValue3 = f.read(id, 0, 4);

    // Assert
    ASSERT_EQ(4, readValue3);
    EXPECT_EQ('P', id[0]);
    EXPECT_EQ('D', id[3]);

    // Action
    const long position = f.getChannel()->position();

    // Assert
    EXPECT_EQ(4, position);

    // Action
    f.getChannel()->position(1);
    const int readValue4 = f.read();

    // Assert
    EXPECT_EQ('W', readValue4);

    // Action / Assert
    EXPECT_THROW(f.write(1), java::IOException);
    EXPECT_THROW(f.seek(-1), java::IOException);

    // Action
    f.close();
    const bool valid2 = f.getFD().valid();

    // Assert
    EXPECT_FALSE(valid2);

    // Action / Assert
    EXPECT_THROW(f.getFilePointer(), java::IOException);
}

TEST(RandomAccessFileTest, readWriteMode)
{
    // 1. Arrange
    TemporaryFile file;
    const unsigned char first[] = {4, 3, 2, 1, 0xfb, 0xff, 0xff, 0xff};

    // Action / Assert
    {
        java::RandomAccessFile f(file.name(), "rw");
        ASSERT_TRUE(f.getFD().valid());
        f.write(first, 0, 8);
        f.seek(0);
        EXPECT_EQ(4, f.read());
        f.write(9);   // write right after a read
        EXPECT_EQ(2, f.getFilePointer());
        EXPECT_EQ(8, f.length());
    }
    {
        // "rw" does not truncate
        java::RandomAccessFile f(file.name(), "rw");
        EXPECT_EQ(8, f.length());
        EXPECT_EQ(4, f.read());
        EXPECT_EQ(9, f.read());
        f.seek(4);
        EXPECT_EQ(0xfb, f.read());
        f.setLength(2);
        EXPECT_EQ(2, f.length());
        EXPECT_EQ(2, f.getFilePointer());
    }
}

TEST(RandomAccessFileTest, invalidArgumentsAndReadMode)
{
    // 1. Arrange
    TemporaryFile temporary;
    const unsigned char bytes[] = {1, 2, 3, 4};
    unsigned char buffer[4];
    temporary.write(bytes, 4);
    java::RandomAccessFile file(temporary.name(), "r");

    // Action / Assert
    EXPECT_THROW(file.read(nullptr, 0, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(file.read(buffer, -1, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(file.read(buffer, 0, -1), java::IndexOutOfBoundsException);
    EXPECT_EQ(0, file.read(buffer, 0, 0));
    EXPECT_EQ(0, file.skipBytes(0));
    EXPECT_EQ(0, file.skipBytes(-3));
    EXPECT_THROW(file.write(bytes, 0, 1), java::IOException);
    EXPECT_THROW(file.write(1), java::IOException);
    EXPECT_THROW(file.setLength(1), java::IOException);
    EXPECT_EQ(4, file.length());
}

TEST(RandomAccessFileTest, readWriteModeCreatesTheFile)
{
    // 1. Arrange
    TemporaryFile temporary;
    const unsigned char bytes[] = {1, 2, 3, 4};
    std::remove(temporary.name());
    java::RandomAccessFile file(temporary.name(), "rw");

    // Action
    file.write(bytes, 1, 3);
    file.write(bytes, 0, 0);

    // Assert
    EXPECT_EQ(3, file.length());
    EXPECT_THROW(file.write(nullptr, 0, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(file.write(bytes, -1, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(file.setLength(-1), java::IOException);
    file.close();
    EXPECT_TRUE(java::File(temporary.name()).exists());
}

/// A directory can be opened but not read; /dev/full does not accept bytes
TEST(RandomAccessFileTest, errorsOfTheSystem)
{
    // 1. Arrange
    if ( access("/dev/full", W_OK) != 0 ) {
        GTEST_SKIP() << "/dev/full is not available";
    }
    java::RandomAccessFile full("/dev/full", "rw");
    unsigned char block[70000] = {};

    // Action / Assert
    EXPECT_THROW(full.write(block, 0, 70000), java::IOException);
    EXPECT_THROW(full.setLength(10), java::IOException);
}

/// The byte 0 of the memory of a process can not be read
TEST(RandomAccessFileTest, given_aFileThatCanNotBeRead_when_reading_then_exception)
{
    if ( access("/proc/self/mem", R_OK) != 0 ) {
        GTEST_SKIP() << "/proc/self/mem is not available";
    }
    java::RandomAccessFile file("/proc/self/mem", "r");
    unsigned char buffer[2];

    EXPECT_THROW(file.read(), java::IOException);
    EXPECT_THROW(file.read(buffer, 0, 2), java::IOException);
}

TEST(RandomAccessFileTest, given_aFullDevice_when_theBytesAreWritten_then_exception)
{
    if ( access("/dev/full", W_OK) != 0 ) {
        GTEST_SKIP() << "/dev/full is not available";
    }
    java::RandomAccessFile file("/dev/full", "rw");

    // The buffer of the C library is full before 100000 bytes
    EXPECT_THROW({
        for ( int i = 0; i < 100000; i++ ) {
            file.write(i);
        }
    }, java::IOException);
    file.write(1);
    EXPECT_THROW(file.close(), java::IOException);
    EXPECT_NO_THROW(file.close());
    EXPECT_FALSE(file.getFD().valid());
    EXPECT_THROW(file.read(), java::IOException);
    EXPECT_THROW(file.write(1), java::IOException);
    EXPECT_THROW(file.length(), java::IOException);
    EXPECT_THROW(file.seek(0), java::IOException);
}
