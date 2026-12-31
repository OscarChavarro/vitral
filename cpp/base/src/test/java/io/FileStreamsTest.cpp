#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <poll.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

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
#include <netinet/in.h>
#include <sys/socket.h>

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

/// In a pipe, the bytes that arrived, also the ones in the buffer of the C library
TEST(FileStreamsTest, availableInAPipe)
{
    // 1. Arrange
    int ends[2];
    unsigned char buffer[8];
    ASSERT_EQ(0, pipe(ends));
    FILE *stream = fdopen(ends[0], "rb");
    java::FileInputStream input(stream);

    // Action
    const int atStart = input.available();
    ASSERT_EQ(5, write(ends[1], "hello", 5));
    const int arrived = input.available();
    const int first = input.read();
    const int afterFirst = input.available();
    ASSERT_EQ(2, write(ends[1], "ab", 2));
    const int withMore = input.available();
    const int count = input.read(buffer, 0, withMore);
    const int afterAll = input.available();
    close(ends[1]);

    // Assert
    EXPECT_EQ(0, atStart);
    EXPECT_EQ(5, arrived);
    EXPECT_EQ('h', first);
    EXPECT_EQ(4, afterFirst);
    EXPECT_EQ(6, withMore);
    EXPECT_EQ(6, count);
    EXPECT_EQ("elloab", std::string(reinterpret_cast<const char *>(buffer), 6));
    EXPECT_EQ(0, afterAll);
    EXPECT_EQ(0, input.available());
    EXPECT_EQ(-1, input.read());
    std::fclose(stream);
}

/// The system takes some time to give to a terminal what was written in the other side
static bool
waitForTerminal(FILE *stream)
{
    struct pollfd terminal = {fileno(stream), POLLIN, 0};
    return poll(&terminal, 1, 5000) == 1;
}

/// In a terminal, the lines that are complete; its end of file is not the last one
TEST(FileStreamsTest, availableInATerminal)
{
    // 1. Arrange
    unsigned char buffer[16];
    const int master = posix_openpt(O_RDWR | O_NOCTTY);
    ASSERT_GE(master, 0);
    ASSERT_EQ(0, grantpt(master));
    ASSERT_EQ(0, unlockpt(master));
    FILE *stream = std::fopen(ptsname(master), "rb");
    ASSERT_NE(nullptr, stream);
    {
        java::FileInputStream input(stream);

        // Action
        const int atStart = input.available();
        ASSERT_EQ(3, write(master, "sta", 3));
        const int halfLine = input.available();
        ASSERT_EQ(4, write(master, "tus\n", 4));
        ASSERT_TRUE(waitForTerminal(stream));
        const int line = input.available();
        const int count = input.read(buffer, 0, line);
        ASSERT_EQ(1, write(master, "\x04", 1)); // Ctrl-D
        const int end = input.read();
        ASSERT_EQ(3, write(master, "ab\n", 3));
        ASSERT_TRUE(waitForTerminal(stream));
        const int afterEnd = input.read(buffer, 0, input.available());

        // Assert
        EXPECT_EQ(0, atStart);
        EXPECT_EQ(0, halfLine);
        EXPECT_EQ(7, line);
        EXPECT_EQ(7, count);
        EXPECT_EQ(-1, end);
        EXPECT_EQ(3, afterEnd);
    }
    std::fclose(stream);
    close(master);
}

