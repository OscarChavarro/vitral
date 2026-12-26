#include <cstdio>
#include <string>

#include <gtest/gtest.h>

#include "java/io/FileNotFoundException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/NullPointerException.h"
#include "java/nio/channels/ClosedChannelException.h"
#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/FileOutputStream.h"
#include "java/io/FileReader.h"
#include "java/io/IOException.h"
#include "java/io/TemporaryFile.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"

// Files that are read and written through streams, as in `java.io`.

TEST(FileStreamsTest, inputSkipsAndTellsWhatIsAvailable)
{
    // 1. Arrange
    TemporaryFile temporary;
    const unsigned char bytes[] = {10, 20, 30, 40, 50};
    temporary.write(bytes, 5);
    java::FileInputStream input(temporary.name());

    // Action
    const int atStart = input.available();
    const long skipped = input.skip(3);
    const int afterSkip = input.available();
    const int read = input.read();
    const long back = input.skip(-2);
    const int again = input.read();

    // Assert
    EXPECT_EQ(5, atStart);
    EXPECT_EQ(3, skipped);
    EXPECT_EQ(2, afterSkip);
    EXPECT_EQ(40, read);
    EXPECT_EQ(-2, back);
    EXPECT_EQ(30, again);
    EXPECT_THROW(input.skip(-10), java::IOException);

    // Action
    // As in Java, it is possible to go beyond the end
    input.skip(100);

    // Assert
    EXPECT_EQ(0, input.available());
    EXPECT_EQ(-1, input.read());
}

