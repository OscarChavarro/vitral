#include <memory>
#include <gtest/gtest.h>
#include "java/lang/Throwable.h"
#include "java/util/ArrayList.txx"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/concurrent/ConcurrentLinkedQueue.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "java/util/concurrent/Executors.h"

/**
Gives the double of a number; a negative one is an error, which is not an
`Exception`, as `java.lang.Error`.
*/
class ExecutorsTestTask : public java::Callable<int> {
  private:
    const int number;

  public:
    explicit ExecutorsTestTask(int inNumber) : number(inNumber) {}

    virtual int call()
    {
        if ( number < 0 ) {
            throw java::Throwable("negative number");
        }
        return 2 * number;
    }
};

class ExecutorsTestThreadFactory : public java::ThreadFactory {
  private:
    int count;

  public:
    ExecutorsTestThreadFactory() : count(0) {}

    int getCount() const { return count; }

    virtual java::Thread *newThread(java::Runnable *task)
    {
        count++;
        return new java::Thread(nullptr, task, "test", 1024 * 1024);
    }
};

TEST(ExecutorsTest, EveryTaskGivesItsResult)
{
    // 1. Arrange
    java::ExecutorService *executor = java::Executors::newFixedThreadPool(4);
    java::ArrayList<java::Future<int> > futures;

    // Action
    for ( int i = 0; i < 100; i++ ) {
        futures.add(executor->submit(new ExecutorsTestTask(i)));
    }

    // Assert
    for ( int j = 0; j < 100; j++ ) {
        EXPECT_EQ(2 * j, futures.get(j).get());
    }

    delete executor;
}

TEST(ExecutorsTest, TheFailureOfATaskIsThrownByItsFuture)
{
    // 1. Arrange
    java::ExecutorService *executor = java::Executors::newFixedThreadPool(2);
    java::String message;

    // Action
    java::Future<int> failed = executor->submit(new ExecutorsTestTask(-1));
    java::Future<int> next = executor->submit(new ExecutorsTestTask(3));
    try {
        failed.get();
    }
    catch ( const java::ExecutionException &e ) {
        message = e.getMessage();
    }

    // Assert
    EXPECT_STREQ("negative number", message.c_str());
    EXPECT_EQ(6, next.get());

    delete executor;
}

TEST(ExecutorsTest, TheFactoryMakesTheThreads)
{
    // 1. Arrange
    ExecutorsTestThreadFactory factory;

    // Action
    java::ExecutorService *executor = java::Executors::newFixedThreadPool(3, &factory);
    const int result = executor->submit(new ExecutorsTestTask(21)).get();

    // Assert
#ifdef VITRAL_WITH_POSIX_THREADS
    EXPECT_EQ(3, factory.getCount());
#endif
    EXPECT_EQ(42, result);

    // Action
    executor->shutdownNow();

    // Assert
    EXPECT_THROW(executor->submit(new ExecutorsTestTask(1)).get(), java::ExecutionException);

    delete executor;
}

namespace {

/// Throws something that is not an exception of Java
class ForeignFailure : public java::Callable<int> {
  public:
    int call() override { throw 5; }
};

/// Tells that it has started, and waits until it can end
class WaitingTask : public java::Callable<int> {
  private:
    java::AtomicLong *started;
    java::AtomicLong *canEnd;

  public:
    WaitingTask(java::AtomicLong *inStarted, java::AtomicLong *inCanEnd) : started(inStarted), canEnd(inCanEnd) {}

    int call() override
    {
        started->set(1);
        while ( canEnd->get() == 0 ) {
            java::Thread::sleep(1);
        }
        return 7;
    }
};

}

TEST(ExecutorsTest, AnyFailureEndsTheFuture)
{
    // 1. Arrange
    const std::unique_ptr<java::ExecutorService> executor(java::Executors::newFixedThreadPool(1));

    // Action
    java::Future<int> future = executor->submit<int>(new ForeignFailure());

    // Assert
    EXPECT_THROW(future.get(), java::ExecutionException);
    EXPECT_TRUE(future.isDone());
}

TEST(ExecutorsTest, ShutdownNowCancelsTheWaitingTasks)
{
    // 1. Arrange
    java::AtomicLong started(0);
    java::AtomicLong canEnd(0);
    std::unique_ptr<java::ExecutorService> executor(java::Executors::newFixedThreadPool(1));
    java::Future<int> running = executor->submit<int>(new WaitingTask(&started, &canEnd));
    while ( started.get() == 0 ) {
        java::Thread::sleep(1);
    }
    java::Future<int> waiting = executor->submit<int>(new WaitingTask(&started, &canEnd));
    java::Runnable release = [&]() {
        java::Thread::sleep(5);
        canEnd.set(1);
    };
    java::Thread releaser(&release);
    releaser.start();

    // Action
    executor->shutdownNow();
    releaser.join();

    // Assert
    EXPECT_EQ(7, running.get());
    EXPECT_THROW(waiting.get(), java::ExecutionException);
    // An executor that has ended does not take more tasks
    EXPECT_THROW(executor->submit<int>(new ForeignFailure()).get(), java::ExecutionException);
}

TEST(ExecutorsTest, AtomicLongGivesThePreviousValue)
{
    // 1. Arrange
    java::AtomicLong value(5);

    // Action / Assert
    EXPECT_EQ(5, value.getAndIncrement());
    EXPECT_EQ(6, value.getAndAdd(4));
    EXPECT_EQ(10, value.getAndSet(-1));
    EXPECT_EQ(-1, value.get());
}

TEST(ConcurrentLinkedQueueTest, given_elements_when_polling_then_theFirstOnesAndFalseAtTheEnd)
{
    // Arrange
    java::ArrayList<int> initial;
    initial.add(4);
    initial.add(5);
    java::ConcurrentLinkedQueue<int> queue(initial);
    java::ConcurrentLinkedQueue<int> other;
    int element = 0;

    // Action, Assert
    EXPECT_TRUE(other.isEmpty());
    EXPECT_TRUE(queue.add(6));
    EXPECT_FALSE(queue.isEmpty());
    EXPECT_FALSE(queue.poll(nullptr));
    for ( int i = 4; i <= 6; i++ ) {
        EXPECT_TRUE(queue.poll(&element));
        EXPECT_EQ(i, element);
    }
    EXPECT_FALSE(queue.poll(&element));
    EXPECT_EQ(6, element);
    EXPECT_TRUE(queue.isEmpty());
}
