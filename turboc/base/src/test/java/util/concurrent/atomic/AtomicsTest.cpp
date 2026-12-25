#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Thread.h"
#include "java/util/concurrent/atomic/AtomicBoolean.h"
#include "java/util/concurrent/atomic/AtomicInteger.h"
#include "java/util/concurrent/atomic/AtomicReference.h"

/** Adds one many times. */
class AtomicCounterTask : public Runnable {
  private:
    /// BORROW: number of the test; never deleted here.
    AtomicInteger *numberRef;

  public:
    /// BORROW: `inNumberRef`: number of the test; never deleted here.
    AtomicCounterTask(AtomicInteger *inNumberRef): numberRef(inNumberRef) {}
    virtual void run()
    {
        for ( int i = 0; i < 20000; i++ ) {
            numberRef->incrementAndGet();
        }
    }
};

TEST(AtomicIntegerTest, ReturnsTheValueBeforeOrAfterAsTheNameSays)
{
    AtomicInteger number(5);
    EXPECT_EQ(5, number.getAndIncrement());
    EXPECT_EQ(7, number.incrementAndGet());
    EXPECT_EQ(7, number.getAndDecrement());
    EXPECT_EQ(5, number.decrementAndGet());
    EXPECT_EQ(5, number.getAndAdd(10));
    EXPECT_EQ(10, number.addAndGet(-5));
    EXPECT_EQ(10, number.getAndSet(1));
    EXPECT_EQ(1, number.get());
}

TEST(AtomicIntegerTest, ChangesOnlyTheExpectedValueAndWraps)
{
    AtomicInteger number(5);
    EXPECT_FALSE(number.compareAndSet(4, 9));
    EXPECT_EQ(5, number.compareAndExchange(4, 9));
    EXPECT_EQ(5, number.compareAndExchange(5, 9));
    EXPECT_TRUE(number.compareAndSet(9, 2147483647L));
    EXPECT_EQ(-2147483647L - 1L, number.incrementAndGet());
}

TEST(AtomicIntegerTest, CountsWithSeveralThreads)
{
    AtomicInteger number;
    AtomicCounterTask task(&number);
    Thread first(&task);
    Thread second(&task);
    first.start();
    second.start();
    first.join();
    second.join();
#ifndef VITRAL_WITHOUT_PTHREADS
    EXPECT_EQ(40000L, number.get());
#endif
}

TEST(AtomicBooleanTest, StartsFalseAndExchanges)
{
    AtomicBoolean flag;
    EXPECT_FALSE(flag.get());
    EXPECT_FALSE(flag.getAndSet(TRUE));
    EXPECT_TRUE(flag.getAndSet(TRUE));
    EXPECT_FALSE(flag.compareAndSet(FALSE, TRUE));
    EXPECT_TRUE(flag.compareAndSet(TRUE, FALSE));
    EXPECT_FALSE(flag.get());
}

TEST(AtomicReferenceTest, StartsNullAndComparesIdentity)
{
    int one = 1;
    int other = 1;
    AtomicReference<int> reference;
    EXPECT_TRUE(reference.get() == NULL);
    EXPECT_TRUE(reference.compareAndSet(NULL, &one));
    EXPECT_FALSE(reference.compareAndSet(&other, NULL));
    EXPECT_TRUE(reference.getAndSet(&other) == &one);
    EXPECT_TRUE(reference.get() == &other);
}

VITRAL_TEST_MAIN()
