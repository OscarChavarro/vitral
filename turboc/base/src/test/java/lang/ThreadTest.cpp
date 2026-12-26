#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Error.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/OutOfMemoryError.h"
#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "java/util/concurrent/Executors.h"

/**
Uses more stack than the system gives by default, usually 8 MB.
*/
class ThreadTestStackUser : public Runnable {
  private:
    long sum;

  public:
    ThreadTestStackUser(): sum(0) {}

    long
    getSum() const
    {
        return sum;
    }

    void
    run()
    {
#ifndef VITRAL_WITHOUT_PTHREADS
        volatile unsigned char room[24 * 1024 * 1024];
        for ( unsigned long i = 0; i < sizeof(room); i += 4096 ) {
            room[i] = 1;
            sum += room[i];
        }
#endif
    }
};

/*
C++ port note: without POSIX threads (VITRAL_WITHOUT_PTHREADS) no thread
starts, so only the name is tested.
*/
TEST(ThreadTest, threadHasTheStackThatWasAsked)
{
    // 1. Arrange
    ThreadTestStackUser user;
    Thread thread(NULL, &user, "stack", 32L * 1024L * 1024L);

    // Action
    thread.start();
    thread.join();

    // Assert
#ifndef VITRAL_WITHOUT_PTHREADS
    EXPECT_EQ(24 * 256, user.getSum());
#endif
    EXPECT_STREQ("stack", thread.getName().c_str());
}

TEST(ThreadTest, sleepWaitsAtLeastTheGivenTime)
{
    // 1. Arrange
    const long long start = System::nanoTime();

    // Action
    Thread::sleep(0, 200000L);
    Thread::sleep(0);
    Thread::sleep(-1);
    const long long elapsed = System::nanoTime() - start;

    // Assert: only the lower bound does not depend on the load of the machine
    EXPECT_TRUE(elapsed >= 200000L);
}

#ifndef VSDK_WITHOUT_EXCEPTIONS
/**
@return true when `sleep` rejects its arguments
*/
static BOOLEAN
threadTestIsRejected(long long millis, long nanos)
{
    try {
        Thread::sleep(millis, nanos);
    }
    catch ( const IllegalArgumentException & ) {
        return TRUE;
    }
    return FALSE;
}

TEST(ThreadTest, sleepRejectsTimesOutOfRange)
{
    EXPECT_TRUE(threadTestIsRejected(-1, 0));
    EXPECT_TRUE(threadTestIsRejected(0, -1));
    EXPECT_TRUE(threadTestIsRejected(0, 1000000L));
}

#ifndef VITRAL_WITHOUT_PTHREADS
// A stack that does not fit in the address space, of 32 or 64 bits
static const long long THREAD_TEST_HUGE_STACK = VSDK_LL(3) << (sizeof(void *) > 4 ? 48 : 30);

TEST(ThreadTest, startFailsWhenTheSystemHasNoRoomForTheThread)
{
    // 1. Arrange
    ThreadTestStackUser user;
    Thread thread(NULL, &user, "huge", THREAD_TEST_HUGE_STACK);
    BOOLEAN failed = FALSE;

    // Action
    try {
        thread.start();
    }
    // As in Java, a handler of `Error` gets it
    catch ( const Error & ) {
        failed = TRUE;
    }
    thread.join();

    // Assert
    EXPECT_TRUE(failed);
    EXPECT_EQ(0, user.getSum());
}

/**
The last of its three threads does not start.
*/
class ThreadTestLastIsHuge : public ThreadFactory {
  private:
    int made;

  public:
    ThreadTestLastIsHuge(): made(0) {}

    int
    getMade() const
    {
        return made;
    }

    virtual Thread *
    newThread(Runnable *task)
    {
        made++;
        return new Thread(NULL, task, "pool", made == 3 ? THREAD_TEST_HUGE_STACK : 0);
    }
};

TEST(ThreadTest, poolEndsItsThreadsWhenOneDoesNotStart)
{
    // 1. Arrange
    ThreadTestLastIsHuge factory;
    BOOLEAN failed = FALSE;

    // Action
    try {
        delete Executors::newFixedThreadPool(3, &factory);
    }
    catch ( const OutOfMemoryError & ) {
        failed = TRUE;
    }

    // Assert
    EXPECT_TRUE(failed);
    EXPECT_EQ(3, factory.getMade());
}
#endif
#endif

VITRAL_TEST_MAIN()
