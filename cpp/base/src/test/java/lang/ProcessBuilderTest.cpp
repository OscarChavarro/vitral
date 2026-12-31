#include <memory>
#include <gtest/gtest.h>
#include "java/lang/Process.h"
#include "java/io/IOException.h"
#include "java/lang/IllegalThreadStateException.h"
#include "java/lang/Thread.h"
#include "java/lang/ProcessBuilder.h"
#include "java/io/OutputStream.h"
#include "java/lang/ResourceLimit.h"

TEST(ProcessBuilderTest, PipesBothStandardStreams)
{
    // 1. Arrange
    java::ProcessBuilder builder("tr a-z A-Z");
    java::Process *process = builder.start();
    const unsigned char text[] = "abc\n";
    process->getOutputStream()->write(text, 0, 4);
    process->getOutputStream()->close();
    unsigned char buffer[16];
    int count = 0;
    int read;

    // Action
    while ( (read = process->getInputStream()->read(buffer, count, 16 - count)) > 0 ) {
        count += read;
    }

    // Assert
    EXPECT_EQ(4, count);
    EXPECT_EQ('A', buffer[0]);
    EXPECT_EQ('C', buffer[2]);

    // Action
    const int exitCode = process->waitFor();

    // Assert
    EXPECT_EQ(0, exitCode);

    // Action
    const int exitValue = process->exitValue();

    // Assert
    EXPECT_EQ(0, exitValue);
    delete process;
}

TEST(ProcessBuilderTest, ExitValueOfTheCommand)
{
    // 1. Arrange
    java::ProcessBuilder builder("exit 3");
    builder.redirectInput(java::ProcessBuilder::Redirect::INHERIT);
    java::Process *process = builder.start();

    // Action
    const int readValue = process->getInputStream()->read();

    // Assert
    EXPECT_EQ(-1, readValue);

    // Action
    const int exitCode = process->waitFor();

    // Assert
    EXPECT_EQ(3, exitCode);
    delete process;
}

TEST(ProcessBuilderTest, EmptyCommandIsRejected)
{
    // Action / Assert
    EXPECT_THROW(java::ProcessBuilder("").start(), java::IOException);
}

TEST(ProcessBuilderTest, ExitValueOfARunningProcessThrows)
{
    // 1. Arrange
    java::ProcessBuilder builder("cat");
    builder.redirectInput(java::ProcessBuilder::Redirect::PIPE);
    builder.redirectOutput(java::ProcessBuilder::Redirect::PIPE);
    const std::unique_ptr<java::Process> process(builder.start());

    // Action / Assert
    // It waits for its input
    EXPECT_THROW(process->exitValue(), java::IllegalThreadStateException);
    process->getOutputStream()->flush();
    process->getOutputStream()->close();
    EXPECT_EQ(0, process->waitFor());
    EXPECT_EQ(0, process->exitValue());
}

TEST(ProcessBuilderTest, ExitValueOfAnEndedProcessDoesNotNeedWaitFor)
{
    // 1. Arrange
    java::ProcessBuilder builder("exit 3");
    const std::unique_ptr<java::Process> process(builder.start());
    int value = -1;

    // Action
    while ( value < 0 ) {
        try {
            value = process->exitValue();
        }
        catch ( const java::IllegalThreadStateException & ) {
            java::Thread::sleep(1);
        }
    }

    // Assert
    EXPECT_EQ(3, value);
}

/// As in Java, 128 plus the number of the signal
TEST(ProcessBuilderTest, DestroyEndsTheProcess)
{
    // 1. Arrange
    java::ProcessBuilder builder("exec cat");
    builder.redirectInput(java::ProcessBuilder::Redirect::PIPE);
    const std::unique_ptr<java::Process> process(builder.start());

    // Action
    process->destroy();
    const int value = process->waitFor();
    process->destroy();

    // Assert
    EXPECT_EQ(128 + 15, value);
}

TEST(ProcessBuilderTest, ReadsOfNothing)
{
    // 1. Arrange
    java::ProcessBuilder builder("echo text");
    builder.redirectOutput(java::ProcessBuilder::Redirect::PIPE);
    const std::unique_ptr<java::Process> process(builder.start());
    unsigned char buffer[8];

    // Action
    const int withoutLength = process->getInputStream()->read(buffer, 0, 0);
    const int withoutBuffer = process->getInputStream()->read(nullptr, 0, 4);
    const int first = process->getInputStream()->read();

    // Assert
    EXPECT_EQ(0, withoutLength);
    EXPECT_EQ(-1, withoutBuffer);
    EXPECT_EQ('t', first);
    EXPECT_EQ(0, process->waitFor());
}

TEST(ProcessBuilderTest, TheBytesOfItsInputAreWrittenOneByOne)
{
    java::ProcessBuilder builder("read text; test \"$text\" = ab");
    const std::unique_ptr<java::Process> process(builder.start());
    process->getOutputStream()->write('a');
    process->getOutputStream()->write(0x100 + 'b');
    process->getOutputStream()->write('\n');
    EXPECT_EQ(0, process->waitFor());
}

TEST(ProcessBuilderTest, ExitValueOfAProcessEndedByASignal)
{
    // 1. Arrange
    const std::unique_ptr<java::Process> waited(java::ProcessBuilder("kill -9 $$").start());
    const std::unique_ptr<java::Process> asked(java::ProcessBuilder("kill -9 $$").start());

    // Action
    int value = -1;
    for ( int i = 0; i < 2000 && value == -1; i++ ) {
        try {
            value = asked->exitValue();
        }
        catch ( const java::IllegalThreadStateException & ) {
            java::Thread::sleep(1);
        }
    }

    // Assert
    EXPECT_EQ(137, waited->waitFor());
    EXPECT_EQ(137, value);
}

TEST(ProcessBuilderTest, WithoutDescriptorsOrProcessesThereIsAnException)
{
    java::ProcessBuilder builder("true");
    {
        // One pipe can be made, and the other one can not
        const FreeDescriptors limit(2);
        EXPECT_THROW(builder.start(), java::IOException);
        // The first one was closed
        EXPECT_THROW(builder.start(), java::IOException);
        builder.redirectInput(java::ProcessBuilder::Redirect::INHERIT);
        const std::unique_ptr<java::Process> process(builder.start());
        EXPECT_EQ(0, process->waitFor());
    }
    if ( geteuid() != 0 ) {
        const ResourceLimit limit(RLIMIT_NPROC, 0);
        EXPECT_THROW(builder.start(), java::IOException);
    }
}
