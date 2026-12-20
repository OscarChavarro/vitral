#include "vsdk/toolkit/common/VSDK.h"
#include <stdio.h>

#include "vsdk/toolkit/VitralTest.h"

#include "java/io/IOException.h"
#include "java/io/OutputStream.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/common/logging/LogFile.h"

class LogFileTestStream : public OutputStream {
  public:
    StringBuilder bytes;
    BOOLEAN closed;
    BOOLEAN failing;

    LogFileTestStream() : closed(FALSE), failing(FALSE) {}
    virtual void write(int value) {
        if ( failing ) {
            throw IOException("disk full");
        }
        bytes.append((char)value);
    }
    virtual void write(const unsigned char *buffer, int offset, int length) {
        for ( int i = 0; i < length; i++ ) {
            write((int)buffer[offset + i]);
        }
    }
    virtual void flush() {}
    virtual void close() { closed = TRUE; }
};

static String
logFileContents(const String &name)
{
    StringBuilder text;
    FILE *file = fopen(name.c_str(), "rb");
    if ( file == NULL ) {
        return String("<missing>");
    }
    int c;
    while ( (c = fgetc(file)) != EOF ) {
        text.append((char)c);
    }
    fclose(file);
    return text.toString();
}

TEST(LogFileTest, FileHoldsThePiecesInOrder) {
    // Arrange
    const String name = vitralTestTempDir() + "netlog.txt";
    LogFile log;

    // Act
    BOOLEAN opened = log.open(name);
    log.write("first ");
    log.write("");
    log.write("line\n");
    log.write("\xC3\xA1rbol\n");
    log.close();

    // Assert
    EXPECT_TRUE(opened);
    EXPECT_FALSE(log.isOpen());
    EXPECT_STREQ(logFileContents(name).c_str(), "first line\n\xC3\xA1rbol\n");
    remove(name.c_str());
}

TEST(LogFileTest, ExistingFileIsTruncated) {
    // Arrange
    const String name = vitralTestTempDir() + "debug0.txt";
    FILE *old = fopen(name.c_str(), "wb");
    if ( old != NULL ) {
        fputs("old contents", old);
        fclose(old);
    }
    LogFile log;

    // Act
    log.open(name);
    log.close();

    // Assert
    EXPECT_STREQ(logFileContents(name).c_str(), "");
    remove(name.c_str());
}

TEST(LogFileTest, MissingFolderIsNotOpen) {
    // Arrange
    LogFile log;

    // Act
    BOOLEAN opened = log.open(vitralTestTempDir() + "missing/netlog.txt");
    log.write("lost");

    // Assert
    EXPECT_FALSE(opened);
    EXPECT_FALSE(log.isOpen());
}

TEST(LogFileTest, StreamGetsTheTextAndIsClosed) {
    // Arrange
    LogFileTestStream bytes;
    LogFile log;

    // Act
    BOOLEAN opened = log.open(&bytes);
    log.write("to the stream");
    log.close();
    log.write(" after closing");

    // Assert
    EXPECT_TRUE(opened);
    EXPECT_STREQ(bytes.bytes.toString().c_str(), "to the stream");
    EXPECT_TRUE(bytes.closed);
}

#ifndef VSDK_WITHOUT_EXCEPTIONS
TEST(LogFileTest, FailingStreamClosesTheLog) {
    // Arrange
    LogFileTestStream failing;
    failing.failing = TRUE;
    LogFile log;
    log.open(&failing);

    // Act
    log.write("lost");

    // Assert
    EXPECT_FALSE(log.isOpen());
}
#endif

TEST(LogFileTest, NullStreamIsNotOpen) {
    // Act
    LogFile log;
    BOOLEAN opened = log.open((OutputStream *)NULL);

    // Assert
    EXPECT_FALSE(opened);
}

VITRAL_TEST_MAIN()
