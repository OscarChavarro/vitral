#include "vsdk/toolkit/common/VSDK.h"
#include <stdio.h>

#include "vsdk/toolkit/VitralTest.h"

#include "java/io/IOException.h"
#include "java/io/OutputStream.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/common/logging/LogFile.h"
#include "vsdk/toolkit/common/logging/Logger.h"

class LoggerTestStream : public OutputStream {
  public:
    StringBuilder bytes;

    virtual void write(int value) { bytes.append((char)value); }
    virtual void write(const unsigned char *buffer, int offset, int length) {
        for ( int i = 0; i < length; i++ ) {
            bytes.append((char)buffer[offset + i]);
        }
    }
    virtual void flush() {}
    virtual void close() {}
};

TEST(LoggerTest, NoOutputByDefault) {
    // Assert
    EXPECT_TRUE(Logger::getOutput() == NULL);
}

TEST(LoggerTest, OpenLogGetsTheReport) {
    // Arrange
    LoggerTestStream file;
    LogFile log;
    log.open(&file);
    Logger::setOutput(&log);
    IOException cause("the cause");

    // Act
    Logger::reportMessageWithException("LoggerTest", Logger::ERROR, "LoggerTest.sample", "into the log", &cause);
    Logger::setOutput(NULL);

    // Assert
    EXPECT_STREQ(file.bytes.toString().c_str(), "into the log | exception: the cause\n");
}

TEST(LoggerTest, ClosedLogGetsNothing) {
    // Arrange
    LoggerTestStream file;
    LogFile log;
    log.open(&file);
    Logger::setOutput(&log);
    log.close();

    // Act
    Logger::reportMessage("LoggerTest", Logger::WARNING, "LoggerTest.sample", "after the log");
    Logger::setOutput(NULL);

    // Assert
    EXPECT_STREQ(file.bytes.toString().c_str(), "");
}

VITRAL_TEST_MAIN()
