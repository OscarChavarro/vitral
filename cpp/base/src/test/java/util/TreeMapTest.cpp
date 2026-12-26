#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/PriorityQueue.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

TEST(TreeMapTest, KeySetAndValuesFollowKeyOrder)
{
    // 1. Arrange
    java::TreeMap<java::String, int> map;
    map.put("b", 2);
    map.put("c", 3);
    map.put("a", 1);

    // Action
    java::ArrayList<java::String> keys(map.keySet());
    java::ArrayList<int> values = map.values();

    // Assert
    ASSERT_EQ(3, keys.size());
    EXPECT_STREQ("a", keys.get(0).c_str());
    EXPECT_STREQ("c", keys.get(2).c_str());
    EXPECT_EQ(1, values.get(0));
    EXPECT_EQ(3, values.get(2));
    EXPECT_EQ(2, *map.get(java::String("b")));
}

TEST(TreeMapTest, PutIfAbsentGivesThePreviousValueOrNull)
{
    // Arrange
    java::TreeMap<java::String, int> map;
    map.put("c", 3);

    // Action and assert: the answers of the JDK
    EXPECT_TRUE(map.putIfAbsent("b", 2) == nullptr);
    ASSERT_NE(map.putIfAbsent("b", 9), nullptr);
    EXPECT_EQ(2, *map.putIfAbsent("b", 9));
    EXPECT_EQ(2, *map.get(java::String("b")));
    EXPECT_EQ(3, *map.putIfAbsent("c", 9));
    EXPECT_EQ(2, map.size());
}

TEST(TreeMapTest, PutIfAbsentReplacesANullValue)
{
    // Arrange
    int number = 7;
    /// BORROW: null; it owns nothing.
    int* none = nullptr;
    java::TreeMap<int, int*> map;

    // Action and assert: the answers of the JDK
    EXPECT_TRUE(map.putIfAbsent(1, none) == nullptr);
    EXPECT_TRUE(map.containsKey(1));
    EXPECT_TRUE(map.putIfAbsent(1, &number) == nullptr);
    ASSERT_NE(map.putIfAbsent(1, none), nullptr);
    EXPECT_TRUE(*map.putIfAbsent(1, none) == &number);
    EXPECT_EQ(1, map.size());
}
