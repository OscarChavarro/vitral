#include <gtest/gtest.h>
#include "java/util/TreeMap.h"
#include "java/util/ArrayDeque.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "java/util/PriorityQueue.txx"
#include "java/util/TreeMap.txx"
#include "java/util/NoSuchElementException.h"
#include "java/util/StringTokenizer.h"
#include "java/util/TreeSet.h"
#include "java/util/TreeSet.txx"

TEST(JdkCollectionsApiTest, NCopiesGivesNEqualElements)
{
    // 1. Arrange: lengths around the powers of two, where the list is added
    // to itself, and between them
    const long lengths[] = {0, 1, 2, 3, 7, 8, 9, 1000, 1024, 1025};

    for ( int l = 0; l < 10; l++ ) {
        // Action
        const java::ArrayList<char> chars = java::Collections::nCopies(lengths[l], 'z');
        const java::ArrayList<java::String> texts = java::Collections::nCopies(lengths[l], java::String("sky"));

        // Assert
        ASSERT_EQ(lengths[l], chars.size());
        ASSERT_EQ(lengths[l], texts.size());
        for ( long i = 0; i < lengths[l]; i++ ) {
            EXPECT_EQ('z', chars.get(i));
            EXPECT_TRUE(texts.get(i).equals("sky"));
        }
    }
}

TEST(JdkCollectionsApiTest, NCopiesGivesAListThatCanBeModified)
{
    // 1. Arrange
    java::ArrayList<java::String> list = java::Collections::nCopies(3L, java::String("a"));

    // Action
    list.set(1, "b");
    list.add("c");

    // Assert
    ASSERT_EQ(4, list.size());
    EXPECT_TRUE(list.get(0).equals("a"));
    EXPECT_TRUE(list.get(1).equals("b"));
    EXPECT_TRUE(list.get(2).equals("a"));
}

TEST(JdkCollectionsApiTest, NCopiesOfANegativeLengthThrows)
{
    // Action and assert: as Java, IllegalArgumentException
    EXPECT_THROW(java::Collections::nCopies(-1L, 0), java::IllegalArgumentException);
}

TEST(JdkCollectionsApiTest, SwapExchangesTwoPositions)
{
    // 1. Arrange
    java::ArrayList<int> list;
    list.add(1);
    list.add(2);
    list.add(3);

    // Action
    java::Collections::swap(list, 0, 2);

    // Assert
    EXPECT_EQ(3, list.get(0));
    EXPECT_EQ(1, list.get(2));
}

TEST(JdkCollectionsApiTest, ReverseExchangesTheEnds)
{
    // 1. Arrange
    java::ArrayList<int> odd;
    java::ArrayList<int> even;
    java::ArrayList<int> empty;
    for ( int i = 0; i < 5; i++ ) {
        odd.add(i);
    }
    even.add(1);
    even.add(2);

    // Action
    java::Collections::reverse(odd);
    java::Collections::reverse(even);
    java::Collections::reverse(empty);

    // Assert
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_EQ(4 - i, odd.get(i));
    }
    EXPECT_EQ(2, even.get(0));
    EXPECT_EQ(1, even.get(1));
    EXPECT_EQ(0, empty.size());
}

TEST(JdkCollectionsApiTest, ListsAreEqualByTheirElements)
{
    // 1. Arrange
    java::ArrayList<int> first;
    java::ArrayList<int> second;
    first.add(1);
    first.add(2);
    second.add(1);

    // Action / Assert
    EXPECT_FALSE(first.equals(second));
    second.add(3);
    EXPECT_FALSE(first.equals(second));
    second.set(1, 2);
    EXPECT_TRUE(first.equals(second));
}

TEST(JdkCollectionsApiTest, CopyOfATreeSetIsIndependent)
{
    // 1. Arrange
    java::TreeSet<int> original;
    original.add(3);
    original.add(1);

    // Action
    java::TreeSet<int> copy(original);
    original.add(9);

    // Assert
    EXPECT_EQ(2, copy.size());
    EXPECT_EQ(3, copy.last());
    EXPECT_EQ(9, original.last());
    EXPECT_THROW(java::TreeSet<int>().last(), java::NoSuchElementException);
}