TEST(FileStreamsTest, lastModifiedIsInMilliseconds)
{
    // 1. Arrange
    TemporaryFile temporary;
    const unsigned char bytes[] = {1};
    temporary.write(bytes, 1);
    struct timespec times[2];
    times[0].tv_sec = 1000;
    times[0].tv_nsec = 0;
    times[1].tv_sec = 1234567890;
    times[1].tv_nsec = 987654321;
    ASSERT_EQ(0, utimensat(AT_FDCWD, temporary.name(), times, 0));

    // Action / Assert
    EXPECT_EQ(1234567890987LL, java::File(temporary.name()).lastModified());
    EXPECT_EQ(0, java::File("/nonexistent/vitral/file").lastModified());
    EXPECT_EQ(0, java::File("").lastModified());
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
    if ( access("/proc/self/mem", R_OK) != 0 ) {
        GTEST_SKIP() << "/proc/self/mem is not available";
    }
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
    if ( access("/dev/full", W_OK) != 0 ) {
        GTEST_SKIP() << "/dev/full is not available";
    }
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

/// The path that Java gives has no repeated separators nor one at its end
TEST(FileStreamsTest, given_pathsWithSeparators_when_askingForTheName_then_asInJava)
{
    const char *cases[][3] = {{"a/b/", "a/b", "b"}, {"a//b", "a/b", "b"}, {"/", "/", ""}, {"//", "/", ""},
        {"a/", "a", "a"}, {"", "", ""}, {"/x/y/z", "/x/y/z", "z"}, {"x", "x", "x"}, {"/x", "/x", "x"}};
    for ( const auto &example : cases ) {
        const java::File file{java::String(example[0])};
        EXPECT_STREQ(example[1], file.getPath().c_str()) << example[0];
        EXPECT_STREQ(example[2], file.getName().c_str()) << example[0];
        EXPECT_STREQ(example[1], java::File(example[0]).getPath().c_str()) << example[0];
    }
}

/// Goes back to the folder of the process when it goes out of scope
class CurrentFolder {
  private:
    int former;

  public:
    explicit CurrentFolder(const char *path) : former(open(".", O_RDONLY)) { EXPECT_EQ(0, chdir(path)); }
    ~CurrentFolder()
    {
        EXPECT_EQ(0, fchdir(former));
        close(former);
    }
};

TEST(FileStreamsTest, given_theRootOrADeletedFolder_when_askingForTheAbsolutePath_then_itHasNoOtherNames)
{
    {
        const CurrentFolder root("/");
        EXPECT_STREQ("/a/b", java::File("a/b").getAbsolutePath().c_str());
    }
    {
        const TemporaryFile temporary;
        std::remove(temporary.name());
        ASSERT_TRUE(java::File(temporary.name()).mkdirs());
        const CurrentFolder deleted(temporary.name());
        ASSERT_EQ(0, rmdir(temporary.name()));
        // C++ port: there is no path to give
        EXPECT_STREQ("a/b", java::File("a/b").getAbsolutePath().c_str());
    }
}

TEST(FileStreamsTest, given_permissions_when_asking_then_theOnesOfTheFile)
{
    // Arrange
    const TemporaryFile temporary;
    const java::File file(temporary.name());

    // Action, Assert
    EXPECT_TRUE(file.canRead());
    EXPECT_TRUE(file.canWrite());
    if ( geteuid() != 0 ) {
        ASSERT_EQ(0, chmod(temporary.name(), 0));
        EXPECT_FALSE(file.canRead());
        EXPECT_FALSE(file.canWrite());
        EXPECT_THROW(java::FileInputStream(temporary.name()), java::FileNotFoundException);
    }
    EXPECT_FALSE(java::File("/nonexistent/vitral").canWrite());
}

TEST(FileStreamsTest, given_noName_when_opening_then_nullPointer)
{
    const char *missing = nullptr;
    EXPECT_THROW(java::FileInputStream input(missing), java::NullPointerException);
    EXPECT_THROW(java::FileOutputStream output(missing), java::NullPointerException);
}

TEST(FileStreamsTest, given_wrongArguments_when_writing_then_asInJava)
{
    // Arrange
    const TemporaryFile temporary;
    java::FileOutputStream output(temporary.name());
    const unsigned char bytes[] = {1};

    // Action, Assert
    EXPECT_THROW(output.write(nullptr, 0, 1), java::NullPointerException);
    EXPECT_THROW(output.write(bytes, -1, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(output.write(bytes, 0, -1), java::IndexOutOfBoundsException);
    EXPECT_TRUE(output.getFD().valid());
    output.dispose();
    EXPECT_FALSE(output.getFD().valid());
}

/// The stream of the caller stays open and without the error
TEST(FileStreamsTest, given_aStreamOfTheCaller_when_itCanNotBeWritten_then_closingThrows)
{
    if ( access("/dev/full", W_OK) != 0 ) {
        GTEST_SKIP() << "/dev/full is not available";
    }
    FILE *stream = std::fopen("/dev/full", "wb");
    java::FileOutputStream output(stream);
    output.write(1);
    EXPECT_THROW(output.close(), java::IOException);
    EXPECT_EQ(0, std::ferror(stream));
    std::fclose(stream);
}

TEST(FileStreamsTest, given_anOpenAndAClosedStream_when_askingForTheDescriptor_then_itsState)
{
    const TemporaryFile temporary;
    java::FileInputStream input(temporary.name());
    EXPECT_TRUE(input.getFD().valid());
    input.close();
    EXPECT_FALSE(input.getFD().valid());
}

/// The files of /proc have the size 0 for Java, although they have bytes
TEST(FileStreamsTest, given_aFileThatTheSystemMakes_when_askingForItsSize_then_zero)
{
    if ( access("/proc/self/status", R_OK) != 0 ) {
        GTEST_SKIP() << "/proc is not available";
    }
    java::FileInputStream input("/proc/self/status");
    EXPECT_EQ(0, input.getChannel()->size());
    EXPECT_EQ(0, input.available());
    EXPECT_EQ('N', input.read());
}

/// A socket that waits for clients has neither a position nor bytes
TEST(FileStreamsTest, given_aSocketWithoutConnection_when_askingWhatIsAvailable_then_exception)
{
    // Arrange
    const int server = socket(AF_INET, SOCK_STREAM, 0);
    ASSERT_GE(server, 0);
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    ASSERT_EQ(0, bind(server, reinterpret_cast<const sockaddr *>(&address), sizeof(address)));
    ASSERT_EQ(0, listen(server, 1));
    FILE *stream = fdopen(server, "rb");
    java::FileInputStream input(stream);

    // Action, Assert
    EXPECT_THROW(input.available(), java::IOException);
    EXPECT_THROW(input.getChannel()->position(), java::IOException);
    EXPECT_THROW(input.getChannel()->position(1), java::IOException);
    EXPECT_THROW(input.getChannel()->size(), java::IOException);
    std::fclose(stream);
}

TEST(FileStreamsTest, given_aFile_when_readingItWithAReader_then_itsBlocks)
{
    // Arrange
    const TemporaryFile temporary;
    temporary.write(reinterpret_cast<const unsigned char *>("abc"), 3);
    const java::File file(temporary.name());
    java::FileReader reader(file);
    char buffer[4] = {};

    // Action, Assert
    EXPECT_EQ(3, reader.read(buffer, 1, 3));
    EXPECT_STREQ("abc", std::string(buffer + 1, 3).c_str());
    EXPECT_EQ(-1, reader.read(buffer, 0, 4));
}
