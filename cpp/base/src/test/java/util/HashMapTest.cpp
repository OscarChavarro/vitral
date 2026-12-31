#include <cstring>

#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "java/util/HashSet.h"
#include "java/util/PriorityQueue.txx"
#include "java/util/Random.h"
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

namespace {

/**
Key with a chosen hash, and with the order of its number.
*/
class OrderedKey {
  private:
    int id;
    int hash;

  public:
    OrderedKey(): id(0), hash(0) {}
    OrderedKey(int inId, int inHash): id(inId), hash(inHash) {}
    bool equals(const OrderedKey &other) const { return id == other.id; }
    int hashCode() const { return hash; }
    int compareTo(const OrderedKey &other) const { return id < other.id ? -1 : (id > other.id ? 1 : 0); }
    int getId() const { return id; }
};

int hashFor(int id, int kind)
{
    switch ( kind ) {
      case 0:
        // All the same
        return 7;
      case 1:
        // The same bucket until the table grows
        return (id % 40) * 64;
      case 2:
        return (id % 3) * 1024 + id % 2;
      default:
        return (id % 9) * (1 << 20);
    }
}

void mix(unsigned int &digest, int value)
{
    digest = digest * 31 + static_cast<unsigned int>(value);
}

unsigned int digestOfKeys(const java::HashMap<OrderedKey, int> &map)
{
    unsigned int digest = 0;
    const java::ArrayList<OrderedKey> keys = map.keySet();
    for ( long i = 0; i < keys.size(); i++ ) {
        mix(digest, keys.get(i).getId());
    }
    return digest;
}

}

/// The digests are the ones of a program for JDK 17 with the same operations
TEST(HashMapTest, given_collidingKeysWithOrder_when_theMapGrowsAndShrinks_then_theOrderIsTheOneOfJava)
{
    const int digests[] = {1418274661, -1913149107, 149631631, 212106993};
    const long mapSizes[] = {71, 74, 71, 63};
    const long setSizes[] = {41, 44, 35, 33};
    const int digestsOfCopies[] = {1546762129, 1497244157, -2067783754, -2116200114};
    for ( int kind = 0; kind < 4; kind++ ) {
        // Arrange
        unsigned int digest = 0;
        java::Random random(kind);
        java::HashMap<OrderedKey, int> map;
        java::HashSet<OrderedKey> set;

        // Action
        for ( int step = 0; step < 6000; step++ ) {
            const int id = random.nextInt(300);
            const bool isAddition = random.nextInt(100) < ((step / 1000) % 2 == 0 ? 80 : 20);
            const OrderedKey key(id, hashFor(id, kind));
            if ( isAddition ) {
                map.put(key, step);
                set.add(key);
            }
            else {
                map.remove(key);
                set.remove(key);
            }
            if ( step % 500 == 499 ) {
                java::_HashSetIterator<OrderedKey> iterator = set.iterator();
                while ( iterator.hasNext() ) {
                    if ( iterator.next().getId() % 3 == step / 500 % 3 ) {
                        iterator.remove();
                    }
                }
            }
            if ( step % 10 == 0 ) {
                const java::ArrayList<OrderedKey> keys = map.keySet();
                for ( long i = 0; i < keys.size(); i++ ) {
                    mix(digest, keys.get(i).getId());
                }
                const java::ArrayList<int> values = map.values();
                for ( long i = 0; i < values.size(); i++ ) {
                    mix(digest, values.get(i));
                }
                java::_HashSetIterator<OrderedKey> iterator = set.iterator();
                while ( iterator.hasNext() ) {
                    mix(digest, iterator.next().getId());
                }
            }
        }
        const java::HashMap<OrderedKey, int> copy(map);
        java::HashMap<OrderedKey, int> assigned;
        assigned.put(OrderedKey(1, 1), 1);
        assigned = map;

        // Assert
        EXPECT_EQ(digests[kind], static_cast<int>(digest)) << kind;
        EXPECT_EQ(mapSizes[kind], map.size()) << kind;
        EXPECT_EQ(setSizes[kind], set.size()) << kind;
        EXPECT_EQ(digestsOfCopies[kind], static_cast<int>(digestOfKeys(copy))) << kind;
        EXPECT_EQ(digestsOfCopies[kind], static_cast<int>(digestOfKeys(assigned))) << kind;
    }
}