TEST(FileStreamsTest, invalidReads)
{
    // 1. Arrange
    TemporaryFile temporary;
    const unsigned char bytes[] = {10, 20};
    unsigned char buffer[2];
    temporary.write(bytes, 2);
    java::FileInputStream input(temporary.name());

    // Action / Assert
    EXPECT_EQ(0, input.read(buffer, 0, 0));
    EXPECT_THROW(input.read(nullptr, 0, 1), java::NullPointerException);
    EXPECT_THROW(input.read(buffer, -1, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(input.read(buffer, 0, -1), java::IndexOutOfBoundsException);
}

/// The byte 0 of the memory of a process can not be read
TEST(FileStreamsTest, errorsOfReadingAreExceptions)
{
    // 1. Arrange
    unsigned char buffer[2];
    java::FileInputStream input("/proc/self/mem");

    // Action / Assert
    EXPECT_THROW(input.read(), java::IOException);
    EXPECT_THROW(input.read(buffer, 0, 2), java::IOException);
}

/// The device /dev/full does not accept any byte
TEST(FileStreamsTest, errorsOfWritingAreExceptions)
{
    // 1. Arrange
    const unsigned char bytes[] = {1, 2};

    // Action / Assert
    {
        java::FileOutputStream output("/dev/full");
        output.write(1);
        EXPECT_THROW(output.flush(), java::IOException);
    }
    {
        java::FileOutputStream output("/dev/full");
        output.write(bytes, 0, 2);
        EXPECT_THROW(output.close(), java::IOException);
    }
    {
        // The destructor does not throw
        java::FileOutputStream output("/dev/full");
        output.write(1);
    }
    {
        FILE *stream = std::fopen("/dev/full", "wb");
        std::setvbuf(stream, nullptr, _IONBF, 0);
        {
            java::FileOutputStream output(stream);
            EXPECT_THROW(output.write(1), java::IOException);
            EXPECT_THROW(output.write(bytes, 0, 2), java::IOException);
        }
        std::fclose(stream);
    }
}

TEST(FileStreamsTest, aFileThatCanNotBeOpenedThrows)
{
    EXPECT_THROW(java::FileInputStream("/nonexistent/vitral/file"), java::FileNotFoundException);
    EXPECT_THROW(java::FileOutputStream("/nonexistent/vitral/file"), java::FileNotFoundException);
    EXPECT_THROW(java::FileReader("/nonexistent/vitral/file"), java::FileNotFoundException);
    EXPECT_THROW(java::FileInputStream("/tmp"), java::FileNotFoundException);
    EXPECT_THROW(java::FileOutputStream("/tmp"), java::FileNotFoundException);
    EXPECT_THROW(java::FileInputStream(""), java::FileNotFoundException);
    try {
        java::FileInputStream input("/nonexistent/vitral/file");
    }
    catch ( const java::FileNotFoundException &e ) {
        EXPECT_STREQ("/nonexistent/vitral/file (No such file or directory)", e.getMessage().c_str());
    }
}

TEST(FileStreamsTest, closedStreamsThrow)
{
    // 1. Arrange
    TemporaryFile temporary;
    const unsigned char bytes[] = {1, 2};
    java::FileOutputStream output(temporary.name());
    output.write(bytes, 0, 2);
    output.write(bytes, 0, 0);
    output.close();

    // Action / Assert
    EXPECT_THROW(output.write(3), java::IOException);
    EXPECT_THROW(output.write(bytes, 0, 2), java::IOException);
    EXPECT_NO_THROW(output.write(bytes, 0, 0));
    EXPECT_NO_THROW(output.flush());
    EXPECT_NO_THROW(output.close());

    java::FileInputStream input(temporary.name());
    input.close();
    unsigned char buffer[2];
    EXPECT_THROW(input.read(), java::IOException);
    EXPECT_THROW(input.read(buffer, 0, 2), java::IOException);
    EXPECT_THROW(input.read(buffer, -1, 2), java::IndexOutOfBoundsException);
    EXPECT_THROW(input.read(nullptr, 0, 2), java::NullPointerException);
    EXPECT_THROW(input.skip(1), java::IOException);
    EXPECT_THROW(input.available(), java::IOException);

    // Assert
    EXPECT_EQ(2, java::FileInputStream(temporary.name()).available());
}

TEST(FileStreamsTest, channelGivesThePosition)
{
    // 1. Arrange
    TemporaryFile temporary;
    const unsigned char bytes[] = {10, 20, 30};
    temporary.write(bytes, 3);
    java::FileInputStream input(temporary.name());

    // Action
    input.getChannel()->position(2);

    // Assert
    EXPECT_EQ(2, input.getChannel()->position());
    EXPECT_EQ(3, input.getChannel()->size());
    EXPECT_EQ(30, input.read());
    EXPECT_THROW(input.getChannel()->position(-1), java::IllegalArgumentException);

    // Action
    input.close();

    // Assert
    EXPECT_FALSE(input.getChannel()->isOpen());
    EXPECT_THROW(input.getChannel()->position(), java::ClosedChannelException);
    EXPECT_THROW(input.getChannel()->size(), java::ClosedChannelException);
    EXPECT_THROW(input.getChannel()->position(-1), java::ClosedChannelException);
}

TEST(FileStreamsTest, readerOfAPath)
{
    // 1. Arrange
    TemporaryFile temporary;
    temporary.write(reinterpret_cast<const unsigned char *>("ab"), 2);
    java::FileReader reader(temporary.name());

    // Action / Assert
    EXPECT_EQ('a', reader.read());
    EXPECT_EQ('b', reader.read());
    EXPECT_EQ(-1, reader.read());
    reader.close();
}

TEST(FileStreamsTest, listFilesGivesTheElementsOfADirectory)
{
    // 1. Arrange
    TemporaryFile temporary;
    std::remove(temporary.name());
    const std::string directory = temporary.name();
    ASSERT_TRUE(java::File(directory.c_str()).mkdirs());
    ASSERT_TRUE(java::File((directory + "/sub").c_str()).mkdirs());
    std::fclose(std::fopen((directory + "/file").c_str(), "wb"));

    for ( const std::string &name : {directory, directory + "/"} ) {
        // Action
        const java::File file(name.c_str());
        java::ArrayList<java::File *> children = file.listFiles();

        // Assert
        int directories = 0;
        int files = 0;
        EXPECT_EQ(2, children.size());
        for ( long i = 0; i < children.size(); i++ ) {
            const java::File *child = children.get(i);
            const std::string path = child->getPath().c_str();
            directories += child->isDirectory() && path == directory + "/sub" ? 1 : 0;
            files += child->isFile() && path == directory + "/file" ? 1 : 0;
            delete child;
        }
        EXPECT_EQ(1, directories);
        EXPECT_EQ(1, files);
    }
    std::remove((directory + "/file").c_str());
    std::remove((directory + "/sub").c_str());
}

/// As in Java, the file of an empty path does not exist
TEST(FileStreamsTest, fileOfAnEmptyPath)
{
    // 1. Arrange
    const java::File empty("");
    const java::File relative("some/name");
    const java::File absolute("/some/name");

    // Action
    const std::string current = empty.getAbsolutePath().c_str();

    // Assert
    EXPECT_FALSE(empty.exists());
    EXPECT_FALSE(empty.isDirectory());
    EXPECT_FALSE(empty.isFile());
    EXPECT_FALSE(empty.canRead());
    EXPECT_FALSE(empty.canWrite());
    EXPECT_FALSE(empty.mkdirs());
    EXPECT_EQ(0, empty.list().size());
    EXPECT_EQ(0, absolute.list().size());
    EXPECT_EQ('/', current[0]);
    EXPECT_EQ(current + "/some/name", relative.getAbsolutePath().c_str());
    EXPECT_STREQ("/some/name", absolute.getAbsolutePath().c_str());
    // Unlike Java, which gives false when nothing was created
    EXPECT_TRUE(java::File("/").mkdirs());
}
