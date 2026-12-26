#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

TEST(TreeMapTest, KeySetAndValuesFollowKeyOrder)
{
    // 1. Arrange
    TreeMap<String, int> map;
    map.put("b", 2);
    map.put("c", 3);
    map.put("a", 1);

    // Action
    TreeSet<String> keySet = map.keySet();
    ArrayList<String> keys(keySet.iterator());
    ArrayList<int> values = map.values();

    // Assert
    ASSERT_EQ(3, keys.size());
    EXPECT_STREQ("a", keys.get(0).c_str());
    EXPECT_STREQ("c", keys.get(2).c_str());
    EXPECT_EQ(1, values.get(0));
    EXPECT_EQ(3, values.get(2));
    EXPECT_EQ(2, *map.get(String("b")));
}

TEST(TreeMapTest, PutIfAbsentGivesThePreviousValueOrNull)
{
    // Arrange
    TreeMap<String, int> map;
    map.put("c", 3);

    // Action and assert: the answers of the JDK
    EXPECT_TRUE(map.putIfAbsent("b", 2) == NULL);
    ASSERT_TRUE(map.putIfAbsent("b", 9) != NULL);
    EXPECT_EQ(2, *map.putIfAbsent("b", 9));
    EXPECT_EQ(2, *map.get(String("b")));
    EXPECT_EQ(3, *map.putIfAbsent("c", 9));
    EXPECT_EQ(2, map.size());
}

TEST(TreeMapTest, PutIfAbsentReplacesANullValue)
{
    // Arrange
    int number = 7;
    /// BORROW: null; it owns nothing.
    int* none = NULL;
    TreeMap<int, int*> map;

    // Action and assert: the answers of the JDK
    EXPECT_TRUE(map.putIfAbsent(1, none) == NULL);
    EXPECT_TRUE(map.containsKey(1));
    EXPECT_TRUE(map.putIfAbsent(1, &number) == NULL);
    ASSERT_TRUE(map.putIfAbsent(1, none) != NULL);
    EXPECT_TRUE(*map.putIfAbsent(1, none) == &number);
    EXPECT_EQ(1, map.size());
}

VITRAL_TEST_MAIN()
