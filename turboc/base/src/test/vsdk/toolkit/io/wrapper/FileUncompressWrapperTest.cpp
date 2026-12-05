#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __TURBOC__
#include <dir.h>
#else
#include <unistd.h>
#endif

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/wrapper/FileUncompressWrapper.h"
#include "vsdk/toolkit/io/wrapper/PipeInputStream.h"
#include "vsdk/toolkit/io/wrapper/PipeOutputStream.h"

// Files written and read through the compression programs, the commands of
// the pipes and directly. The programs are the ones of a POSIX system (gzip
// and bzip2); DOS has no pipes, and there the cases of the pipes are skipped.
// The files are made in the folder of the temporary files, with 8.3 names.

static const char *const TEXT = "first line\nsecond line\n";

static void
writeText(OutputStream *stream, const char *text)
{
    const char *c;
    for ( c = text; *c != '\0'; c++ ) {
        stream->write((unsigned char)(*c));
    }
}

// The text of the stream, up to 255 bytes
static void
readAll(InputStream *stream, char *text)
{
    int length = 0;
    int value = stream->read();
    while ( value >= 0 && length < 255 ) {
        text[length] = (char)value;
        length++;
        value = stream->read();
    }
    text[length] = '\0';
}

static void
contentOf(const String &name, char *text)
{
    int length = 0;
    FILE *fd = fopen(name.c_str(), "rb");
    if ( fd != NULL ) {
        int value = fgetc(fd);
        while ( value != EOF && length < 255 ) {
            text[length] = (char)value;
            length++;
            value = fgetc(fd);
        }
        fclose(fd);
    }
    text[length] = '\0';
}

TEST(FileUncompressWrapperTest, given_compressedFileNames_when_writingAndReadingThem_then_passThroughTheirPrograms)
{
#ifdef __TURBOC__
    GTEST_SKIP();
#endif
    // 1. Arrange
    const String folder = vitralTestTempDir() + "fuwcomp";
    ASSERT_TRUE(FilePersistenceElement::checkDirectory(folder.c_str()));
    // Names with spaces and quotes are quoted for the shell
    const char *names[] = {"plain text's.gz", "text.bz2"};
    const char *magics[] = {"\x1f\x8b", "BZ"};
    int i;

    for ( i = 0; i < 2; i++ ) {
        const String name = folder + "/" + names[i];
        int writePipe = -1;
        int readPipe = -1;
        char read[256];
        char content[256];

        // Action
        OutputStream *output = FileUncompressWrapper::openOutputStreamCompressWrapper(name.c_str(), &writePipe);
        ASSERT_TRUE(output != NULL);
        writeText(output, TEXT);
        FileUncompressWrapper::closeOutputStream(output);
        InputStream *input = FileUncompressWrapper::openInputStreamCompressWrapper(name.c_str(), &readPipe);
        ASSERT_TRUE(input != NULL);
        readAll(input, read);
        FileUncompressWrapper::closeInputStream(input);
        contentOf(name, content);
        remove(name.c_str());

        // Assert
        EXPECT_EQ(1, writePipe);
        EXPECT_EQ(1, readPipe);
        EXPECT_EQ(0, strncmp(magics[i], content, 2));
        EXPECT_STREQ(TEXT, read);
    }
    rmdir(folder.c_str());
}

TEST(FileUncompressWrapperTest, given_plainFileName_when_writingAndReadingIt_then_isNotAPipe)
{
    // 1. Arrange
    const String name = vitralTestTempDir() + "fuwtext.txt";
    int writePipe = -1;
    int readPipe = -1;
    char read[256];
    char content[256];

    // Action
    OutputStream *output = FileUncompressWrapper::openOutputStreamCompressWrapper(name.c_str(), &writePipe);
    ASSERT_TRUE(output != NULL);
    writeText(output, TEXT);
    FileUncompressWrapper::closeOutputStream(output);
    InputStream *input = FileUncompressWrapper::openInputStreamCompressWrapper(name.c_str(), &readPipe);
    ASSERT_TRUE(input != NULL);
    readAll(input, read);
    FileUncompressWrapper::closeInputStream(input);
    contentOf(name, content);
    remove(name.c_str());

    // Assert
    EXPECT_EQ(0, writePipe);
    EXPECT_EQ(0, readPipe);
    EXPECT_STREQ(TEXT, content);
    EXPECT_STREQ(TEXT, read);
}

