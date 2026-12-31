#include "java/util/Optional.h"

#include <gtest/gtest.h>

#include "java/lang/String.h"

TEST(OptionalTest, EmptyHasNoValue)
{
    const java::Optional<int> empty = java::Optional<int>::empty();
    EXPECT_FALSE(empty.isPresent());
    EXPECT_TRUE(empty.isEmpty());
    EXPECT_THROW(empty.get(), java::NoSuchElementException);
    EXPECT_THROW(empty.orElseThrow(), java::NoSuchElementException);
    EXPECT_EQ(empty.orElse(7), 7);
    EXPECT_EQ(empty.orElseGet([]() { return 8; }), 8);
    EXPECT_EQ(empty.hashCode(), 0);
    EXPECT_FALSE(java::Optional<int>().isPresent());
}

TEST(OptionalTest, PresentValue)
{
    java::Optional<int> optional = java::Optional<int>::of(3);
    EXPECT_TRUE(optional.isPresent());
    EXPECT_EQ(optional.get(), 3);
    EXPECT_EQ(optional.orElse(7), 3);
    EXPECT_EQ(optional.orElseGet([]() -> int { throw java::NoSuchElementException(); }), 3);
    EXPECT_EQ(optional.hashCode(), 3);
    optional.get() = 5;
    EXPECT_EQ(optional.orElseThrow(), 5);
}

TEST(OptionalTest, OfNullableCopiesTheValue)
{
    double number = 2.5;
    const java::Optional<double> optional = java::Optional<double>::ofNullable(&number);
    number = 0.0;
    EXPECT_EQ(optional.get(), 2.5);
    EXPECT_TRUE(java::Optional<double>::ofNullable(nullptr).isEmpty());
}

TEST(OptionalTest, FunctionsAreCalledOnlyWhenThereIsAValue)
{
    const java::Optional<int> optional = java::Optional<int>::of(4);
    const java::Optional<int> empty;
    int calls = 0;
    optional.ifPresent([&calls](const int value) { calls += value; });
    empty.ifPresent([&calls](const int value) { calls += value; });
    EXPECT_EQ(calls, 4);
    const java::Optional<java::String> text = optional.map([](const int value) { return java::String::valueOf(value); });
    EXPECT_TRUE(text.get().equals("4"));
    EXPECT_TRUE(empty.map([](const int value) { return 2 * value; }).isEmpty());
    EXPECT_TRUE(optional.filter([](const int value) { return value > 3; }).isPresent());
    EXPECT_TRUE(optional.filter([](const int value) { return value > 4; }).isEmpty());
    EXPECT_TRUE(empty.filter([](const int) { return true; }).isEmpty());
}

TEST(OptionalTest, EqualsComparesTheValues)
{
    using OptionalString = java::Optional<java::String>;
    EXPECT_TRUE(OptionalString::of("a").equals(OptionalString::of("a")));
    EXPECT_FALSE(OptionalString::of("a").equals(OptionalString::of("b")));
    EXPECT_FALSE(OptionalString::of("a").equals(OptionalString::empty()));
    EXPECT_TRUE(OptionalString::empty().equals(OptionalString()));
    EXPECT_EQ(OptionalString::of("a").hashCode(), 97);
}

TEST(OptionalTest, NullPointersAreNotValues)
{
    using OptionalPointer = java::Optional<const int*>;
    const int number = 3;
    const int* const null = nullptr;
    EXPECT_THROW(OptionalPointer::of(nullptr), java::NullPointerException);
    EXPECT_TRUE(OptionalPointer::ofNullable(&null).isEmpty());
    const java::Optional<int> optional = java::Optional<int>::of(1);
    EXPECT_TRUE(optional.map([null](const int) { return null; }).isEmpty());
    EXPECT_EQ(optional.map([&number](const int) { return &number; }).get(), &number);
}

TEST(OptionalTest, IfPresentOrElseCallsOneOfThem)
{
    int result = 0;
    java::Optional<int>::of(4).ifPresentOrElse([&result](const int value) { result = value; }, [&result]() { result = -1; });
    EXPECT_EQ(result, 4);
    java::Optional<int>::empty().ifPresentOrElse([&result](const int value) { result = value; }, [&result]() { result = -1; });
    EXPECT_EQ(result, -1);
}

namespace {
/** Counts the objects that are alive. */
class CountedValue {
  public:
    explicit CountedValue(int inNumber) : number(inNumber) { alive++; }
    CountedValue(const CountedValue &other) : number(other.number) { alive++; }
    CountedValue &operator=(const CountedValue &) = default;
    ~CountedValue() { alive--; }

    int number;
    static int alive;
};

int CountedValue::alive = 0;
}

TEST(OptionalTest, CopiesAndReleasesTheValue)
{
    {
        java::Optional<CountedValue> optional = java::Optional<CountedValue>::of(CountedValue(3));
        EXPECT_EQ(CountedValue::alive, 1);
        java::Optional<CountedValue> copy(optional);
        EXPECT_EQ(CountedValue::alive, 2);
        optional = java::Optional<CountedValue>::empty();
        EXPECT_TRUE(optional.isEmpty());
        EXPECT_EQ(CountedValue::alive, 1);
        optional = copy;
        EXPECT_EQ(optional.get().number, 3);
        copy = java::Optional<CountedValue>::of(CountedValue(4));
        optional = copy;
        EXPECT_EQ(optional.get().number, 4);
        EXPECT_EQ(CountedValue::alive, 2);
    }
    EXPECT_EQ(CountedValue::alive, 0);
}

TEST(OptionalTest, given_aTemporaryOptional_when_constructingAndAssigning_then_itsValueMoves)
{
    // Arrange
    java::Optional<java::String> source = java::Optional<java::String>::of(java::String("a"));
    java::Optional<java::String> target;

    // Action, Assert
    java::Optional<java::String> moved(static_cast<java::Optional<java::String> &&>(source));
    EXPECT_STREQ("a", moved.get().c_str());
    target = static_cast<java::Optional<java::String> &&>(moved);
    EXPECT_STREQ("a", target.get().c_str());
    target = java::Optional<java::String>::of(java::String("b"));
    EXPECT_STREQ("b", target.get().c_str());
    target = java::Optional<java::String>::empty();
    EXPECT_TRUE(target.isEmpty());
    java::Optional<java::String> nothing(static_cast<java::Optional<java::String> &&>(target));
    EXPECT_FALSE(nothing.isPresent());
}

TEST(OptionalTest, given_optionals_when_assigningACopy_then_itsValueOrNothing)
{
    // Arrange
    const java::Optional<java::String> source = java::Optional<java::String>::of(java::String("a"));
    const java::Optional<java::String> nothing;
    java::Optional<java::String> target;

    // Action, Assert
    target = source;
    EXPECT_STREQ("a", target.get().c_str());
    target = source;
    EXPECT_STREQ("a", target.orElseThrow().c_str());
    target = nothing;
    EXPECT_TRUE(target.isEmpty());
    EXPECT_THROW(target.get(), java::NoSuchElementException);
}
