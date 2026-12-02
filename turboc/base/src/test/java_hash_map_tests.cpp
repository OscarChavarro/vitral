#include "vsdk/toolkit/common/VSDK.h"
#include "VitralTest.h"

#include "java/lang/String.h"
#include "java/util/HashMap.h"

/*
Contract tests for `HashMap`, the C++ emulation of `java.util.HashMap`,
with the `String` keys used by the readers: insertion, replacement,
removal, growth, copies, and the identity semantics of raw C string keys
(which compare by address, so names must be stored as `String`).
*/

// C++ port note: file scope statics instead of an unnamed namespace

static String keyFor(int i)
{
    return String("key") + String::valueOf(i);
}

TEST(JavaHashMapTest, NewMapIsEmpty)
{
    HashMap<String, int> map;
    EXPECT_EQ(0, map.size());
    EXPECT_TRUE(map.isEmpty());
    EXPECT_EQ((int *)NULL, map.get(String("none")));
    EXPECT_FALSE(map.containsKey(String("none")));
}

TEST(JavaHashMapTest, PutGetReplaceAndRemove)
{
    HashMap<String, int> map;
    EXPECT_TRUE(map.put(String("one"), 1));
    EXPECT_TRUE(map.put(String("two"), 2));
    EXPECT_EQ(2, map.size());
    ASSERT_NE((int *)NULL, map.get(String("one")));
    EXPECT_EQ(1, *map.get(String("one")));

    EXPECT_TRUE(map.put(String("one"), 11));
    EXPECT_EQ(2, map.size());
    EXPECT_EQ(11, *map.get(String("one")));

    EXPECT_TRUE(map.remove(String("one")));
    EXPECT_FALSE(map.remove(String("one")));
    EXPECT_EQ(1, map.size());
    EXPECT_EQ((int *)NULL, map.get(String("one")));
    EXPECT_EQ(2, *map.get(String("two")));
}

TEST(JavaHashMapTest, GetGivesAWritableValue)
{
    HashMap<String, int> map;
    map.put(String("counter"), 0);
    int *value = map.get(String("counter"));
    ASSERT_NE((int *)NULL, value);
    *value = 5;
    EXPECT_EQ(5, *map.get(String("counter")));
}

TEST(JavaHashMapTest, EqualTextFromDistinctStringsFindsTheSameEntry)
{
    HashMap<String, int> map;
    char buffer[8] = {'v', 'e', 'r', 't', 'e', 'x', '\0', '\0'};
    map.put(String(buffer), 3);
    buffer[0] = 'V'; // The map keeps its own copy of the key
    EXPECT_EQ((int *)NULL, map.get(String(buffer)));
    ASSERT_NE((int *)NULL, map.get(String("vertex")));
    EXPECT_EQ(3, *map.get(String("vertex")));
}

TEST(JavaHashMapTest, ManyKeysSurviveRehashing)
{
    int i;
    HashMap<String, int> map;
    for ( i = 0; i < 5000; i++ ) {
        ASSERT_TRUE(map.put(keyFor(i), i));
    }
    EXPECT_EQ(5000, map.size());
    for ( i = 0; i < 5000; i++ ) {
        const int *value = map.get(keyFor(i));
        ASSERT_NE((const int *)NULL, value);
        EXPECT_EQ(i, *value);
    }
    for ( i = 0; i < 5000; i += 2 ) {
        EXPECT_TRUE(map.remove(keyFor(i)));
    }
    EXPECT_EQ(2500, map.size());
    EXPECT_FALSE(map.containsKey(keyFor(10)));
    EXPECT_TRUE(map.containsKey(keyFor(11)));
}

TEST(JavaHashMapTest, ClearKeepsTheMapUsable)
{
    HashMap<String, int> map;
    map.put(String("a"), 1);
    map.clear();
    EXPECT_TRUE(map.isEmpty());
    EXPECT_EQ((int *)NULL, map.get(String("a")));
    EXPECT_TRUE(map.put(String("b"), 2));
    EXPECT_EQ(2, *map.get(String("b")));
}

TEST(JavaHashMapTest, CopiesAreIndependent)
{
    HashMap<String, int> original;
    for ( int i = 0; i < 100; i++ ) {
        original.put(keyFor(i), i);
    }
    HashMap<String, int> copy(original);
    HashMap<String, int> assigned;
    assigned.put(String("other"), -1);
    assigned = original;
    *copy.get(keyFor(1)) = 1000;
    assigned.remove(keyFor(2));
    EXPECT_EQ(1, *original.get(keyFor(1)));
    EXPECT_EQ(1000, *copy.get(keyFor(1)));
    EXPECT_TRUE(original.containsKey(keyFor(2)));
    EXPECT_FALSE(assigned.containsKey(String("other")));
    EXPECT_EQ(100, copy.size());
    EXPECT_EQ(99, assigned.size());
}

TEST(JavaHashMapTest, TryGetAndGetOrDefault)
{
    HashMap<String, int> map;
    map.put(String("present"), 9);
    EXPECT_TRUE(map.containsKey(String("present")));
    EXPECT_EQ(9, *map.get(String("present")));
    EXPECT_FALSE(map.containsKey(String("absent")));
    EXPECT_EQ((int *)NULL, map.get(String("absent")));
    EXPECT_EQ(9, map.getOrDefault(String("present"), -1));
    EXPECT_EQ(-1, map.getOrDefault(String("absent"), -1));
}

TEST(JavaHashMapTest, PointerValuesAreNotOwnedByTheMap)
{
    int first = 1;
    int second = 2;
    HashMap<String, int *> map;
    map.put(String("first"), &first);
    map.put(String("second"), &second);
    EXPECT_EQ(&first, *map.get(String("first")));
    map.clear(); // Clearing does not touch the pointed objects
    EXPECT_EQ(1, first);
    EXPECT_EQ(2, second);
}

TEST(JavaHashMapTest, CStringKeysCompareByAddress)
{
    // Documented behaviour: a `const char *` key is an identity key, as an
    // object reference is in Java; text keys must be String
    const char *storedName = "name";
    char sameText[5] = {'n', 'a', 'm', 'e', '\0'};
    HashMap<const char *, int> map;
    map.put(storedName, 1);
    EXPECT_NE((int *)NULL, map.get(storedName));
    EXPECT_EQ((int *)NULL, map.get((const char *)sameText));
}

VITRAL_TEST_MAIN()
