#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Thread.h"
#include "java/util/concurrent/atomic/AtomicBoolean.h"
#include "java/util/concurrent/atomic/AtomicInteger.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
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

TEST(AtomicLongTest, ReadsWhatIsWrittenWithEachModeOfAccess)
{
    const long long big = 2147483647L;
    AtomicLong number(5);
    EXPECT_EQ(number.getPlain(), 5);
    number.setPlain(big);
    EXPECT_EQ(number.getPlain(), big);
    number.setOpaque(-2);
    EXPECT_EQ(number.getOpaque(), -2);
    number.setRelease(7);
    EXPECT_EQ(number.getAcquire(), 7);
    EXPECT_EQ(number.get(), 7);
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

TEST(AtomicIntegerTest, ReadsWhatIsWrittenWithEachModeOfAccess)
{
    AtomicInteger number;
    number.setPlain(-2L);
    EXPECT_TRUE(number.getPlain() == -2L);
    number.setOpaque(2147483647L);
    EXPECT_TRUE(number.getOpaque() == 2147483647L);
    number.setRelease(-2L);
    EXPECT_TRUE(number.getAcquire() == -2L);
    number.lazySet(2147483647L);
    EXPECT_TRUE(number.get() == 2147483647L);
}

TEST(AtomicIntegerTest, ChangesOnlyTheExpectedValueWithEachModeOfAccess)
{
    AtomicInteger number;
    number.set(-2L);
    EXPECT_FALSE(number.weakCompareAndSetPlain(2147483647L, 2147483647L));
    EXPECT_TRUE(number.weakCompareAndSetPlain(-2L, 2147483647L));
    EXPECT_TRUE(number.get() == 2147483647L);
    EXPECT_FALSE(number.weakCompareAndSetVolatile(-2L, -2L));
    EXPECT_TRUE(number.weakCompareAndSetVolatile(2147483647L, -2L));
    EXPECT_TRUE(number.get() == -2L);
    EXPECT_FALSE(number.weakCompareAndSetAcquire(2147483647L, 2147483647L));
    EXPECT_TRUE(number.weakCompareAndSetAcquire(-2L, 2147483647L));
    EXPECT_TRUE(number.get() == 2147483647L);
    EXPECT_FALSE(number.weakCompareAndSetRelease(-2L, -2L));
    EXPECT_TRUE(number.weakCompareAndSetRelease(2147483647L, -2L));
    EXPECT_TRUE(number.get() == -2L);
    EXPECT_TRUE(number.compareAndExchangeAcquire(2147483647L, 2147483647L) == -2L);
    EXPECT_TRUE(number.compareAndExchangeAcquire(-2L, 2147483647L) == -2L);
    EXPECT_TRUE(number.get() == 2147483647L);
    EXPECT_TRUE(number.compareAndExchangeRelease(-2L, -2L) == 2147483647L);
    EXPECT_TRUE(number.compareAndExchangeRelease(2147483647L, -2L) == 2147483647L);
    EXPECT_TRUE(number.get() == -2L);
}

TEST(AtomicBooleanTest, ReadsWhatIsWrittenWithEachModeOfAccess)
{
    AtomicBoolean flag;
    flag.setPlain(TRUE);
    EXPECT_TRUE(flag.getPlain() == TRUE);
    flag.setOpaque(FALSE);
    EXPECT_TRUE(flag.getOpaque() == FALSE);
    flag.setRelease(TRUE);
    EXPECT_TRUE(flag.getAcquire() == TRUE);
    flag.lazySet(FALSE);
    EXPECT_TRUE(flag.get() == FALSE);
}

TEST(AtomicBooleanTest, ChangesOnlyTheExpectedValueWithEachModeOfAccess)
{
    AtomicBoolean flag;
    flag.set(TRUE);
    EXPECT_FALSE(flag.weakCompareAndSetPlain(FALSE, FALSE));
    EXPECT_TRUE(flag.weakCompareAndSetPlain(TRUE, FALSE));
    EXPECT_TRUE(flag.get() == FALSE);
    EXPECT_FALSE(flag.weakCompareAndSetVolatile(TRUE, TRUE));
    EXPECT_TRUE(flag.weakCompareAndSetVolatile(FALSE, TRUE));
    EXPECT_TRUE(flag.get() == TRUE);
    EXPECT_FALSE(flag.weakCompareAndSetAcquire(FALSE, FALSE));
    EXPECT_TRUE(flag.weakCompareAndSetAcquire(TRUE, FALSE));
    EXPECT_TRUE(flag.get() == FALSE);
    EXPECT_FALSE(flag.weakCompareAndSetRelease(TRUE, TRUE));
    EXPECT_TRUE(flag.weakCompareAndSetRelease(FALSE, TRUE));
    EXPECT_TRUE(flag.get() == TRUE);
    EXPECT_TRUE(flag.compareAndExchangeAcquire(FALSE, FALSE) == TRUE);
    EXPECT_TRUE(flag.compareAndExchangeAcquire(TRUE, FALSE) == TRUE);
    EXPECT_TRUE(flag.get() == FALSE);
    EXPECT_TRUE(flag.compareAndExchangeRelease(TRUE, TRUE) == FALSE);
    EXPECT_TRUE(flag.compareAndExchangeRelease(FALSE, TRUE) == FALSE);
    EXPECT_TRUE(flag.get() == TRUE);
}

TEST(AtomicReferenceTest, ReadsWhatIsWrittenWithEachModeOfAccess)
{
    int one = 1;
    int other = 1;
    AtomicReference<int> reference;
    reference.setPlain(&one);
    EXPECT_TRUE(reference.getPlain() == &one);
    reference.setOpaque(&other);
    EXPECT_TRUE(reference.getOpaque() == &other);
    reference.setRelease(&one);
    EXPECT_TRUE(reference.getAcquire() == &one);
    reference.lazySet(&other);
    EXPECT_TRUE(reference.get() == &other);
}

TEST(AtomicReferenceTest, ChangesOnlyTheExpectedValueWithEachModeOfAccess)
{
    int one = 1;
    int other = 1;
    AtomicReference<int> reference;
    reference.set(&one);
    EXPECT_FALSE(reference.weakCompareAndSetPlain(&other, &other));
    EXPECT_TRUE(reference.weakCompareAndSetPlain(&one, &other));
    EXPECT_TRUE(reference.get() == &other);
    EXPECT_FALSE(reference.weakCompareAndSetVolatile(&one, &one));
    EXPECT_TRUE(reference.weakCompareAndSetVolatile(&other, &one));
    EXPECT_TRUE(reference.get() == &one);
    EXPECT_FALSE(reference.weakCompareAndSetAcquire(&other, &other));
    EXPECT_TRUE(reference.weakCompareAndSetAcquire(&one, &other));
    EXPECT_TRUE(reference.get() == &other);
    EXPECT_FALSE(reference.weakCompareAndSetRelease(&one, &one));
    EXPECT_TRUE(reference.weakCompareAndSetRelease(&other, &one));
    EXPECT_TRUE(reference.get() == &one);
    EXPECT_TRUE(reference.compareAndExchangeAcquire(&other, &other) == &one);
    EXPECT_TRUE(reference.compareAndExchangeAcquire(&one, &other) == &one);
    EXPECT_TRUE(reference.get() == &other);
    EXPECT_TRUE(reference.compareAndExchangeRelease(&one, &one) == &other);
    EXPECT_TRUE(reference.compareAndExchangeRelease(&other, &one) == &other);
    EXPECT_TRUE(reference.get() == &one);
}

VITRAL_TEST_MAIN()
