#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"

/*
Contract tests for `HashMap`, the C++ emulation of `java.util.HashMap`,
with the `String` keys used by the readers: insertion, replacement,
removal, growth, copies, and the identity semantics of raw C string keys
(which compare by address, so names must be stored as `String`).
*/

static String keyFor(int i)
{
    return String("key") + String::valueOf(i);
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
    const BOOLEAN addedOne = map.put(String("one"), 1);
    const BOOLEAN addedTwo = map.put(String("two"), 2);

    // Assert
    EXPECT_TRUE(addedOne);
    EXPECT_TRUE(addedTwo);
    EXPECT_EQ(2, map.size());
    ASSERT_NE((int *)NULL, map.get(String("one")));
    EXPECT_EQ(1, *map.get(String("one")));

    // Action
    const BOOLEAN added = map.put(String("one"), 11);

    // Assert
    EXPECT_TRUE(added);
    EXPECT_EQ(2, map.size());
    EXPECT_EQ(11, *map.get(String("one")));

    // Action
    const BOOLEAN removed = map.remove(String("one"));
    const BOOLEAN removedAgain = map.remove(String("one"));

    // Assert
    EXPECT_TRUE(removed);
    EXPECT_FALSE(removedAgain);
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
        ASSERT_TRUE(map.put(keyFor(i), i));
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
        EXPECT_TRUE(map.remove(keyFor(i)));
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
    const BOOLEAN added = map.put(String("b"), 2);

    // Assert
    EXPECT_TRUE(added);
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
<<<<<<< Updated upstream:turboc/base/src/test/java/util/HashMapTest.cpp

    // Action
    const int present = map.getOrDefault(String("present"), -1);
    const int absent = map.getOrDefault(String("absent"), -1);

    // Assert
=======
>>>>>>> Stashed changes:turboc/base/src/test/java_hash_map_tests.cpp
    EXPECT_TRUE(map.containsKey(String("present")));
    EXPECT_EQ(9, *map.get(String("present")));
    EXPECT_FALSE(map.containsKey(String("absent")));
    EXPECT_EQ((int *)NULL, map.get(String("absent")));
<<<<<<< Updated upstream:turboc/base/src/test/java/util/HashMapTest.cpp
    EXPECT_EQ(9, present);
    EXPECT_EQ(-1, absent);
=======
    EXPECT_EQ(9, map.getOrDefault(String("present"), -1));
    EXPECT_EQ(-1, map.getOrDefault(String("absent"), -1));
>>>>>>> Stashed changes:turboc/base/src/test/java_hash_map_tests.cpp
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

VITRAL_TEST_MAIN()
