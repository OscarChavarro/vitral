#include <gtest/gtest.h>

#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/concurrent/atomic/AtomicBoolean.h"
#include "java/util/concurrent/atomic/AtomicInteger.h"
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
