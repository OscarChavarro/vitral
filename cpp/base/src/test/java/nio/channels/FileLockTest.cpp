#include <cstdlib>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <gtest/gtest.h>
#include "java/io/FileOutputStream.h"
#include "java/lang/String.h"
#include "java/nio/channels/ClosedChannelException.h"
#include "java/nio/channels/FileChannel.h"
#include "java/nio/channels/FileLock.h"
#include "java/nio/channels/OverlappingFileLockException.h"

// The exclusive lock of a file, between its streams and other programs.

class FileLockTest : public ::testing::Test {
  protected:
    char path[64] = "/tmp/vitralFileLockXXXXXX";

    void SetUp() override
    {
        const int descriptor = mkstemp(path);
        ASSERT_GE(descriptor, 0);
        ::close(descriptor);
    }

    void TearDown() override { unlink(path); }

    // Exit status of the shell command `flock`, which asks for the same lock
    int lockFromShell() const
    {
        const java::String command = java::String("flock --nonblock ") + path + " true";
        return std::system(command.c_str());
    }
};

TEST_F(FileLockTest, isRefusedWhileAnotherStreamHasIt)
{
    java::FileOutputStream first(path);
    java::FileLock *lock = first.getChannel()->tryLock();
    ASSERT_NE(lock, nullptr);
    EXPECT_TRUE(lock->isValid());

    java::FileOutputStream second(path);
    EXPECT_THROW(second.getChannel()->tryLock(), java::OverlappingFileLockException);
    EXPECT_THROW(first.getChannel()->tryLock(), java::OverlappingFileLockException);

    lock->release();
    EXPECT_FALSE(lock->isValid());
    lock->release();
    java::FileLock *next = second.getChannel()->tryLock();
    EXPECT_NE(next, nullptr);
    delete next;
    delete lock;
}

TEST_F(FileLockTest, isReleasedWhenTheStreamIsClosed)
{
    java::FileOutputStream first(path);
    java::FileLock *lock = first.getChannel()->tryLock();
    ASSERT_NE(lock, nullptr);
    first.close();
    EXPECT_FALSE(lock->isValid());
    EXPECT_THROW(lock->release(), java::ClosedChannelException);
    delete lock;

    java::FileOutputStream second(path);
    java::FileLock *next = second.getChannel()->tryLock();
    EXPECT_NE(next, nullptr);
    delete next;
}

TEST_F(FileLockTest, isTheOneOfTheShellCommand)
{
    if ( std::system("command -v flock > /dev/null") != 0 ) {
        GTEST_SKIP() << "no flock command";
    }
    java::FileOutputStream stream(path);
    EXPECT_EQ(lockFromShell(), 0);
    java::FileLock *lock = stream.getChannel()->tryLock();
    ASSERT_NE(lock, nullptr);
    EXPECT_NE(lockFromShell(), 0);
    lock->release();
    EXPECT_EQ(lockFromShell(), 0);
    delete lock;
}

TEST_F(FileLockTest, needsAnOpenChannel)
{
    java::FileOutputStream stream(path);
    stream.close();
    EXPECT_THROW(stream.getChannel()->tryLock(), java::ClosedChannelException);
}

/// A child process keeps the file open, and not its lock
TEST_F(FileLockTest, isReleasedWhenTheStreamIsClosedInSpiteOfAChildProcess)
{
    java::FileOutputStream first(path);
    java::FileLock *lock = first.getChannel()->tryLock();
    ASSERT_NE(lock, nullptr);
    int channelToChild[2];
    ASSERT_EQ(0, pipe(channelToChild));
    const pid_t child = fork();
    if ( child == 0 ) {
        ::close(channelToChild[1]);
        char byte;
        _exit(read(channelToChild[0], &byte, 1) == 0 ? 0 : 1);
    }
    ::close(channelToChild[0]);

    first.write('a');
    first.close();
    java::FileOutputStream second(path);
    java::FileLock *next = second.getChannel()->tryLock();
    EXPECT_NE(next, nullptr);

    ::close(channelToChild[1]);
    waitpid(child, nullptr, 0);
    delete next;
    delete lock;
}
