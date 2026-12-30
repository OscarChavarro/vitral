#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "java/util/HashSet.h"

/*
Contract tests for `HashMap`, the C++ emulation of `java.util.HashMap`,
with the `String` keys used by the readers: insertion, replacement,
removal, growth, copies, and the identity semantics of raw C string keys
(which compare by address, so names must be stored as `String`), and the
iteration order of the table of JDK 17.
*/

static String keyFor(int i)
{
    return String("key") + String::valueOf(i);
}

/**
Text of 8 characters from "Aa" and "BB", which have the same hash: all the
texts of this function have it too.
*/
static String collidingKeyFor(int i)
{
    String key;
    for ( int bit = 3; bit >= 0; bit-- ) {
        key += ((i >> bit) & 1) == 0 ? "Aa" : "BB";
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
    BOOLEAN equals(const ToleratedKey &other) const { return id == other.id; }
    int hashCode() const { return id; }
    int getNote() const { return note; }
};

/** Equality of two keys (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const ToleratedKey &a, const ToleratedKey &b)
{
    return a.equals(b);
}

/** Hash of a key (see vsdkHashCode in Objects.h) */
inline long
vsdkHashCode(const ToleratedKey &value)
{
    return value.hashCode();
}

static void expectIntegers(const int *expected, long count, const ArrayList<int> &list)
{
    ASSERT_EQ(count, list.size());
    for ( long i = 0; i < count; i++ ) {
        EXPECT_EQ(expected[i], list.get(i));
    }
}

static void expectLongs(const long *expected, long count, const ArrayList<long> &list)
{
    ASSERT_EQ(count, list.size());
    for ( long i = 0; i < count; i++ ) {
        EXPECT_EQ(expected[i], list.get(i));
    }
}

TEST(HashMapTest, NewMapIsEmpty)
{
    // Action
    HashMap<String, int> map;

    // Assert
    EXPECT_EQ(0, map.size());
    EXPECT_TRUE(map.isEmpty());
    EXPECT_EQ((int *)NULL, map.get(String("none")));
    EXPECT_FALSE(map.containsKey(String("none")));
}

TEST(HashMapTest, PutGetReplaceAndRemove)
{
    // 1. Arrange
    HashMap<String, int> map;

    // Action
    const Optional<int> addedOne = map.put(String("one"), 1);
    const Optional<int> addedTwo = map.put(String("two"), 2);

    // Assert
    EXPECT_TRUE(addedOne.isEmpty());
    EXPECT_TRUE(addedTwo.isEmpty());
    EXPECT_EQ(2, map.size());
    ASSERT_NE((int *)NULL, map.get(String("one")));
    EXPECT_EQ(1, *map.get(String("one")));

    // Action
    const Optional<int> added = map.put(String("one"), 11);

    // Assert
    EXPECT_EQ(1, added.get());
    EXPECT_EQ(2, map.size());
    EXPECT_EQ(11, *map.get(String("one")));

    // Action
    const Optional<int> removed = map.remove(String("one"));
    const Optional<int> removedAgain = map.remove(String("one"));

    // Assert
    EXPECT_EQ(11, removed.get());
    EXPECT_TRUE(removedAgain.isEmpty());
    EXPECT_EQ(1, map.size());
    EXPECT_EQ((int *)NULL, map.get(String("one")));
    EXPECT_EQ(2, *map.get(String("two")));
}

TEST(HashMapTest, GetGivesAWritableValue)
{
    // 1. Arrange
    HashMap<String, int> map;
    map.put(String("counter"), 0);

    // Action
    int *value = map.get(String("counter"));

    // Assert
    ASSERT_NE((int *)NULL, value);

    // Action
    *value = 5;

    // Assert
    EXPECT_EQ(5, *map.get(String("counter")));
}

TEST(HashMapTest, EqualTextFromDistinctStringsFindsTheSameEntry)
{
    // 1. Arrange
    HashMap<String, int> map;
    char buffer[8] = {'v', 'e', 'r', 't', 'e', 'x', '\0', '\0'};

    // Action
    map.put(String(buffer), 3);
    buffer[0] = 'V'; // The map keeps its own copy of the key

    // Assert
    EXPECT_EQ((int *)NULL, map.get(String(buffer)));
    ASSERT_NE((int *)NULL, map.get(String("vertex")));
    EXPECT_EQ(3, *map.get(String("vertex")));
}

TEST(HashMapTest, ManyKeysSurviveRehashing)
{
    // 1. Arrange
    int i;
    HashMap<String, int> map;

    // Action / Assert
    for ( i = 0; i < 5000; i++ ) {
        ASSERT_FALSE(map.put(keyFor(i), i).isPresent());
    }

    // Assert
    EXPECT_EQ(5000, map.size());
    for ( i = 0; i < 5000; i++ ) {
        const int *value = map.get(keyFor(i));
        ASSERT_NE((const int *)NULL, value);
        EXPECT_EQ(i, *value);
    }

    // Action / Assert
    for ( i = 0; i < 5000; i += 2 ) {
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
    HashMap<String, int> map;
    map.put(String("a"), 1);

    // Action
    map.clear();

    // Assert
    EXPECT_TRUE(map.isEmpty());
    EXPECT_EQ((int *)NULL, map.get(String("a")));

    // Action
    const Optional<int> added = map.put(String("b"), 2);

    // Assert
    EXPECT_TRUE(added.isEmpty());
    EXPECT_EQ(2, *map.get(String("b")));
}

TEST(HashMapTest, CopiesAreIndependent)
{
    // 1. Arrange
    HashMap<String, int> original;
    for ( int i = 0; i < 100; i++ ) {
        original.put(keyFor(i), i);
    }

    // Action
    HashMap<String, int> copy(original);
    HashMap<String, int> assigned;
    assigned.put(String("other"), -1);
    assigned = original;
    *copy.get(keyFor(1)) = 1000;
    assigned.remove(keyFor(2));

    // Assert
    EXPECT_EQ(1, *original.get(keyFor(1)));
    EXPECT_EQ(1000, *copy.get(keyFor(1)));
    EXPECT_TRUE(original.containsKey(keyFor(2)));
    EXPECT_FALSE(assigned.containsKey(String("other")));
    EXPECT_EQ(100, copy.size());
    EXPECT_EQ(99, assigned.size());
}

TEST(HashMapTest, TryGetAndGetOrDefault)
{
    // 1. Arrange
    HashMap<String, int> map;
    map.put(String("present"), 9);

    // Action
    const int present = map.getOrDefault(String("present"), -1);
    const int absent = map.getOrDefault(String("absent"), -1);

    // Assert
    EXPECT_TRUE(map.containsKey(String("present")));
    EXPECT_EQ(9, *map.get(String("present")));
    EXPECT_FALSE(map.containsKey(String("absent")));
    EXPECT_EQ((int *)NULL, map.get(String("absent")));
    EXPECT_EQ(9, present);
    EXPECT_EQ(-1, absent);
}

TEST(HashMapTest, PointerValuesAreNotOwnedByTheMap)
{
    // 1. Arrange
    int first = 1;
    int second = 2;
    HashMap<String, int *> map;

    // Action
    map.put(String("first"), &first);
    map.put(String("second"), &second);

    // Assert
    EXPECT_EQ(&first, *map.get(String("first")));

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
    // object reference is in Java; text keys must be String
    const char *storedName = "name";
    char sameText[5] = {'n', 'a', 'm', 'e', '\0'};
    HashMap<const char *, int> map;

    // Action
    map.put(storedName, 1);

    // Assert
    EXPECT_NE((int *)NULL, map.get(storedName));
    EXPECT_EQ((int *)NULL, map.get((const char *)sameText));
}

TEST(HashMapTest, StringKeysAreComparedWithEquals)
{
    // 1. Arrange
    HashMap<String, int> map;
    String key("key");

    // Action
    map.put(key, 7);

    // Assert
    EXPECT_TRUE(map.containsKey(String("key")));
    EXPECT_EQ(7, *map.get(String("key")));
}

TEST(HashMapTest, KeysAreFoundByTheirHashCodeAndEqualsNotByTheirBytes)
{
    // 1. Arrange
    HashMap<ToleratedKey, int> map;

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
    const long keys[] = {100L, 17L, 33L, 1L, -5L, 65536L, 16L, 49L};
    const long expectedKeys[] = {16L, 17L, 33L, 1L, 65536L, 49L, 100L, -5L};
    const int expectedValues[] = {6, 1, 2, 3, 5, 7, 0, 4};
    const long expectedAfterResize[] =
        {1L, 65536L, 33L, 100L, -5L, 200L, 201L, 202L, 203L, 204L, 205L, 16L, 17L, 49L};
    HashMap<long, int> map;

    // Action
    int i;
    for ( i = 0; i < 8; i++ ) {
        map.put(keys[i], i);
    }

    // Assert
    expectLongs(expectedKeys, 8, map.keySet());
    expectIntegers(expectedValues, 8, map.values());

    // Action
    map.remove(33L);
    map.put(33L, 99);
    for ( long key = 200L; key < 206L; key++ ) {
        map.put(key, (int)key);
    }

    // Assert
    expectLongs(expectedAfterResize, 14, map.keySet());
}

#ifdef VSDK_HAS_LONG_LONG
TEST(HashMapTest, LongKeysHaveTheHashOfJava)
{
    // 1. Arrange
    const long long keys[] = {(1LL << 32) | 2, (2LL << 32) | 1, 3, -1, -2, 1LL << 40};
    const long long expected[] = {-1, 1LL << 40, -2, (1LL << 32) | 2, (2LL << 32) | 1, 3};
    HashMap<long long, int> map;

    // Action
    int i;
    for ( i = 0; i < 6; i++ ) {
        map.put(keys[i], 0);
    }

    // Assert
    const ArrayList<long long> found = map.keySet();
    ASSERT_EQ(6, found.size());
    for ( i = 0; i < 6; i++ ) {
        EXPECT_EQ(expected[i], found.get(i));
    }
}
#endif

TEST(HashMapTest, DoubleKeysTellSignedZerosApart)
{
    // 1. Arrange
    const int expectedValues[] = {2, 3, 1, 0, 5, 4};
    HashMap<double, int> map;

    // Action
    map.put(1.5, 0);
    map.put(-2.25, 1);
    map.put(0.0, 2);
    map.put(-0.0, 3);
    map.put(1.0e10, 4);
    map.put(3.0, 5);

    // Assert
    expectIntegers(expectedValues, 6, map.values());
}

TEST(HashMapTest, CollidingKeysMakeATreeAndGoBackToAList)
{
    // 1. Arrange
    const int expectedInTree[] = {3, 0, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11};
    const int expectedAfterRemoving[] = {7, 3, 1, 2, 4, 6, 8, 9, 11};
    const int expectedInList[] = {7, 8, 9, 11};
    const int removedLast[] = {1, 2, 3, 4, 6};
    HashMap<String, int> map(64);

    // Action
    int i;
    for ( i = 0; i < 12; i++ ) {
        map.put(collidingKeyFor(i), i);
    }

    // Assert
    expectIntegers(expectedInTree, 12, map.values());

    // Action
    for ( i = 0; i < 12; i += 5 ) {
        EXPECT_TRUE(map.remove(collidingKeyFor(i)).isPresent());
    }

    // Assert
    expectIntegers(expectedAfterRemoving, 9, map.values());

    // Action
    for ( i = 0; i < 5; i++ ) {
        EXPECT_TRUE(map.remove(collidingKeyFor(removedLast[i])).isPresent());
    }

    // Assert
    expectIntegers(expectedInList, 4, map.values());
    EXPECT_EQ(9, *map.get(collidingKeyFor(9)));
    EXPECT_FALSE(map.containsKey(collidingKeyFor(3)));
}

TEST(HashMapTest, NegativeCapacityThrows)
{
    // Action / Assert
    EXPECT_THROW((HashMap<int, int>(-1L)), IllegalArgumentException);
}

TEST(HashMapTest, given_aSetWithCollisions_when_itsIteratorRemoves_then_noElementIsSkipped)
{
    // Arrange: twelve texts with the same hash, in a tree
    HashSet<String> set;
    for ( int i = 0; i < 12; i++ ) {
        String text;
        for ( int bit = 8; bit > 0; bit /= 2 ) {
            text += (i & bit) != 0 ? "BB" : "Aa";
        }
        set.add(text);
    }
    ASSERT_EQ(12, set.size());

    // Action
    int visited = 0;
    _HashSetIterator<String> iterator = set.iterator();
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

VITRAL_TEST_MAIN()
