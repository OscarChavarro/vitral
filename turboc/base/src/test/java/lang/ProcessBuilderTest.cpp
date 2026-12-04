#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Process.h"
#include "java/lang/ProcessBuilder.h"

TEST(ProcessBuilderTest, PipesBothStandardStreams)
{
    // 1. Arrange
    ProcessBuilder builder("tr a-z A-Z");

    // Action
    Process *process = builder.start();
    const unsigned char text[] = "abc\n";
    process->getOutputStream()->write(text, 0, 4);
    process->getOutputStream()->close();
    unsigned char buffer[16];
    int count = 0;
    int read;
    while ( (read = process->getInputStream()->read(buffer, count, 16 - count)) > 0 ) {
        count += read;
    }
    const int waitedValue = process->waitFor();
    const int exitValue = process->exitValue();

    // Assert
    EXPECT_EQ(4, count);
    EXPECT_EQ('A', buffer[0]);
    EXPECT_EQ('C', buffer[2]);
    EXPECT_EQ(0, waitedValue);
    EXPECT_EQ(0, exitValue);
    delete process;
}

TEST(ProcessBuilderTest, ExitValueOfTheCommand)
{
    // 1. Arrange
    ProcessBuilder builder("exit 3");
    builder.redirectInput(ProcessBuilder::Redirect::INHERIT);

    // Action
    Process *process = builder.start();
    const int firstByte = process->getInputStream()->read();
    const int waitedValue = process->waitFor();

    // Assert
    EXPECT_EQ(-1, firstByte);
    EXPECT_EQ(3, waitedValue);
    delete process;
}

VITRAL_TEST_MAIN()
