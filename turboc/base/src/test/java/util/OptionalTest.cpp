#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/NullPointerException.h"
#include "java/lang/String.h"
#include "java/util/NoSuchElementException.h"
#include "java/util/Optional.h"

/** Adds the values that it takes. */
class OptionalAdder : public Consumer<int> {
  public:
    int sum;

    OptionalAdder(): sum(0) {}
    virtual void accept(int value) { sum += value; }
};

/** Counts its calls. */
class OptionalRunCounter : public Runnable {
  public:
    int calls;

    OptionalRunCounter(): calls(0) {}
    virtual void run() { calls++; }
};

/** Gives always 8. */
class EightSupplier : public Supplier<int> {
  public:
    int calls;

    EightSupplier(): calls(0) {}
    virtual int get()
    {
        calls++;
        return 8;
    }
};

/** True for the numbers over 3. */
class OverThree : public Predicate<int> {
  public:
    virtual BOOLEAN test(int value) { return value > 3; }
};

TEST(OptionalTest, EmptyHasNoValue)
{
    const Optional<int> empty = Optional<int>::empty();
    EightSupplier supplier;
    EXPECT_FALSE(empty.isPresent());
    EXPECT_TRUE(empty.isEmpty());
    EXPECT_THROW(empty.get(), NoSuchElementException);
    EXPECT_THROW(empty.orElseThrow(), NoSuchElementException);
    EXPECT_EQ(7, empty.orElse(7));
    EXPECT_EQ(8, empty.orElseGet(supplier));
    EXPECT_EQ(0, empty.hashCode());
}

TEST(OptionalTest, PresentValue)
{
    Optional<int> optional = Optional<int>::of(3);
    EightSupplier supplier;
    EXPECT_TRUE(optional.isPresent());
    EXPECT_EQ(3, optional.get());
    EXPECT_EQ(3, optional.orElse(7));
    EXPECT_EQ(3, optional.orElseGet(supplier));
    EXPECT_EQ(0, supplier.calls);
    EXPECT_EQ(3, optional.hashCode());
    optional.get() = 5;
    EXPECT_EQ(5, optional.orElseThrow());
}

TEST(OptionalTest, OfNullableCopiesTheValue)
{
    double number = 2.5;
    const Optional<double> optional = Optional<double>::ofNullable(&number);
    number = 0.0;
    EXPECT_EQ(2.5, optional.get());
    EXPECT_TRUE(Optional<double>::ofNullable(NULL).isEmpty());
}

TEST(OptionalTest, FunctionsAreCalledOnlyWhenThereIsAValue)
{
    const Optional<int> optional = Optional<int>::of(4);
    const Optional<int> small = Optional<int>::of(3);
    const Optional<int> empty;
    OptionalAdder adder;
    OptionalRunCounter counter;
    OverThree predicate;
    optional.ifPresent(adder);
    empty.ifPresent(adder);
    EXPECT_EQ(4, adder.sum);
    optional.ifPresentOrElse(adder, counter);
    EXPECT_EQ(8, adder.sum);
    EXPECT_EQ(0, counter.calls);
    empty.ifPresentOrElse(adder, counter);
    EXPECT_EQ(1, counter.calls);
    EXPECT_TRUE(optional.filter(predicate).isPresent());
    EXPECT_TRUE(small.filter(predicate).isEmpty());
    EXPECT_TRUE(empty.filter(predicate).isEmpty());
}

TEST(OptionalTest, EqualsComparesTheValues)
{
    const Optional<String> a = Optional<String>::of(String("a"));
    const Optional<String> same = Optional<String>::of(String("a"));
    const Optional<String> b = Optional<String>::of(String("b"));
    const Optional<String> empty;
    EXPECT_TRUE(a.equals(same));
    EXPECT_FALSE(a.equals(b));
    EXPECT_FALSE(a.equals(empty));
    EXPECT_TRUE(empty.equals(Optional<String>::empty()));
    EXPECT_EQ(97, a.hashCode());
}

// C++ port note: these compilers take no value as null (see _NullValue.h)
#if !defined(__TURBOC__) && !(defined(__GNUC__) && __GNUC__ < 3)
TEST(OptionalTest, NullPointersAreNotValues)
{
    int *none = NULL;
    EXPECT_THROW(Optional<int *>::of(none), NullPointerException);
    EXPECT_TRUE(Optional<int *>::ofNullable(&none).isEmpty());
}
#endif

VITRAL_TEST_MAIN()