TEST(FileUncompressWrapperTest, given_commandNames_when_writingAndReadingThem_then_passThroughTheCommands)
{
#ifdef __TURBOC__
    GTEST_SKIP();
#endif
    // 1. Arrange
    const String file = vitralTestTempDir() + "fuwcopy.txt";
    const String writeCommand = String("|cat > '") + file + "'";
    const String readCommand = String("|tr a-z A-Z < '") + file + "'";
    int writePipe = -1;
    int readPipe = -1;
    char read[256];
    char content[256];

    // Action
    OutputStream *output = FileUncompressWrapper::openOutputStreamCompressWrapper(writeCommand.c_str(), &writePipe);
    ASSERT_TRUE(output != NULL);
    writeText(output, TEXT);
    FileUncompressWrapper::closeOutputStream(output);
    InputStream *input = FileUncompressWrapper::openInputStreamCompressWrapper(readCommand.c_str(), &readPipe);
    ASSERT_TRUE(input != NULL);
    readAll(input, read);
    FileUncompressWrapper::closeInputStream(input);
    contentOf(file, content);
    remove(file.c_str());

    // Assert
    EXPECT_EQ(1, writePipe);
    EXPECT_EQ(1, readPipe);
    EXPECT_STREQ(TEXT, content);
    EXPECT_STREQ("FIRST LINE\nSECOND LINE\n", read);
}

TEST(FileUncompressWrapperTest, given_namesThatCanNotBeOpened_when_openingThem_then_giveNoStream)
{
    // 1. Arrange
    const String directory = vitralTestTempDir() + "fuwdir";
    const String slash = directory + "/";
    const String missing = directory + "/missing.txt";
    ASSERT_TRUE(FilePersistenceElement::checkDirectory(directory.c_str()));
    const char *names[] = {NULL, "", slash.c_str(), directory.c_str(), missing.c_str()};
    int isPipe = -1;
    int i;

    for ( i = 0; i < 5; i++ ) {
        // Action
        InputStream *input = FileUncompressWrapper::openInputStreamCompressWrapper(names[i], &isPipe);

        // Assert
        EXPECT_TRUE(input == NULL);
        EXPECT_EQ(0, isPipe);

        // The missing file is created
        if ( i < 4 ) {
            // Action
            OutputStream *output = FileUncompressWrapper::openOutputStreamCompressWrapper(names[i], &isPipe);

            // Assert
            EXPECT_TRUE(output == NULL);
            EXPECT_EQ(0, isPipe);
        }
    }
    FileUncompressWrapper::closeInputStream(NULL);
    FileUncompressWrapper::closeOutputStream(NULL);
    rmdir(directory.c_str());
}

TEST(FileUncompressWrapperTest, given_pipesWithoutCommand_when_usingThem_then_areClosedAndIgnoreTheirUse)
{
    // 1. Arrange
    PipeInputStream input(NULL);
    PipeOutputStream output("");
    unsigned char buffer[4] = {0, 0, 0, 0};

    // Action
    output.write(1);
    output.write(buffer, 0, 4);
    output.flush();
    output.dispose();
    const int value = input.read();
    const int count = input.read(buffer, 0, 4);
    input.dispose();

    // Assert
    EXPECT_FALSE(input.isOpen());
    EXPECT_FALSE(output.isOpen());
    EXPECT_EQ(-1, value);
    EXPECT_EQ(-1, count);
}

TEST(FileUncompressWrapperTest, given_pipes_when_usingThemWithNullBuffersOrNegativeRanges_then_readAndWriteNothing)
{
#ifdef __TURBOC__
    GTEST_SKIP();
#endif
    // 1. Arrange
    const String file = vitralTestTempDir() + "fuwbytes";
    const String command = String("cat > '") + file + "'";
    PipeOutputStream output(command.c_str());
    PipeInputStream input("printf abc");
    unsigned char buffer[4] = {0, 0, 0, 0};
    char content[256];

    // Action
    output.write(NULL, 0, 1);
    output.write(buffer, -1, 2);
    output.write(buffer, 0, 0);
    output.write('x');
    output.close();
    const int nullCount = input.read(NULL, 0, 1);
    const int negativeCount = input.read(buffer, 0, -1);
    const int emptyCount = input.read(buffer, 0, 0);
    const int first = input.read();
    const int count = input.read(buffer, 0, 4);
    input.close();
    contentOf(file, content);
    remove(file.c_str());

    // Assert
    EXPECT_STREQ("x", content);
    EXPECT_EQ(-1, nullCount);
    EXPECT_EQ(-1, negativeCount);
    EXPECT_EQ(0, emptyCount);
    EXPECT_EQ('a', first);
    EXPECT_EQ(2, count);
    EXPECT_EQ('b', buffer[0]);
    EXPECT_EQ('c', buffer[1]);
}

VITRAL_TEST_MAIN()