TEST(HashMapTest, given_collidingNumbers_when_iterating_then_theOrderIsTheOneOfJava)
{
    // Arrange
    java::HashMap<long long, int> longs;
    java::HashMap<double, int> doubles;
    java::Random random(9);

    // Action: the two halves of the bits have the same hash in all the keys
    for ( int i = 0; i < 200; i++ ) {
        long long high = random.nextInt(1000);
        longs.put((high << 32) | (high ^ 5), i);
        const long long top = 0x3FF00000LL + high;
        const long long bits = (top << 32) | (top ^ 5);
        double number;
        std::memcpy(&number, &bits, sizeof(number));
        doubles.put(number, i);
        if ( i % 3 == 0 ) {
            high = random.nextInt(1000);
            longs.remove((high << 32) | (high ^ 5));
        }
    }

    // Assert
    unsigned int digest = 0;
    const java::ArrayList<long long> keys = longs.keySet();
    for ( long i = 0; i < keys.size(); i++ ) {
        mix(digest, static_cast<int>(keys.get(i)));
    }
    EXPECT_EQ(360994512, static_cast<int>(digest));
    EXPECT_EQ(177, longs.size());
    digest = 0;
    const java::ArrayList<int> values = doubles.values();
    for ( long i = 0; i < values.size(); i++ ) {
        mix(digest, values.get(i));
    }
    EXPECT_EQ(-585296905, static_cast<int>(digest));
    EXPECT_EQ(184, doubles.size());
}

namespace {

/**
Key with the same hash as all the other ones and without order.
*/
class UnorderedKey {
  private:
    int id;

  public:
    UnorderedKey(): id(0) {}
    explicit UnorderedKey(int inId): id(inId) {}
    bool equals(const UnorderedKey &other) const { return id == other.id; }
    int hashCode() const { return 5; }
};

}

TEST(HashMapTest, given_collidingKeysWithoutOrder_when_lookingForThem_then_theyAreFound)
{
    // Arrange
    java::HashMap<UnorderedKey, int> map;

    // Action
    for ( int i = 0; i < 100; i++ ) {
        EXPECT_FALSE(map.put(UnorderedKey(i), i).isPresent());
    }
    for ( int i = 0; i < 100; i += 3 ) {
        EXPECT_EQ(i, map.remove(UnorderedKey(i)).get());
    }

    // Assert
    const java::HashMap<UnorderedKey, int> &constant = map;
    EXPECT_EQ(66, map.size());
    for ( int i = 0; i < 101; i++ ) {
        const int *value = constant.get(UnorderedKey(i));
        if ( i % 3 == 0 || i == 100 ) {
            EXPECT_EQ(nullptr, value) << i;
        }
        else {
            ASSERT_NE(nullptr, value) << i;
            EXPECT_EQ(i, *value);
        }
    }
}

TEST(HashMapTest, given_aMap_when_assignedToItselfOrFromAnEmptyOne_then_itsElements)
{
    // Arrange
    java::HashMap<int, int> map;
    map.put(1, 10);
    const java::HashMap<int, int> &same = map;
    const java::HashMap<int, int> empty;

    // Action, Assert
    map = same;
    EXPECT_EQ(1, map.size());
    EXPECT_EQ(10, map.getOrDefault(1, 0));
    map = empty;
    EXPECT_TRUE(map.isEmpty());
    EXPECT_EQ(nullptr, map.get(1));
    map.put(2, 20);
    EXPECT_EQ(20, *map.get(2));
}
