#include <gtest/gtest.h>

#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/concurrent/atomic/AtomicBoolean.h"
#include "java/util/concurrent/atomic/AtomicInteger.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "java/util/concurrent/atomic/AtomicReference.h"

TEST(AtomicIntegerTest, ReturnsTheValueBeforeOrAfterAsTheNameSays)
{
    java::AtomicInteger number(5);
    EXPECT_EQ(number.getAndIncrement(), 5);
    EXPECT_EQ(number.incrementAndGet(), 7);
    EXPECT_EQ(number.getAndDecrement(), 7);
    EXPECT_EQ(number.decrementAndGet(), 5);
    EXPECT_EQ(number.getAndAdd(10), 5);
    EXPECT_EQ(number.addAndGet(-5), 10);
    EXPECT_EQ(number.getAndSet(1), 10);
    EXPECT_EQ(number.get(), 1);
    EXPECT_EQ(java::AtomicInteger().get(), 0);
}

TEST(AtomicIntegerTest, ChangesOnlyTheExpectedValue)
{
    java::AtomicInteger number(5);
    EXPECT_FALSE(number.compareAndSet(4, 9));
    EXPECT_EQ(number.compareAndExchange(4, 9), 5);
    EXPECT_EQ(number.get(), 5);
    EXPECT_EQ(number.compareAndExchange(5, 9), 5);
    EXPECT_TRUE(number.compareAndSet(9, 2));
    EXPECT_EQ(number.getAcquire(), 2);
}

TEST(AtomicIntegerTest, CountsWithSeveralThreads)
{
    java::AtomicInteger number;
    java::Runnable task = [&number]() {
        for ( int i = 0; i < 20000; i++ ) {
            number.incrementAndGet();
        }
    };
    java::Thread first(&task);
    java::Thread second(&task);
    first.start();
    second.start();
    first.join();
    second.join();
    EXPECT_EQ(number.get(), 40000);
}

TEST(AtomicBooleanTest, StartsFalseAndExchanges)
{
    java::AtomicBoolean flag;
    EXPECT_FALSE(flag.get());
    EXPECT_FALSE(flag.getAndSet(true));
    EXPECT_TRUE(flag.getAndSet(true));
    EXPECT_TRUE(flag.compareAndSet(true, false));
    flag.setRelease(true);
    EXPECT_TRUE(flag.getAcquire());
}

TEST(AtomicLongTest, ReadsWhatIsWrittenWithEachModeOfAccess)
{
    const long long big = 1LL << 40;
    java::AtomicLong number(5);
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
    java::AtomicReference<int> reference;
    EXPECT_EQ(reference.get(), nullptr);
    EXPECT_TRUE(reference.compareAndSet(nullptr, &one));
    EXPECT_FALSE(reference.compareAndSet(&other, nullptr));
    EXPECT_EQ(reference.getAndSet(&other), &one);
    EXPECT_EQ(reference.get(), &other);
}

TEST(AtomicIntegerTest, given_eachModeOfAccess_when_writingAndReading_then_theLastValue)
{
    // Arrange
    java::AtomicInteger cell(5);

    // Action, Assert
    EXPECT_EQ(cell.get(), 5);
    cell.set(-9);
    EXPECT_EQ(cell.getPlain(), -9);
    cell.setPlain(5);
    EXPECT_EQ(cell.getOpaque(), 5);
    cell.setOpaque(-9);
    EXPECT_EQ(cell.getAcquire(), -9);
    cell.setRelease(5);
    EXPECT_EQ(cell.get(), 5);
    cell.lazySet(-9);
    EXPECT_EQ(cell.get(), -9);
}

/// The weak ones can fail without a reason, so they are tried again
TEST(AtomicIntegerTest, given_eachModeOfAccess_when_comparing_then_onlyTheExpectedValueChanges)
{
    // Arrange
    java::AtomicInteger cell(5);

    // Action, Assert
    EXPECT_FALSE(cell.weakCompareAndSetPlain(-9, -9));
    EXPECT_FALSE(cell.weakCompareAndSetVolatile(-9, -9));
    EXPECT_FALSE(cell.weakCompareAndSetAcquire(-9, -9));
    EXPECT_FALSE(cell.weakCompareAndSetRelease(-9, -9));
    EXPECT_EQ(cell.compareAndExchange(-9, -9), 5);
    EXPECT_EQ(cell.compareAndExchangeAcquire(-9, -9), 5);
    EXPECT_EQ(cell.compareAndExchangeRelease(-9, -9), 5);
    EXPECT_EQ(cell.get(), 5);
    while ( !cell.weakCompareAndSetPlain(5, -9) ) {
    }
    EXPECT_EQ(cell.get(), -9);
    while ( !cell.weakCompareAndSetVolatile(-9, 5) ) {
    }
    EXPECT_EQ(cell.get(), 5);
    while ( !cell.weakCompareAndSetAcquire(5, -9) ) {
    }
    EXPECT_EQ(cell.get(), -9);
    while ( !cell.weakCompareAndSetRelease(-9, 5) ) {
    }
    EXPECT_EQ(cell.compareAndExchange(5, -9), 5);
    EXPECT_EQ(cell.compareAndExchangeAcquire(-9, 5), -9);
    EXPECT_EQ(cell.compareAndExchangeRelease(5, -9), 5);
    EXPECT_EQ(cell.get(), -9);
}

