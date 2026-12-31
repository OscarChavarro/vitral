#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/IllegalStateException.h"
#include "java/lang/RuntimeException.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/atomic/AtomicInteger.h"
#include "java/util/stream/IntStream.h"

/** Keeps the numbers in the order in which they come: for the sequential loops */
class IntStreamTestRecorder : public IntConsumer {
  private:
    ArrayList<long> numbers;

  public:
    const ArrayList<long> &getNumbers() const { return numbers; }

    virtual void accept(long value) { numbers.add(value); }
};

/** Counts the calls of each number of a range */
class IntStreamTestCounter : public IntConsumer {
  private:
    const long start;
    const long size;
    AtomicInteger *seen;

    IntStreamTestCounter(const IntStreamTestCounter &other);
    IntStreamTestCounter &operator=(const IntStreamTestCounter &other);

  public:
    IntStreamTestCounter(long inStart, long inEnd) :
        start(inStart), size(inEnd - inStart), seen(new AtomicInteger[(int)(inEnd - inStart)]) {}

    virtual ~IntStreamTestCounter() { delete[] seen; }

    virtual void accept(long value) { seen[(int)(value - start)].incrementAndGet(); }

    BOOLEAN isEachOneSeen(long times) const
    {
        for ( long i = 0; i < size; i++ ) {
            if ( seen[(int)i].get() != times ) {
                return FALSE;
            }
        }
        return TRUE;
    }
};

/** Runs a loop for each number */
class IntStreamTestNested : public IntConsumer {
  private:
    /// BORROW: action of the inner loops, owned by the test
    IntConsumer *innerRef;
    const long innerSize;

  public:
    IntStreamTestNested(IntConsumer *inInnerRef, long inInnerSize) : innerRef(inInnerRef), innerSize(inInnerSize) {}

    virtual void accept(long) { IntStream::range(0, innerSize).parallel().forEach(*innerRef); }
};

class IntStreamTestFailing : public IntConsumer {
  public:
    virtual void accept(long value)
    {
        if ( value % 100 == 37 ) {
            throw IllegalStateException("wrong number");
        }
    }
};

static BOOLEAN
isEachNumberSeenOnce(long start, long end)
{
    IntStreamTestCounter counter(start, end);
    IntStream::range(start, end).parallel().forEach(counter);
    return counter.isEachOneSeen(1);
}

TEST(IntStreamTest, aSequentialLoopGoesInOrder)
{
    // 1. Arrange
    IntStreamTestRecorder recorder;

    // Action
    IntStream::range(-2, 3).forEach(recorder);
    IntStream::range(4, 4).forEach(recorder);
    IntStream::range(4, -4).parallel().forEach(recorder);

    // Assert
    ASSERT_EQ(5, recorder.getNumbers().size());
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_EQ(i - 2, recorder.getNumbers().get(i));
    }
}

TEST(IntStreamTest, aParallelLoopSeesEachNumberOnce)
{
    // Action and assert
    EXPECT_TRUE(isEachNumberSeenOnce(0, 1));
    EXPECT_TRUE(isEachNumberSeenOnce(0, 2));
    EXPECT_TRUE(isEachNumberSeenOnce(-50, 50));
    EXPECT_TRUE(isEachNumberSeenOnce(7, 1031));
}

TEST(IntStreamTest, theLoopsInsideLoopsEnd)
{
    // 1. Arrange
    IntStreamTestCounter counter(0, 10);
    IntStreamTestNested middle(&counter, 10);
    IntStreamTestNested outer(&middle, 20);

    // Action
    IntStream::range(0, 30).parallel().forEach(outer);

    // Assert
    EXPECT_TRUE(counter.isEachOneSeen(600));
}

TEST(IntStreamTest, theFailureOfAnActionReachesTheCaller)
{
    // 1. Arrange
    IntStreamTestFailing action;
    String message;
    int failures = 0;

    // Action
    for ( int loop = 0; loop < 20; loop++ ) {
        try {
            IntStream::range(0, 500).parallel().forEach(action);
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const RuntimeException &e ) {
            message = e.getMessage();
            failures++;
        }
#endif
    }

    // Assert
    EXPECT_EQ(20, failures);
    EXPECT_STREQ("wrong number", message.c_str());
    EXPECT_TRUE(isEachNumberSeenOnce(0, 500));
}

TEST(IntStreamTest, aStreamKeepsItsLastModeAndIsUsedOnce)
{
    // 1. Arrange
    IntStreamTestRecorder recorder;
    IntStream stream = IntStream::range(0, 3);

    // Assert
    EXPECT_FALSE(stream.isParallel());
    EXPECT_TRUE(stream.parallel().isParallel());
    EXPECT_FALSE(stream.parallel().sequential().isParallel());

    // Action
    stream.forEach(recorder);

    // Assert
    EXPECT_THROW(stream.forEach(recorder), IllegalStateException);
    EXPECT_EQ(3, recorder.getNumbers().size());
}

VITRAL_TEST_MAIN()
