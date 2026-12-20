#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Throwable.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/Executors.h"
#include "java/util/concurrent/FutureTask.h"

/**
Gives the double of a number; a negative one is an error, which is not an
`Exception`, as `java.lang.Error`.
*/
class ExecutorsTestTask : public Callable<int> {
  private:
    const int number;

  public:
    explicit ExecutorsTestTask(int inNumber) : number(inNumber) {}

    virtual int call()
    {
        if ( number < 0 ) {
            throw Throwable("negative number");
        }
        return 2 * number;
    }
};

class ExecutorsTestThreadFactory : public ThreadFactory {
  private:
    int count;

  public:
    ExecutorsTestThreadFactory() : count(0) {}

    int getCount() const { return count; }

    virtual Thread *newThread(Runnable *task)
    {
        count++;
        return new Thread(NULL, task, "test", 1024 * 1024);
    }
};

TEST(ExecutorsTest, everyTaskGivesItsResult)
{
    // 1. Arrange
    ExecutorService *executor = Executors::newFixedThreadPool(4);
    ArrayList<Future<int> > futures;

    // Action
    for ( int i = 0; i < 100; i++ ) {
        futures.add(FutureTask<int>::submit(executor, new ExecutorsTestTask(i)));
    }

    // Assert
    for ( int j = 0; j < 100; j++ ) {
        EXPECT_EQ(2 * j, futures.get(j).get());
    }

    delete executor;
}

TEST(ExecutorsTest, theFailureOfATaskIsThrownByItsFuture)
{
    // 1. Arrange
    ExecutorService *executor = Executors::newFixedThreadPool(2);
    String message;

    // Action
    Future<int> failed = FutureTask<int>::submit(executor, new ExecutorsTestTask(-1));
    Future<int> next = FutureTask<int>::submit(executor, new ExecutorsTestTask(3));
    try {
        failed.get();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const ExecutionException &e ) {
        message = e.getMessage();
    }
#endif

    // Assert
    EXPECT_STREQ("negative number", message.c_str());
    EXPECT_EQ(6, next.get());

    delete executor;
}

TEST(ExecutorsTest, theFactoryMakesTheThreads)
{
    // 1. Arrange
    ExecutorsTestThreadFactory factory;

    // Action
    ExecutorService *executor = Executors::newFixedThreadPool(3, &factory);
    const int result = FutureTask<int>::submit(executor, new ExecutorsTestTask(21)).get();

    // Assert
#ifdef VITRAL_WITH_POSIX_THREADS
    EXPECT_EQ(3, factory.getCount());
#endif
    EXPECT_EQ(42, result);

    // Action
    executor->shutdownNow();

    // Assert
    EXPECT_THROW(FutureTask<int>::submit(executor, new ExecutorsTestTask(1)).get(), ExecutionException);

    delete executor;
}

VITRAL_TEST_MAIN()
