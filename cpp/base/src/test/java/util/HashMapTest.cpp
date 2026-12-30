#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "java/util/HashSet.h"
#include "java/util/PriorityQueue.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

/*
Contract tests for `java::HashMap`, the C++ emulation of
`java.util.HashMap`, with the `java::String` keys used by the readers:
insertion, replacement, removal, growth, copies, and the identity semantics
of raw C string keys (which compare by address, so names must be stored as
`java::String`).
*/

namespace {

java::String keyFor(int i)
{
    return java::String("key") + java::String::valueOf(i);
}

/**
Text of 8 characters from "Aa" and "BB", which have the same hash: all the
texts of this function have it too.
*/
java::String collidingKeyFor(int i)
{
    java::String key;
    for ( int bit = 3; bit >= 0; bit-- ) {
        key = key + java::String(((i >> bit) & 1) == 0 ? "Aa" : "BB");
    }
    return key;
}

/**
Key whose equal values can have different bytes.
*/
class ToleratedKey {
  private:
    int id;
    int note;

  public:
    ToleratedKey(): id(0), note(0) {}
    ToleratedKey(int inId, int inNote): id(inId), note(inNote) {}
    bool equals(const ToleratedKey &other) const { return id == other.id; }
    int hashCode() const { return id; }
    int getNote() const { return note; }
};

template <class T>
void expectElements(const T *expected, long count, const java::ArrayList<T> &list)
{
    ASSERT_EQ(count, list.size());
    for ( long i = 0; i < count; i++ ) {
        EXPECT_EQ(expected[i], list.get(i)) << "at " << i;
    }
}

}

TEST(HashMapTest, StringKeysAreComparedWithEquals)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;
    java::String key("key");

    // Action
    map.put(key, 7);

    // Assert
    EXPECT_TRUE(map.containsKey(java::String("key")));
    EXPECT_EQ(7, *map.get(java::String("key")));
}

TEST(HashMapTest, NewMapIsEmpty)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;

    // Action
    const long size = map.size();
    const bool isEmpty = map.isEmpty();
    int* value = map.get(java::String("none"));

    // Assert
    EXPECT_EQ(0, size);
    EXPECT_TRUE(isEmpty);
    EXPECT_EQ(nullptr, value);

    // Action
    const bool containsKey = map.containsKey(java::String("none"));

    // Assert
    EXPECT_FALSE(containsKey);
}

TEST(HashMapTest, PutGetReplaceAndRemove)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;

    // Action
    const java::Optional<int> previousValue1 = map.put(java::String("one"), 1);

    // Assert
    EXPECT_TRUE(previousValue1.isEmpty());

    // Action
    const java::Optional<int> previousValue2 = map.put(java::String("two"), 2);

    // Assert
    EXPECT_TRUE(previousValue2.isEmpty());
    EXPECT_EQ(2, map.size());
    ASSERT_NE(nullptr, map.get(java::String("one")));
    EXPECT_EQ(1, *map.get(java::String("one")));

    // Action
    const java::Optional<int> previousValue3 = map.put(java::String("one"), 11);

    // Assert
    EXPECT_EQ(1, previousValue3.get());
    EXPECT_EQ(2, map.size());
    EXPECT_EQ(11, *map.get(java::String("one")));

    // Action
    const java::Optional<int> removed1 = map.remove(java::String("one"));

    // Assert
    EXPECT_EQ(11, removed1.get());

    // Action
    const java::Optional<int> removed2 = map.remove(java::String("one"));

    // Assert
    EXPECT_TRUE(removed2.isEmpty());
    EXPECT_EQ(1, map.size());
    EXPECT_EQ(nullptr, map.get(java::String("one")));
    EXPECT_EQ(2, *map.get(java::String("two")));
}

TEST(HashMapTest, GetGivesAWritableValue)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;
    map.put(java::String("counter"), 0);

    // Action
    int *value = map.get(java::String("counter"));

    // Assert
    ASSERT_NE(nullptr, value);

    // Action
    *value = 5;

    // Assert
    EXPECT_EQ(5, *map.get(java::String("counter")));
}

TEST(HashMapTest, EqualTextFromDistinctStringsFindsTheSameEntry)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;
    char buffer[8] = {'v', 'e', 'r', 't', 'e', 'x', '\0', '\0'};

    // Action
    map.put(java::String(buffer), 3);
    buffer[0] = 'V'; // The map keeps its own copy of the key

    // Assert
    EXPECT_EQ(nullptr, map.get(java::String(buffer)));
    ASSERT_NE(nullptr, map.get(java::String("vertex")));
    EXPECT_EQ(3, *map.get(java::String("vertex")));
}

