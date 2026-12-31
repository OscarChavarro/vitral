#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "java/util/function/BiConsumer.h"
#include "java/util/function/BooleanSupplier.h"
#include "java/util/function/Consumer.h"
#include "java/util/function/Function.h"
#include "java/util/function/IntConsumer.h"
#include "java/util/function/Predicate.h"
#include "java/util/function/Supplier.h"

/*
Contract tests for the functional interfaces: they hold a lambda, their copies
have a copy of it, and without a lambda they are the null of Java.
*/

/**
Checks the null ones, and gives a copy that was assigned over another function.
*/
template <class F>
static F
copyOf(const F &function, const F &replaced)
{
    const F nothing;
    const F null(nullptr);
    EXPECT_FALSE(static_cast<bool>(nothing));
    EXPECT_FALSE(static_cast<bool>(null));
    F copy(replaced);
    EXPECT_TRUE(static_cast<bool>(copy));
    copy = null;
    EXPECT_FALSE(static_cast<bool>(copy));
    copy = replaced;
    copy = function;
    const F &same = copy;
    copy = same;
    EXPECT_TRUE(static_cast<bool>(copy));
    return copy;
}

TEST(FunctionalInterfacesTest, given_aBiConsumer_when_copied_then_theCopyTakesBothArguments)
{
    int sum = 0;
    const java::BiConsumer<int, int> consumer([&sum](int a, int b) { sum = 10 * a + b; });
    const java::BiConsumer<int, int> other([](int, int) {});
    copyOf(consumer, other).accept(4, 2);
    EXPECT_EQ(42, sum);
}

TEST(FunctionalInterfacesTest, given_aBooleanSupplier_when_copied_then_theCopyGivesTheValue)
{
    bool value = true;
    const java::BooleanSupplier supplier([&value]() { return value; });
    const java::BooleanSupplier other([]() { return false; });
    const java::BooleanSupplier copy = copyOf(supplier, other);
    EXPECT_TRUE(copy.getAsBoolean());
    value = false;
    EXPECT_FALSE(copy.getAsBoolean());
}

TEST(FunctionalInterfacesTest, given_aPredicate_when_copied_then_theCopyTests)
{
    const java::Predicate<int> predicate([](int number) { return number > 3; });
    const java::Predicate<int> other([](int) { return false; });
    const java::Predicate<int> copy = copyOf(predicate, other);
    EXPECT_TRUE(copy.test(4));
    EXPECT_FALSE(copy.test(3));
}

TEST(FunctionalInterfacesTest, given_aFunctionConsumerAndSupplier_when_copied_then_theCopiesWork)
{
    int taken = 0;
    const java::Function<int, java::String> function([](int number) { return java::String::valueOf(number); });
    const java::Function<int, java::String> otherFunction([](int) { return java::String("x"); });
    const java::Consumer<int> consumer([&taken](const int &number) { taken = number; });
    const java::Consumer<int> otherConsumer([](const int &) {});
    const java::Supplier<int> supplier([]() { return 6; });
    const java::Supplier<int> otherSupplier([]() { return 5; });

    EXPECT_STREQ("12", copyOf(function, otherFunction).apply(12).c_str());
    copyOf(consumer, otherConsumer).accept(8);
    EXPECT_EQ(8, taken);
    EXPECT_EQ(6, copyOf(supplier, otherSupplier).get());
}

TEST(FunctionalInterfacesTest, given_anIntConsumer_when_copied_then_theCopyTakesTheNumber)
{
    int taken = 0;
    const java::IntConsumer consumer([&taken](int number) { taken = number; });
    const java::IntConsumer other([](int) {});
    copyOf(consumer, other).accept(7);
    EXPECT_EQ(7, taken);
    // Without a function nothing is done
    java::IntConsumer().accept(9);
    EXPECT_EQ(7, taken);
}
