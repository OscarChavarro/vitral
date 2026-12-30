#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/TemporaryFile.h"
#include "java/net/_SocketWait.h"

// What can be read without waiting, and the dates of the files.

// The pseudoterminals of Unix 98 and the dates with nanoseconds
#if defined(__GLIBC__) && defined(__GLIBC_PREREQ)
#if __GLIBC_PREREQ(2, 3)
#define TEST_WITH_GLIBC_2_3
#endif
#endif

/// In a pipe, the bytes that arrived, also the ones in the buffer of the C library
TEST(FileStreamsTest, availableInAPipe)
{
    int ends[2];
    unsigned char buffer[8];
    ASSERT_EQ(0, pipe(ends));
    FILE *stream = fdopen(ends[0], "rb");
    FileInputStream input(stream);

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

    EXPECT_EQ(0, atStart);
    EXPECT_EQ(5, arrived);
    EXPECT_EQ('h', first);
    EXPECT_EQ(4, afterFirst);
    EXPECT_EQ(6, withMore);
    EXPECT_EQ(6, count);
    EXPECT_EQ(0, memcmp("elloab", buffer, 6));
    EXPECT_EQ(0, afterAll);
    EXPECT_EQ(0, input.available());
    EXPECT_EQ(-1, input.read());
    fclose(stream);
}

#ifdef TEST_WITH_GLIBC_2_3
/// The system takes some time to give to a terminal what was written in the other side
static BOOLEAN
waitForTerminal(FILE *stream)
{
    return _SocketWait::untilReadable(fileno(stream), -1, 5000) == 1;
}

/// In a terminal, the lines that are complete; its end of file is not the last one
TEST(FileStreamsTest, availableInATerminal)
{
    unsigned char buffer[16];
    const int master = posix_openpt(O_RDWR | O_NOCTTY);
    ASSERT_GE(master, 0);
    ASSERT_EQ(0, grantpt(master));
    ASSERT_EQ(0, unlockpt(master));
    FILE *stream = fopen(ptsname(master), "rb");
    ASSERT_TRUE(stream != NULL);
    {
        FileInputStream input(stream);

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

        EXPECT_EQ(0, atStart);
        EXPECT_EQ(0, halfLine);
        EXPECT_EQ(7, line);
        EXPECT_EQ(7, count);
        EXPECT_EQ(-1, end);
        EXPECT_EQ(3, afterEnd);
    }
    fclose(stream);
    close(master);
}
#endif

TEST(FileStreamsTest, lastModifiedIsInMilliseconds)
{
    TemporaryFile temporary;
    const unsigned char bytes[] = {1};
    temporary.write(bytes, 1);
    struct timeval times[2];
    times[0].tv_sec = 1000;
    times[0].tv_usec = 0;
    times[1].tv_sec = 1234567890;
    times[1].tv_usec = 987654;
    ASSERT_EQ(0, utimes(temporary.name(), times));

    const long long modified = File(temporary.name()).lastModified();

    EXPECT_EQ(VSDK_LL(1234567890), modified / 1000);
#ifdef TEST_WITH_GLIBC_2_3
    EXPECT_EQ(987, modified % 1000);
#endif
    EXPECT_EQ(0, File("/nonexistent/vitral/file").lastModified());
    EXPECT_EQ(0, File("").lastModified());
}

VITRAL_TEST_MAIN()
