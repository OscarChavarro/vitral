#include <sys/file.h>
#include <fcntl.h>
#include <memory>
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
#include "java/io/FileInputStream.h"
#include "java/io/IOException.h"
#include "java/io/TemporaryFile.h"
#include "java/lang/IllegalArgumentException.h"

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

TEST_F(FileLockTest, SeveralFilesHaveTheirOwnLocks)
{
    // Arrange
    const TemporaryFile files[2];
    java::FileOutputStream first(path);
    java::FileOutputStream second(files[0].name());
    java::FileOutputStream third(files[1].name());
    std::unique_ptr<java::FileLock> firstLock(first.getChannel()->tryLock());
    std::unique_ptr<java::FileLock> secondLock(second.getChannel()->tryLock());
    std::unique_ptr<java::FileLock> thirdLock(third.getChannel()->tryLock());

    // Action: the one that is in the middle of the list
    secondLock->close();

    // Assert
    EXPECT_FALSE(secondLock->isValid());
    EXPECT_TRUE(firstLock->isValid());
    java::FileOutputStream again(path);
    java::FileOutputStream other(files[0].name());
    EXPECT_THROW(again.getChannel()->tryLock(), java::OverlappingFileLockException);
    const std::unique_ptr<java::FileLock> otherLock(other.getChannel()->tryLock());
    EXPECT_NE(nullptr, otherLock);
}

/// The other descriptor stands for the one of another program
TEST_F(FileLockTest, isNotGivenWhileAnotherProgramHasIt)
{
    const int descriptor = ::open(path, O_RDWR);
    ASSERT_EQ(0, flock(descriptor, LOCK_EX));
    java::FileOutputStream output(path);
    EXPECT_EQ(nullptr, output.getChannel()->tryLock());
    ::close(descriptor);
    const std::unique_ptr<java::FileLock> lock(output.getChannel()->tryLock());
    EXPECT_NE(nullptr, lock);
}

TEST_F(FileLockTest, FailuresOfTheSystemAreExceptions)
{
    // Arrange: the system closed the descriptor of the stream
    FILE *closed = std::fopen(path, "r");
    java::FileInputStream input(closed);
    const std::unique_ptr<java::FileLock> lock(input.getChannel()->tryLock());
    ASSERT_NE(nullptr, lock);
    ::close(fileno(closed));

    // Action, Assert
    EXPECT_THROW(lock->release(), java::IOException);
    EXPECT_FALSE(lock->isValid());
    EXPECT_THROW(input.getChannel()->tryLock(), java::IOException);
    std::fclose(closed);

#ifdef O_PATH
    // Action, Assert: a descriptor that only names the file has no lock
    FILE *name = fdopen(::open(path, O_PATH), "r");
    ASSERT_NE(nullptr, name);
    java::FileInputStream named(name);
    EXPECT_THROW(named.getChannel()->tryLock(), java::IOException);
    std::fclose(name);
#endif
}

TEST_F(FileLockTest, theChannelHasThePositionOfTheStream)
{
    // Arrange
    {
        java::FileOutputStream output(path);
        const unsigned char bytes[] = {1, 2, 3};
        output.write(bytes, 0, 3);
    }
    java::FileInputStream input(path);
    java::FileChannel *channel = input.getChannel();

    // Action, Assert
    EXPECT_EQ(3, channel->size());
    channel->position(2);
    EXPECT_EQ(2, channel->position());
    EXPECT_EQ(3, input.read());
    EXPECT_THROW(channel->position(-1), java::IllegalArgumentException);
    input.close();
    EXPECT_THROW(channel->position(), java::ClosedChannelException);
    EXPECT_THROW(channel->position(0), java::ClosedChannelException);
    EXPECT_THROW(channel->size(), java::ClosedChannelException);
}