TEST(AtomicBooleanTest, given_eachModeOfAccess_when_writingAndReading_then_theLastValue)
{
    // Arrange
    java::AtomicBoolean cell(true);

    // Action, Assert
    EXPECT_EQ(cell.get(), true);
    cell.set(false);
    EXPECT_EQ(cell.getPlain(), false);
    cell.setPlain(true);
    EXPECT_EQ(cell.getOpaque(), true);
    cell.setOpaque(false);
    EXPECT_EQ(cell.getAcquire(), false);
    cell.setRelease(true);
    EXPECT_EQ(cell.get(), true);
    cell.lazySet(false);
    EXPECT_EQ(cell.get(), false);
}

/// The weak ones can fail without a reason, so they are tried again
TEST(AtomicBooleanTest, given_eachModeOfAccess_when_comparing_then_onlyTheExpectedValueChanges)
{
    // Arrange
    java::AtomicBoolean cell(true);

    // Action, Assert
    EXPECT_FALSE(cell.weakCompareAndSetPlain(false, false));
    EXPECT_FALSE(cell.weakCompareAndSetVolatile(false, false));
    EXPECT_FALSE(cell.weakCompareAndSetAcquire(false, false));
    EXPECT_FALSE(cell.weakCompareAndSetRelease(false, false));
    EXPECT_EQ(cell.compareAndExchange(false, false), true);
    EXPECT_EQ(cell.compareAndExchangeAcquire(false, false), true);
    EXPECT_EQ(cell.compareAndExchangeRelease(false, false), true);
    EXPECT_EQ(cell.get(), true);
    while ( !cell.weakCompareAndSetPlain(true, false) ) {
    }
    EXPECT_EQ(cell.get(), false);
    while ( !cell.weakCompareAndSetVolatile(false, true) ) {
    }
    EXPECT_EQ(cell.get(), true);
    while ( !cell.weakCompareAndSetAcquire(true, false) ) {
    }
    EXPECT_EQ(cell.get(), false);
    while ( !cell.weakCompareAndSetRelease(false, true) ) {
    }
    EXPECT_EQ(cell.compareAndExchange(true, false), true);
    EXPECT_EQ(cell.compareAndExchangeAcquire(false, true), false);
    EXPECT_EQ(cell.compareAndExchangeRelease(true, false), true);
    EXPECT_EQ(cell.get(), false);
}

TEST(AtomicReferenceTest, given_eachModeOfAccess_when_writingAndReading_then_theLastValue)
{
    // Arrange
    int one = 1;
    int other = 1;
    java::AtomicReference<int> cell(&one);

    // Action, Assert
    EXPECT_EQ(cell.get(), &one);
    cell.set(&other);
    EXPECT_EQ(cell.getPlain(), &other);
    cell.setPlain(&one);
    EXPECT_EQ(cell.getOpaque(), &one);
    cell.setOpaque(&other);
    EXPECT_EQ(cell.getAcquire(), &other);
    cell.setRelease(&one);
    EXPECT_EQ(cell.get(), &one);
    cell.lazySet(&other);
    EXPECT_EQ(cell.get(), &other);
}

/// The weak ones can fail without a reason, so they are tried again
TEST(AtomicReferenceTest, given_eachModeOfAccess_when_comparing_then_onlyTheExpectedValueChanges)
{
    // Arrange
    int one = 1;
    int other = 1;
    java::AtomicReference<int> cell(&one);

    // Action, Assert
    EXPECT_FALSE(cell.weakCompareAndSetPlain(&other, &other));
    EXPECT_FALSE(cell.weakCompareAndSetVolatile(&other, &other));
    EXPECT_FALSE(cell.weakCompareAndSetAcquire(&other, &other));
    EXPECT_FALSE(cell.weakCompareAndSetRelease(&other, &other));
    EXPECT_EQ(cell.compareAndExchange(&other, &other), &one);
    EXPECT_EQ(cell.compareAndExchangeAcquire(&other, &other), &one);
    EXPECT_EQ(cell.compareAndExchangeRelease(&other, &other), &one);
    EXPECT_EQ(cell.get(), &one);
    while ( !cell.weakCompareAndSetPlain(&one, &other) ) {
    }
    EXPECT_EQ(cell.get(), &other);
    while ( !cell.weakCompareAndSetVolatile(&other, &one) ) {
    }
    EXPECT_EQ(cell.get(), &one);
    while ( !cell.weakCompareAndSetAcquire(&one, &other) ) {
    }
    EXPECT_EQ(cell.get(), &other);
    while ( !cell.weakCompareAndSetRelease(&other, &one) ) {
    }
    EXPECT_EQ(cell.compareAndExchange(&one, &other), &one);
    EXPECT_EQ(cell.compareAndExchangeAcquire(&other, &one), &other);
    EXPECT_EQ(cell.compareAndExchangeRelease(&one, &other), &one);
    EXPECT_EQ(cell.get(), &other);
}

TEST(AtomicIntegerTest, given_aNumber_when_intValue_then_theNumber)
{
    EXPECT_EQ(java::AtomicInteger(-8).intValue(), -8);
}

TEST(AtomicLongTest, given_aNumber_when_changingIt_then_theValueBeforeOrAfter)
{
    java::AtomicLong number;
    EXPECT_FALSE(number.compareAndSet(1, 5));
    EXPECT_TRUE(number.compareAndSet(0, 1LL << 40));
    EXPECT_EQ(number.addAndGet(2), (1LL << 40) + 2);
    EXPECT_EQ(number.incrementAndGet(), (1LL << 40) + 3);
    EXPECT_EQ(number.decrementAndGet(), (1LL << 40) + 2);
}