TEST(HashMapTest, ManyKeysSurviveRehashing)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;

    // Action / Assert
    for ( int i = 0; i < 5000; i++ ) {
        ASSERT_FALSE(map.put(keyFor(i), i).isPresent());
    }

    // Assert
    EXPECT_EQ(5000, map.size());
    for ( int i = 0; i < 5000; i++ ) {
        const int *value = map.get(keyFor(i));
        ASSERT_NE(nullptr, value);
        EXPECT_EQ(i, *value);
    }

    // Action / Assert
    for ( int i = 0; i < 5000; i += 2 ) {
        EXPECT_TRUE(map.remove(keyFor(i)).isPresent());
    }

    // Assert
    EXPECT_EQ(2500, map.size());
    EXPECT_FALSE(map.containsKey(keyFor(10)));
    EXPECT_TRUE(map.containsKey(keyFor(11)));
}

TEST(HashMapTest, ClearKeepsTheMapUsable)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;
    map.put(java::String("a"), 1);

    // Action
    map.clear();

    // Assert
    EXPECT_TRUE(map.isEmpty());
    EXPECT_EQ(nullptr, map.get(java::String("a")));

    // Action
    const java::Optional<int> previousValue = map.put(java::String("b"), 2);

    // Assert
    EXPECT_TRUE(previousValue.isEmpty());
    EXPECT_EQ(2, *map.get(java::String("b")));
}

TEST(HashMapTest, CopiesAreIndependent)
{
    // 1. Arrange
    java::HashMap<java::String, int> original;
    for ( int i = 0; i < 100; i++ ) {
        original.put(keyFor(i), i);
    }
    java::HashMap<java::String, int> copy(original);
    java::HashMap<java::String, int> assigned;
    assigned.put(java::String("other"), -1);
    assigned = original;
    *copy.get(keyFor(1)) = 1000;

    // Action
    assigned.remove(keyFor(2));

    // Assert
    EXPECT_EQ(1, *original.get(keyFor(1)));
    EXPECT_EQ(1000, *copy.get(keyFor(1)));
    EXPECT_TRUE(original.containsKey(keyFor(2)));
    EXPECT_FALSE(assigned.containsKey(java::String("other")));
    EXPECT_EQ(100, copy.size());
    EXPECT_EQ(99, assigned.size());
}

TEST(HashMapTest, TryGetAndGetOrDefault)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;

    // Action
    map.put(java::String("present"), 9);

    // Assert
    EXPECT_TRUE(map.containsKey(java::String("present")));
    EXPECT_EQ(9, *map.get(java::String("present")));
    EXPECT_FALSE(map.containsKey(java::String("absent")));
    EXPECT_EQ(nullptr, map.get(java::String("absent")));
    EXPECT_EQ(9, map.getOrDefault(java::String("present"), -1));
    EXPECT_EQ(-1, map.getOrDefault(java::String("absent"), -1));
}

TEST(HashMapTest, PointerValuesAreNotOwnedByTheMap)
{
    // 1. Arrange
    int first = 1;
    int second = 2;
    java::HashMap<java::String, int *> map;

    // Action
    map.put(java::String("first"), &first);
    map.put(java::String("second"), &second);

    // Assert
    EXPECT_EQ(&first, *map.get(java::String("first")));

    // Action
    map.clear(); // Clearing does not touch the pointed objects

    // Assert
    EXPECT_EQ(1, first);
    EXPECT_EQ(2, second);
}

TEST(HashMapTest, CStringKeysCompareByAddress)
{
    // 1. Arrange
    // Documented behaviour: a `const char *` key is an identity key, as an
    // object reference is in Java; text keys must be java::String
    const char *storedName = "name";
    char sameText[5] = {'n', 'a', 'm', 'e', '\0'};
    java::HashMap<const char *, int> map;

    // Action
    map.put(storedName, 1);

    // Assert
    EXPECT_NE(nullptr, map.get(storedName));
    EXPECT_EQ(nullptr, map.get(static_cast<const char *>(sameText)));
}