TEST(JdkCollectionsApiTest, TokenizerWithoutTokens)
{
    // 1. Arrange
    java::StringTokenizer tokenizer(" a,b ", " ,");

    // Action / Assert
    EXPECT_STREQ("a", tokenizer.nextToken().c_str());
    EXPECT_STREQ("b", tokenizer.nextToken().c_str());
    EXPECT_FALSE(tokenizer.hasMoreTokens());
    EXPECT_THROW(tokenizer.nextToken(), java::NoSuchElementException);
}

TEST(JdkCollectionsApiTest, EmptyDequeAndTokenizer)
{
    java::ArrayDeque<int> deque;
    EXPECT_THROW(deque.pop(), java::NoSuchElementException);
    EXPECT_THROW(deque.removeFirst(), java::NoSuchElementException);
    EXPECT_THROW(deque.removeLast(), java::NoSuchElementException);
    deque.push(5);
    EXPECT_EQ(5, deque.pop());
    EXPECT_EQ(0, deque.peekFirst());
    EXPECT_EQ(0, deque.peekLast());
    EXPECT_EQ(0, deque.size());
    java::StringTokenizer tokenizer(" ,", " ,");
    EXPECT_THROW(tokenizer.nextToken(), java::NoSuchElementException);
}

TEST(JdkCollectionsApiTest, TreeMapGivesThePreviousValue)
{
    java::TreeMap<int, int> map;
    EXPECT_TRUE(map.put(1, 10).isEmpty());
    EXPECT_EQ(10, map.put(1, 11).get());
    EXPECT_EQ(11, map.remove(1).get());
    EXPECT_TRUE(map.remove(1).isEmpty());
}

TEST(JdkCollectionsApiTest, given_aComparator_when_sortingThroughCollections_then_itsOrder)
{
    // Arrange
    java::ArrayList<int> list;
    list.add(1);
    list.add(3);
    list.add(2);

    // Action
    java::Collections::sort(list, [](const int &a, const int &b) { return b - a; });

    // Assert
    EXPECT_EQ(3, list.get(0));
    EXPECT_EQ(2, list.get(1));
    EXPECT_EQ(1, list.get(2));
}

TEST(JdkCollectionsApiTest, given_aText_when_tokenizing_then_theTokensBetweenTheDelimiters)
{
    // Arrange
    java::StringTokenizer tokenizer(";ab,;c", ",;");

    // Action, Assert
    EXPECT_TRUE(tokenizer.hasMoreTokens());
    EXPECT_STREQ("ab", tokenizer.nextToken().c_str());
    EXPECT_STREQ("c", tokenizer.nextToken().c_str());
    EXPECT_FALSE(tokenizer.hasMoreTokens());
    EXPECT_THROW(tokenizer.nextToken(), java::NoSuchElementException);
}

TEST(JdkCollectionsApiTest, given_treeSets_when_comparingAndAssigning_then_equalWithTheSameElements)
{
    // Arrange
    java::TreeSet<int> set;
    java::TreeSet<int> other;
    set.add(1);
    set.add(2);
    other.add(1);
    other.add(3);

    // Action, Assert
    EXPECT_FALSE(set.equals(other));
    other = set;
    EXPECT_TRUE(set.equals(other));
    other.remove(2);
    EXPECT_FALSE(set.equals(other));
    EXPECT_EQ(2, set.size());
}

TEST(JdkCollectionsApiTest, given_aTreeMap_when_getOrDefault_then_theValueOrTheDefault)
{
    java::TreeMap<int, int> map;
    map.put(1, 10);
    EXPECT_EQ(10, map.getOrDefault(1, 5));
    EXPECT_EQ(5, map.getOrDefault(2, 5));
}
