#include <sys/time.h>
#include <csignal>
#include <gtest/gtest.h>
#include "java/lang/Error.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/OutOfMemoryError.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "java/lang/System.h"
#include "java/util/concurrent/Executors.h"
#include "java/util/concurrent/ThreadFactory.h"
#include "java/util/concurrent/atomic/AtomicLong.h"

namespace {

class Counter : public java::Runnable {
public:
    java::AtomicLong runs;
    void run() override { runs.incrementAndGet(); }
};

}

TEST(ThreadTest, ThreadRunsItsTarget)
{
    // 1. Arrange
    Counter counter;
    java::Thread thread(&counter);

    thread.setName("counter");

    // Action
    thread.start();
    thread.join();

    // Assert
    EXPECT_EQ(1, counter.runs.get());
    EXPECT_STREQ("counter", thread.getName().c_str());
}

TEST(ThreadTest, ThreadMayDestroyItsOwnObject)
{
    // 1. Arrange
    struct SelfDeleting : public java::Runnable {
        java::Thread *thread = nullptr;
        java::AtomicLong *done = nullptr;
        void run() override
        {
            delete thread;
            done->set(1);
            delete this;
        }
    };
    java::AtomicLong done;
    SelfDeleting *task = new SelfDeleting();
    task->done = &done;
    task->thread = new java::Thread(task);
    java::Thread *thread = task->thread;

    // Action
    thread->start();
    for ( int i = 0; i < 200 && done.get() == 0; i++ ) {
        java::Thread::sleep(5);
    }

    // Assert
    EXPECT_EQ(1, done.get());
}

TEST(ThreadTest, ThreadHasTheStackThatWasAsked)
{
    // 1. Arrange
    struct StackUser : public java::Runnable {
        java::AtomicLong sum;
        void run() override
        {
            // The default stack of the system has 8 MB
            volatile unsigned char room[24 * 1024 * 1024];
            for ( size_t i = 0; i < sizeof(room); i += 4096 ) {
                room[i] = 1;
                sum.set(sum.get() + room[i]);
            }
        }
    };
    StackUser user;
    java::Thread thread(nullptr, &user, "stack", 32 * 1024 * 1024);

    // Action
    thread.start();
    thread.join();

    // Assert
    EXPECT_EQ(24 * 256, user.sum.get());
    EXPECT_STREQ("stack", thread.getName().c_str());
}

TEST(ThreadTest, SleepWaitsAtLeastTheGivenTime)
{
    // 1. Arrange
    const long long wall = java::System::currentTimeMillis();
    const long long start = java::System::nanoTime();

    // Action
    java::Thread::sleep(5);
    java::Thread::sleep(0);
    java::Thread::sleep(-1);
    const long long elapsed = java::System::nanoTime() - start;

    // Assert
    EXPECT_GE(elapsed, 5000000LL);
    // After the year 2020
    EXPECT_GT(wall, 1577836800000LL);
}

TEST(ThreadTest, SleepWaitsLessThanAMillisecond)
{
    // 1. Arrange
    const long long start = java::System::nanoTime();

    // Action
    java::Thread::sleep(0, 200000);
    const long long elapsed = java::System::nanoTime() - start;

    // Assert: only the lower bound does not depend on the load of the machine
    EXPECT_GE(elapsed, 200000);
}

TEST(ThreadTest, SleepRejectsTimesOutOfRange)
{
    EXPECT_THROW(java::Thread::sleep(-1, 0), java::IllegalArgumentException);
    EXPECT_THROW(java::Thread::sleep(0, -1), java::IllegalArgumentException);
    EXPECT_THROW(java::Thread::sleep(0, 1000000), java::IllegalArgumentException);
}

TEST(ThreadTest, StartFailsWhenTheSystemHasNoRoomForTheThread)
{
    // 1. Arrange: a stack that does not fit in the address space
    Counter counter;
    java::Thread thread(nullptr, &counter, "huge", 1LL << 50);

    // Action
    // As in Java, a handler of `Error` gets it
    EXPECT_THROW(thread.start(), java::Error);
    thread.join();

    // Assert
    EXPECT_EQ(0, counter.runs.get());
}

TEST(ThreadTest, PoolEndsItsThreadsWhenOneDoesNotStart)
{
    // 1. Arrange
    struct LastIsHuge : public java::ThreadFactory {
        int made = 0;
        java::Thread *newThread(java::Runnable *task) override
        {
            made++;
            return new java::Thread(nullptr, task, "pool", made == 3 ? 1LL << 50 : 0);
        }
    };
    LastIsHuge factory;

    // Action and assert
    EXPECT_THROW(java::Executors::newFixedThreadPool(3, &factory), java::OutOfMemoryError);
    EXPECT_EQ(3, factory.made);
}

extern "C" void
ignoreSignal(int)
{
}

TEST(ThreadTest, SleepGoesOnAfterASignal)
{
    // 1. Arrange: a signal in the middle of the wait
    struct sigaction action = {};
    struct sigaction former = {};
    action.sa_handler = ignoreSignal;
    ASSERT_EQ(0, sigaction(SIGALRM, &action, &former));
    struct itimerval timer = {};
    timer.it_value.tv_usec = 5000;
    const long long start = java::System::nanoTime();
    ASSERT_EQ(0, setitimer(ITIMER_REAL, &timer, nullptr));

    // Action
    java::Thread::sleep(30);
    const long long elapsed = java::System::nanoTime() - start;
    sigaction(SIGALRM, &former, nullptr);

    // Assert
    EXPECT_GE(elapsed, 30000000LL);
}

TEST(ThreadTest, ExitEndsTheProgramWithItsStatus)
{
    EXPECT_EXIT(java::System::exit(3), ::testing::ExitedWithCode(3), "");
}