TEST(HashMapTest, KeysAreFoundByTheirHashCodeAndEqualsNotByTheirBytes)
{
    // 1. Arrange
    java::HashMap<ToleratedKey, int> map;

    // Action
    map.put(ToleratedKey(7, 1), 10);
    map.put(ToleratedKey(7, 2), 20);

    // Assert
    ASSERT_EQ(1, map.size());
    EXPECT_EQ(20, *map.get(ToleratedKey(7, 3)));
    // As in Java, `put` keeps the first key
    EXPECT_EQ(1, map.keySet().get(0).getNote());
}

// The expected orders of the following tests come from a JVM (JDK 17)

TEST(HashMapTest, IterationOrderIsTheOneOfTheJavaTable)
{
    // 1. Arrange
    const int keys[] = {100, 17, 33, 1, -5, 65536, 16, 49};
    const int expectedKeys[] = {16, 17, 33, 1, 65536, 49, 100, -5};
    const int expectedValues[] = {6, 1, 2, 3, 5, 7, 0, 4};
    const int expectedAfterResize[] = {1, 65536, 33, 100, -5, 200, 201, 202, 203, 204, 205, 16, 17, 49};
    java::HashMap<int, int> map;

    // Action
    for ( int i = 0; i < 8; i++ ) {
        map.put(keys[i], i);
    }

    // Assert
    expectElements(expectedKeys, 8, map.keySet());
    expectElements(expectedValues, 8, map.values());

    // Action
    map.remove(33);
    map.put(33, 99);
    for ( int key = 200; key < 206; key++ ) {
        map.put(key, key);
    }

    // Assert
    expectElements(expectedAfterResize, 14, map.keySet());
}

TEST(HashMapTest, LongKeysHaveTheHashOfJava)
{
    // 1. Arrange
    const long long keys[] = {(1LL << 32) | 2, (2LL << 32) | 1, 3, -1, -2, 1LL << 40};
    const long long expected[] = {-1, 1LL << 40, -2, (1LL << 32) | 2, (2LL << 32) | 1, 3};
    java::HashMap<long long, int> map;

    // Action
    for ( int i = 0; i < 6; i++ ) {
        map.put(keys[i], 0);
    }

    // Assert
    expectElements(expected, 6, map.keySet());
}

TEST(HashMapTest, CollidingKeysMakeATreeAndGoBackToAList)
{
    // 1. Arrange
    const int expectedInTree[] = {3, 0, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11};
    const int expectedAfterRemoving[] = {7, 3, 1, 2, 4, 6, 8, 9, 11};
    const int expectedInList[] = {7, 8, 9, 11};
    const int removedLast[] = {1, 2, 3, 4, 6};
    java::HashMap<java::String, int> map(64);

    // Action
    for ( int i = 0; i < 12; i++ ) {
        map.put(collidingKeyFor(i), i);
    }

    // Assert
    expectElements(expectedInTree, 12, map.values());

    // Action
    for ( int i = 0; i < 12; i += 5 ) {
        EXPECT_TRUE(map.remove(collidingKeyFor(i)).isPresent());
    }

    // Assert
    expectElements(expectedAfterRemoving, 9, map.values());

    // Action
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_TRUE(map.remove(collidingKeyFor(removedLast[i])).isPresent());
    }

    // Assert
    expectElements(expectedInList, 4, map.values());
    EXPECT_EQ(9, *map.get(collidingKeyFor(9)));
    EXPECT_FALSE(map.containsKey(collidingKeyFor(3)));
}

TEST(HashMapTest, NegativeCapacityThrows)
{
    // Action / Assert
    EXPECT_THROW((java::HashMap<int, int>(-1)), java::IllegalArgumentException);
}

TEST(HashMapTest, given_aSetWithCollisions_when_itsIteratorRemoves_then_noElementIsSkipped)
{
    // Arrange: twelve texts with the same hash, in a tree
    java::HashSet<java::String> set;
    for ( int i = 0; i < 12; i++ ) {
        java::String text;
        for ( int bit = 8; bit > 0; bit /= 2 ) {
            text += (i & bit) != 0 ? "BB" : "Aa";
        }
        set.add(text);
    }
    ASSERT_EQ(12, set.size());

    // Action
    int visited = 0;
    java::_HashSetIterator<java::String> iterator = set.iterator();
    while ( iterator.hasNext() ) {
        iterator.next();
        iterator.remove();
        visited++;
    }

    // Assert
    EXPECT_EQ(12, visited);
    EXPECT_TRUE(set.isEmpty());
    EXPECT_TRUE(set.add("AaAaAaAa"));
    EXPECT_TRUE(set.contains("AaAaAaAa"));
}
