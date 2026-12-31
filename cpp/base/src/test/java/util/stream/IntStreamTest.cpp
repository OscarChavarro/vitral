// The expected values are those of JDK 17

#include <gtest/gtest.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/atomic/AtomicInteger.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "java/util/stream/IntStream.h"

namespace {

/** An action written as a class, the way of the ports without lambdas */
class AddingAction : public java::IntConsumer {
  private:
    java::AtomicLong &sum;

  public:
    explicit AddingAction(java::AtomicLong &inSum) : java::IntConsumer(), sum(inSum) {}

    void
    accept(int value) const override
    {
        sum.addAndGet(value);
    }
};

/** Runs a parallel loop and says whether each index was seen exactly once */
bool
isEachIndexSeenOnce(int start, int end)
{
    const int size = end - start;
    java::AtomicInteger *seen = new java::AtomicInteger[size];
    java::IntStream::range(start, end).parallel().forEach([&](int i) { seen[i - start].incrementAndGet(); });
    bool once = true;
    for ( int i = 0; i < size; i++ ) {
        once = once && seen[i].get() == 1;
    }
    delete[] seen;
    return once;
}

} // namespace

TEST(IntStreamTest, given_sequentialRange_when_forEach_then_theNumbersComeInOrder)
{
    // 1. Arrange
    java::ArrayList<int> numbers;

    // Action
    java::IntStream::range(-2, 3).forEach([&](int i) { numbers.add(i); });

    // Assert
    ASSERT_EQ(5, numbers.size());
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_EQ(i - 2, numbers.get(i));
    }
}

TEST(IntStreamTest, given_emptyOrInvertedRange_when_forEach_then_nothingIsCalled)
{
    // 1. Arrange
    java::AtomicInteger calls(0);

    // Action
    java::IntStream::range(4, 4).parallel().forEach([&](int) { calls.incrementAndGet(); });
    java::IntStream::range(4, -4).parallel().forEach([&](int) { calls.incrementAndGet(); });
    java::IntStream::range(4, -4).forEach([&](int) { calls.incrementAndGet(); });

    // Assert
    EXPECT_EQ(0, calls.get());
}

TEST(IntStreamTest, given_rangesOfManySizes_when_parallelForEach_then_eachNumberIsSeenOnce)
{
    // Action and assert
    EXPECT_TRUE(isEachIndexSeenOnce(0, 1));
    EXPECT_TRUE(isEachIndexSeenOnce(0, 2));
    EXPECT_TRUE(isEachIndexSeenOnce(-50, 50));
    EXPECT_TRUE(isEachIndexSeenOnce(7, 1031));
    EXPECT_TRUE(isEachIndexSeenOnce(0, 1000003));
    EXPECT_TRUE(isEachIndexSeenOnce(2147483647 - 1000, 2147483647));
}

TEST(IntStreamTest, given_manyShortLoops_when_parallelForEach_then_noneIsLost)
{
    // 1. Arrange
    java::AtomicLong sum(0);

    // Action
    for ( int loop = 0; loop < 5000; loop++ ) {
        java::IntStream::range(0, 5).parallel().forEach([&](int i) { sum.addAndGet(i); });
    }

    // Assert
    EXPECT_EQ(50000, sum.get());
}

TEST(IntStreamTest, given_loopsInsideLoops_when_parallelForEach_then_theyAllEnd)
{
    // 1. Arrange
    java::AtomicLong calls(0);

    // Action
    java::IntStream::range(0, 100).parallel().forEach([&](int) {
        java::IntStream::range(0, 20).parallel().forEach([&](int) {
            java::IntStream::range(0, 10).parallel().forEach([&](int) { calls.incrementAndGet(); });
        });
    });

    // Assert
    EXPECT_EQ(20000, calls.get());
}

TEST(IntStreamTest, given_severalThreads_when_eachOneRunsLoops_then_eachOneGetsItsResult)
{
    // 1. Arrange
    const int numberOfThreads = 8;
    java::AtomicLong sums[numberOfThreads];
    java::ArrayList<java::Runnable *> tasks;
    java::ArrayList<java::Thread *> threads;

    // Action
    for ( int t = 0; t < numberOfThreads; t++ ) {
        tasks.add(new java::Runnable([&sums, t]() {
            for ( int loop = 0; loop < 200; loop++ ) {
                java::IntStream::range(0, 100).parallel().forEach([&sums, t](int i) { sums[t].addAndGet(i); });
            }
        }));
        threads.add(new java::Thread(tasks.get(t)));
        threads.get(t)->start();
    }
    for ( int t = 0; t < numberOfThreads; t++ ) {
        threads.get(t)->join();
        delete threads.get(t);
        delete tasks.get(t);
    }

    // Assert
    for ( int t = 0; t < numberOfThreads; t++ ) {
        EXPECT_EQ(200 * 4950, sums[t].get());
    }
}

TEST(IntStreamTest, given_failingAction_when_parallelForEach_then_theCallerGetsItsExceptionAfterTheOtherCalls)
{
    // 1. Arrange
    java::AtomicInteger running(0);
    int failures = 0;

    // Action
    for ( int loop = 0; loop < 50; loop++ ) {
        try {
            java::IntStream::range(0, 500).parallel().forEach([&](int i) {
                running.incrementAndGet();
                if ( i % 100 == 37 ) {
                    running.decrementAndGet();
                    throw java::IllegalArgumentException("wrong number");
                }
                running.decrementAndGet();
            });
        }
        catch ( const java::IllegalArgumentException &e ) {
            // Assert: with its own type, and no call goes on
            EXPECT_STREQ("wrong number", e.getMessage().c_str());
            EXPECT_EQ(0, running.get());
            failures++;
        }
    }

    // Assert
    EXPECT_EQ(50, failures);
    EXPECT_TRUE(isEachIndexSeenOnce(0, 500));
}

TEST(IntStreamTest, given_actionWrittenAsAClass_when_forEach_then_itsMethodIsCalled)
{
    // 1. Arrange
    java::AtomicLong sum(0);
    const AddingAction action(sum);

    // Action
    java::IntStream::range(0, 101).parallel().forEach(action);
    java::IntStream::range(0, 101).forEach(action);

    // Assert
    EXPECT_EQ(2 * 5050, sum.get());
}

TEST(IntStreamTest, given_stream_when_itsModeChanges_then_theLastOneStays)
{
    // 1. Arrange
    java::IntStream stream = java::IntStream::range(0, 3);

    // Assert
    EXPECT_FALSE(stream.isParallel());
    EXPECT_TRUE(stream.parallel().isParallel());
    EXPECT_FALSE(stream.parallel().sequential().isParallel());
}

TEST(IntStreamTest, given_usedStream_when_forEachAgain_then_isRejected)
{
    // 1. Arrange
    java::IntStream stream = java::IntStream::range(0, 3);
    java::AtomicInteger calls(0);
    const java::IntConsumer action = [&](int) { calls.incrementAndGet(); };

    // Action
    stream.forEach(action);

    // Assert
    EXPECT_THROW(stream.forEach(action), java::IllegalStateException);
    EXPECT_EQ(3, calls.get());
}
