#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/PriorityQueue.txx"
#include "java/util/Random.h"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

/**
@return the black entries of the ways from `nodeRef` down, or -1 when the part
of the tree below it breaks a rule of the red-black trees
*/
/// ARENA: `nodeRef`, `parentRef`: entry of a map and the one above it, or null.
static int
blackHeight(const java::_TreeMapNode *nodeRef, const java::_TreeMapNode *parentRef)
{
    if ( nodeRef == nullptr ) {
        return 0;
    }
    const int left = blackHeight(nodeRef->getChild(true), nodeRef);
    const int right = blackHeight(nodeRef->getChild(false), nodeRef);
    const bool isWrongRed = nodeRef->isRed() && (parentRef == nullptr || parentRef->isRed());
    if ( left < 0 || left != right || nodeRef->getParent() != parentRef || isWrongRed ) {
        return -1;
    }
    return nodeRef->isRed() ? left : left + 1;
}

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

TEST(TreeMapTest, given_decimalKeys_when_putting_then_theyHaveTheOrderOfDoubleCompareTo)
{
    // Arrange
    const double nan = java::Double::NaN;
    java::TreeMap<double, int> map;

    // Action
    map.put(0.0, 1);
    map.put(-0.0, 2);
    map.put(nan, 3);
    map.put(1.0, 4);
    map.put(nan, 5);

    // Assert
    java::ArrayList<int> values = map.values();
    ASSERT_EQ(4, values.size());
    EXPECT_EQ(2, values.get(0));
    EXPECT_EQ(1, values.get(1));
    EXPECT_EQ(4, values.get(2));
    EXPECT_EQ(5, values.get(3));
    EXPECT_FALSE(map.containsKey(2.0));
    map.remove(nan);
    EXPECT_FALSE(map.containsKey(nan));
    EXPECT_EQ(3, map.size());
}

TEST(TreeMapTest, given_randomOperations_when_applied_then_theTreeIsBalancedAndHasTheSameKeys)
{
    // Arrange: `expected` has the value of each key, or 0 when it is not in the map
    const int keyCount = 150;
    int expected[keyCount] = {};
    long expectedSize = 0;
    java::Random random(42);
    java::TreeMap<int, int> map;

    for ( int i = 1; i <= 6000; i++ ) {
        // The map grows, and then goes empty
        const int key = random.nextInt(keyCount);
        const bool isPut = random.nextInt(10) < (i <= 3000 ? 7 : 2);

        // Act
        java::Optional<int> previous = isPut ? map.put(key, i) : map.remove(key);

        // Assert
        ASSERT_EQ(expected[key] != 0, previous.isPresent());
        if ( previous.isPresent() ) {
            ASSERT_EQ(expected[key], previous.get());
        }
        expectedSize += (isPut ? 1 : 0) - (previous.isPresent() ? 1 : 0);
        expected[key] = isPut ? i : 0;
        ASSERT_EQ(expectedSize, map.size());
        ASSERT_GE(blackHeight(map._getTree().getRoot(), nullptr), 0);
        if ( i % 100 == 0 ) {
            const java::ArrayList<int> keys = map.keySet().toArray();
            const java::ArrayList<int> values = map.values();
            long index = 0;
            for ( int k = 0; k < keyCount; k++ ) {
                ASSERT_EQ(expected[k] != 0, map.containsKey(k));
                if ( expected[k] != 0 ) {
                    ASSERT_EQ(k, keys.get(index));
                    ASSERT_EQ(expected[k], values.get(index));
                    index++;
                }
            }
            ASSERT_EQ(index, keys.size());
        }
    }
}

TEST(TreeMapTest, given_aCopy_when_theMapChanges_then_theCopyAndTheAddressesOfTheValuesDoNot)
{
    // Arrange
    java::TreeMap<int, int> map;
    for ( int key = 0; key < 100; key++ ) {
        map.put(key, 10 * key);
    }
    const java::TreeMap<int, int> copy(map);
    /// BORROW: value of `map`; valid until its key is removed.
    const int *valueRef = map.get(37);

    // Act: every entry but one goes out
    for ( int key = 0; key < 100; key++ ) {
        if ( key != 37 ) {
            map.remove(key);
        }
    }

    // Assert
    EXPECT_EQ(1, map.size());
    EXPECT_TRUE(map.get(37) == valueRef);
    EXPECT_EQ(370, *valueRef);
    EXPECT_EQ(100, copy.size());
    EXPECT_EQ(990, *copy.get(99));
    EXPECT_GE(blackHeight(copy._getTree().getRoot(), nullptr), 0);
    map = copy;
    EXPECT_EQ(100, map.size());
    map.clear();
    EXPECT_TRUE(map.isEmpty());
    EXPECT_TRUE(map.get(37) == nullptr);
    EXPECT_FALSE(map.put(5, 1).isPresent());
    EXPECT_EQ(1, map.size());
}
