#include <string>
#include <gtest/gtest.h>
#include "java/io/IOException.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/LogFile.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/FatalErrorsAsExceptions.h"
#include "vsdk/toolkit/common/logging/Logger.h"

namespace {

class MemoryOutputStream : public java::OutputStream {
  public:
    std::string bytes;

    void write(int value) override { bytes.push_back(static_cast<char>(value)); }
    void write(const unsigned char *buffer, int offset, int length) override {
        bytes.append(reinterpret_cast<const char *>(buffer) + offset, length);
    }
    void flush() override {}
    void close() override {}
};

class LoggerTest : public ::testing::Test {
  protected:
    void TearDown() override { Logger::setOutput(nullptr); }
};

TEST_F(LoggerTest, given_noOutput_when_reportMessage_then_itGoesToStandardError) {
    // Action
    testing::internal::CaptureStderr();
    Logger::reportMessage("LoggerTest", Logger::WARNING, "LoggerTest.sample", "the default output");
    const std::string report = testing::internal::GetCapturedStderr();

    // Assert
    EXPECT_EQ(Logger::getOutput(), nullptr);
    EXPECT_EQ(report, "the default output\n");
}

TEST_F(LoggerTest, given_openLog_when_reportMessageWithException_then_theLineGoesToTheLog) {
    // 1. Arrange
    MemoryOutputStream file;
    LogFile log;
    log.open(&file);
    Logger::setOutput(&log);
    const java::IOException cause("the cause");

    // Action
    testing::internal::CaptureStderr();
    Logger::reportMessageWithException("LoggerTest", Logger::ERROR, "LoggerTest.sample", "into the log", &cause);
    const std::string report = testing::internal::GetCapturedStderr();

    // Assert
    EXPECT_EQ(file.bytes, "into the log | exception: the cause\n");
    EXPECT_EQ(report, "");
}

TEST_F(LoggerTest, given_closedLog_when_reportMessage_then_itGoesToStandardErrorAgain) {
    // 1. Arrange
    MemoryOutputStream file;
    LogFile log;
    log.open(&file);
    Logger::setOutput(&log);
    log.close();

    // Action
    testing::internal::CaptureStderr();
    Logger::reportMessage("LoggerTest", Logger::WARNING, "LoggerTest.sample", "after the log");
    const std::string report = testing::internal::GetCapturedStderr();

    // Assert
    EXPECT_EQ(report, "after the log\n");
    EXPECT_EQ(file.bytes, "");
}

}

/// The level is documented: only a fatal error is more than a message
TEST_F(LoggerTest, given_nonFatalLevel_when_reportMessage_then_itIsOnlyWritten) {
    for ( const int level : {Logger::WARNING, Logger::ERROR} ) {
        // Action
        testing::internal::CaptureStderr();
        Logger::reportMessage("LoggerTest", level, "LoggerTest.sample", "the sample message");
        const std::string report = testing::internal::GetCapturedStderr();

        // Assert
        EXPECT_EQ(report, "the sample message\n");
    }
}

TEST_F(LoggerTest, given_fatalLevelWithException_when_reported_then_itIsRaisedWithItsCause) {
    // 1. Arrange
    const FatalErrorsAsExceptions exceptions;
    const java::IOException cause("disk full");
    std::string message;

    // Action
    testing::internal::CaptureStderr();
    try {
        Logger::reportMessageWithException(
            "LoggerTest", Logger::FATAL_ERROR, "LoggerTest.sample", "the sample message", &cause);
    }
    catch ( const VSDKFatalException &e ) {
        message = e.getMessage().c_str();
    }
    const std::string report = testing::internal::GetCapturedStderr();

    // Assert
    EXPECT_NE(message.find("LoggerTest.sample"), std::string::npos);
    EXPECT_NE(message.find("the sample message"), std::string::npos);
    EXPECT_NE(message.find("disk full"), std::string::npos);
    EXPECT_NE(report.find("disk full"), std::string::npos);
}

TEST_F(LoggerTest, given_fatalLevelWithoutTexts_when_reported_then_theMessageIsStillMeaningful) {
    // 1. Arrange
    const FatalErrorsAsExceptions exceptions;
    std::string message;

    // Action
    testing::internal::CaptureStderr();
    try {
        Logger::reportMessage("", Logger::FATAL_ERROR, "", "");
    }
    catch ( const VSDKFatalException &e ) {
        message = e.getMessage().c_str();
    }
    testing::internal::GetCapturedStderr();

    // Assert
    EXPECT_EQ(message, "VSDK fatal error");
}

TEST_F(LoggerTest, given_bothSwitchesOff_when_fatalExceptionIsReported_then_executionContinues) {
    // 1. Arrange
    const FatalErrorsAsExceptions exceptions;
    Logger::setWithFatalExceptions(false);

    // Action
    testing::internal::CaptureStderr();
    EXPECT_NO_THROW(Logger::reportMessageWithException(
        "LoggerTest", Logger::FATAL_ERROR, "LoggerTest.sample", "message", nullptr));
    const std::string report = testing::internal::GetCapturedStderr();
    Logger::setWithFatalExceptions(true);

    // Assert
    EXPECT_FALSE(Logger::isWithSystemExit());
    EXPECT_EQ(report, "message\n");
}

/// C++ only: in Java this switch asks for the exception, too
TEST_F(LoggerTest, given_systemExit_when_fatalErrorIsReported_then_theProcessEnds) {
    // Action / Assert
    EXPECT_EXIT({
        Logger::setWithSystemExit(true);
        Logger::reportMessage("LoggerTest", Logger::FATAL_ERROR, "LoggerTest.sample", "the last message");
    }, testing::ExitedWithCode(1), "the last message");
}
