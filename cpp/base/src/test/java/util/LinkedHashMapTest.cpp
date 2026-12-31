#include <gtest/gtest.h>

#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/String.h"
#include "java/util/ConcurrentModificationException.h"
#include "java/util/LinkedHashMap.h"
#include "java/util/NoSuchElementException.h"

namespace {
/** A key with the methods of a Java class; all of them are in the same bucket. */
class CollidingKey {
  public:
    explicit CollidingKey(const int value) : value(value) {}

    bool equals(const CollidingKey &other) const { return value == other.value; }

    int hashCode() const { return 7; }

  private:
    int value;
};

/** Counts the objects that are alive. */
class Counted {
  public:
    Counted() { alive++; }

    Counted(const Counted&) { alive++; }

    Counted &operator=(const Counted&) = default;

    ~Counted() { alive--; }

    static int alive;
};

int Counted::alive = 0;
}

TEST(LinkedHashMapTest, IteratesInTheOrderOfInsertion)
{
    java::LinkedHashMap<int, int> map;
    for ( int i = 0; i < 1000; i++ ) {
        EXPECT_FALSE(map.put((i * 7919) % 100003, i).isPresent());
    }
    EXPECT_EQ(map.size(), 1000);
    int expected = 0;
    auto iterator = map.entrySet().iterator();
    while ( iterator.hasNext() ) {
        const java::LinkedHashMap<int, int>::Entry &entry = iterator.next();
        EXPECT_EQ(entry.getKey(), (expected * 7919) % 100003);
        EXPECT_EQ(entry.getValue(), expected);
        expected++;
    }
    EXPECT_EQ(expected, 1000);
}

TEST(LinkedHashMapTest, PutOfAPresentKeyChangesTheValueAndKeepsThePlace)
{
    java::LinkedHashMap<java::String, int> map;
    EXPECT_FALSE(map.put("a", 1).isPresent());
    EXPECT_FALSE(map.put("b", 2).isPresent());
    EXPECT_EQ(1, map.put("a", 3).get());
    EXPECT_EQ(map.size(), 2);
    EXPECT_EQ(*map.get("a"), 3);
    EXPECT_STREQ(map.keySet().iterator().next().c_str(), "a");
}

TEST(LinkedHashMapTest, PutIfAbsentGivesThePreviousValueOrNull)
{
    java::LinkedHashMap<java::String, int> map;
    EXPECT_EQ(map.putIfAbsent("b", 2), nullptr);
    ASSERT_NE(map.putIfAbsent("b", 9), nullptr);
    EXPECT_EQ(*map.putIfAbsent("b", 9), 2);
    EXPECT_EQ(*map.get("b"), 2);
    EXPECT_EQ(map.size(), 1);
}

TEST(LinkedHashMapTest, PutIfAbsentReplacesANull)
{
    int number = 5;
    java::LinkedHashMap<int, int*> map;
    EXPECT_EQ(map.putIfAbsent(1, nullptr), nullptr);
    EXPECT_TRUE(map.containsKey(1));
    EXPECT_EQ(map.putIfAbsent(1, &number), nullptr);
    EXPECT_EQ(*map.get(1), &number);
    EXPECT_EQ(*map.putIfAbsent(1, nullptr), &number);
}

TEST(LinkedHashMapTest, ComputeIfAbsentGivesTheValueOfTheKey)
{
    java::LinkedHashMap<int, int> map;
    EXPECT_EQ(*map.computeIfAbsent(3, [](const int key) { return key * 10; }), 30);
    EXPECT_EQ(*map.computeIfAbsent(3, [](const int) -> int { throw java::NoSuchElementException(); }), 30);
    EXPECT_THROW(map.computeIfAbsent(4,
                     [&map](const int key) {
                         map.put(key + 1, 0);
                         return key;
                     }),
        java::ConcurrentModificationException);
    java::LinkedHashMap<int, int*> pointers;
    EXPECT_EQ(pointers.computeIfAbsent(1, [](const int) -> int* { return nullptr; }), nullptr);
    EXPECT_FALSE(pointers.containsKey(1));
}

TEST(LinkedHashMapTest, NegativeCapacityThrows)
{
    using Map = java::LinkedHashMap<int, int>;
    EXPECT_THROW(Map(-1), java::IllegalArgumentException);
    EXPECT_NO_THROW(Map(0));
}

TEST(LinkedHashMapTest, IteratorFailsWhenTheMapChanges)
{
    java::LinkedHashMap<int, int> map;
    map.put(1, 1);
    map.put(2, 2);
    map.put(3, 3);
    auto iterator = map.keySet().iterator();
    iterator.next();
    map.put(1, 5); // the structure does not change
    EXPECT_EQ(iterator.next(), 2);
    map.put(4, 4);
    EXPECT_TRUE(iterator.hasNext());
    EXPECT_THROW(iterator.next(), java::ConcurrentModificationException);
    EXPECT_THROW(iterator.remove(), java::ConcurrentModificationException);
    iterator = map.keySet().iterator();
    map.clear();
    EXPECT_THROW(iterator.next(), java::ConcurrentModificationException);
}

TEST(LinkedHashMapTest, EqualsAndHashCode)
{
    java::LinkedHashMap<java::String, int> a;
    java::LinkedHashMap<java::String, int> b;
    EXPECT_TRUE(a.equals(b));
    EXPECT_EQ(a.hashCode(), 0);
    a.put("a", 1);
    a.put("b", 2);
    b.put("b", 2);
    EXPECT_FALSE(a.equals(b));
    b.put("a", 1);
    EXPECT_TRUE(a.equals(b));
    EXPECT_EQ(a.hashCode(), b.hashCode());
    EXPECT_EQ(a.hashCode(), (97 ^ 1) + (98 ^ 2));
    b.put("a", 3);
    EXPECT_FALSE(a.equals(b));
    EXPECT_FALSE(a.entrySet().iterator().next().equals(b.entrySet().iterator().next()));
}

TEST(LinkedHashMapTest, RemovedKeyGoesToTheEndWhenItIsPutAgain)
{
    java::LinkedHashMap<int, int> map;
    map.put(1, 1);
    map.put(2, 2);
    map.put(3, 3);
    EXPECT_TRUE(map.remove(1).isPresent());
    EXPECT_FALSE(map.remove(1).isPresent());
    map.put(1, 4);
    auto iterator = map.keySet().iterator();
    EXPECT_EQ(iterator.next(), 2);
    EXPECT_EQ(iterator.next(), 3);
    EXPECT_EQ(iterator.next(), 1);
    EXPECT_FALSE(iterator.hasNext());
    EXPECT_THROW(iterator.next(), java::NoSuchElementException);
}

TEST(LinkedHashMapTest, GetOfAnAbsentKey)
{
    java::LinkedHashMap<int, double> map;
    EXPECT_EQ(map.get(1), nullptr);
    EXPECT_FALSE(map.containsKey(1));
    EXPECT_EQ(map.getOrDefault(1, 2.5), 2.5);
    map.put(1, 1.5);
    EXPECT_EQ(map.getOrDefault(1, 2.5), 1.5);
    EXPECT_TRUE(map.containsKey(1));
}

TEST(LinkedHashMapTest, KeysOfTheSameBucket)
{
    java::LinkedHashMap<CollidingKey, int> map;
    for ( int i = 0; i < 50; i++ ) {
        map.put(CollidingKey(i), i);
    }
    for ( int i = 0; i < 50; i += 2 ) {
        EXPECT_TRUE(map.remove(CollidingKey(i)).isPresent());
    }
    EXPECT_EQ(map.size(), 25);
    for ( int i = 0; i < 50; i++ ) {
        EXPECT_EQ(map.containsKey(CollidingKey(i)), i % 2 == 1);
    }
}

TEST(LinkedHashMapTest, IteratorRemoves)
{
    java::LinkedHashMap<int, int> map;
    for ( int i = 0; i < 10; i++ ) {
        map.put(i, i);
    }
    auto iterator = map.entrySet().iterator();
    EXPECT_THROW(iterator.remove(), java::IllegalStateException);
    while ( iterator.hasNext() ) {
        if ( iterator.next().getKey() % 3 != 0 ) {
            iterator.remove();
            EXPECT_THROW(iterator.remove(), java::IllegalStateException);
        }
    }
    EXPECT_EQ(map.size(), 4);
    EXPECT_TRUE(map.containsKey(9));
    EXPECT_FALSE(map.containsKey(8));
}

TEST(LinkedHashMapTest, TheAddressOfAValueDoesNotChange)
{
    java::LinkedHashMap<int, int> map;
    map.put(0, 5);
    const int* const first = map.get(0);
    for ( int i = 1; i < 5000; i++ ) {
        map.put(i, i);
    }
    EXPECT_EQ(map.get(0), first);
    EXPECT_EQ(*first, 5);
}

TEST(LinkedHashMapTest, ViewsFollowTheMapAndTheirValuesCanBeChanged)
{
    java::LinkedHashMap<int, int> map;
    const auto values = map.values();
    EXPECT_TRUE(values.isEmpty());
    map.put(4, 40);
    map.put(5, 50);
    EXPECT_EQ(values.size(), 2);
    auto iterator = values.iterator();
    iterator.next() = 41;
    EXPECT_EQ(*map.get(4), 41);
    map.entrySet().iterator().next().setValue(42);
    EXPECT_EQ(*map.get(4), 42);
}

TEST(LinkedHashMapTest, CopyAndMove)
{
    java::LinkedHashMap<int, int> map;
    for ( int i = 20; i > 0; i-- ) {
        map.put(i, i * i);
    }
    java::LinkedHashMap<int, int> copy(map);
    map.clear();
    EXPECT_TRUE(map.isEmpty());
    EXPECT_FALSE(map.entrySet().iterator().hasNext());
    EXPECT_EQ(copy.size(), 20);
    EXPECT_EQ(copy.keySet().iterator().next(), 20);
    map = copy;
    map.put(100, 1);
    EXPECT_EQ(copy.size(), 20);
    EXPECT_EQ(map.size(), 21);
    java::LinkedHashMap<int, int> moved(static_cast<java::LinkedHashMap<int, int> &&>(map));
    EXPECT_EQ(moved.size(), 21);
    java::LinkedHashMap<int, int> all;
    all.put(3, 0);
    all.putAll(copy);
    EXPECT_EQ(all.size(), 20);
    EXPECT_EQ(all.keySet().iterator().next(), 3);
    EXPECT_EQ(*all.get(3), 9);
}

TEST(LinkedHashMapTest, ReleasesTheRemovedValues)
{
    {
        java::LinkedHashMap<int, Counted> map(0);
        for ( int i = 0; i < 100; i++ ) {
            map.put(i, Counted());
        }
        EXPECT_EQ(Counted::alive, 100);
        map.remove(50);
        EXPECT_EQ(Counted::alive, 99);
        map.clear();
        EXPECT_EQ(Counted::alive, 0);
        map.put(1, Counted());
    }
    EXPECT_EQ(Counted::alive, 0);
}

// As the keys `Double` of Java
TEST(LinkedHashMapTest, NumbersAreComparedAsTheirBoxes)
{
    const double nan = java::Double::NaN;
    java::LinkedHashMap<double, int> map;
    map.put(0.0, 1);
    EXPECT_FALSE(map.put(-0.0, 2).isPresent());
    EXPECT_FALSE(map.put(nan, 3).isPresent());
    EXPECT_EQ(3, map.put(nan, 4).get());
    EXPECT_EQ(map.size(), 3);
    EXPECT_EQ(*map.get(nan), 4);
}

TEST(LinkedHashMapTest, given_aConstantMap_when_readingIt_then_itsEntries)
{
    // Arrange
    java::LinkedHashMap<int, int> map;
    map.put(3, 30);
    map.put(1, 10);
    const java::LinkedHashMap<int, int> &constant = map;

    // Action
    auto iterator = constant.entrySet().iterator();

    // Assert
    ASSERT_NE(nullptr, constant.get(3));
    EXPECT_EQ(30, *constant.get(3));
    EXPECT_EQ(nullptr, constant.get(2));
    EXPECT_EQ(3, iterator.next().getKey());
    EXPECT_EQ(10, iterator.next().getValue());
    EXPECT_FALSE(iterator.hasNext());
}

TEST(LinkedHashMapTest, given_aNullValue_when_computeIfAbsent_then_itIsReplaced)
{
    // Arrange
    int number = 5;
    java::LinkedHashMap<int, int *> map;
    map.put(1, nullptr);

    // Action
    int **value = map.computeIfAbsent(1, [&number](const int &) { return &number; });

    // Assert
    ASSERT_NE(nullptr, value);
    EXPECT_EQ(&number, *value);
    EXPECT_EQ(1, map.size());
    EXPECT_EQ(&number, *map.get(1));
}
