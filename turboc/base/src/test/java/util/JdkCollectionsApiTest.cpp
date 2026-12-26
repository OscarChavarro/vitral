#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/TreeMap.h"
#include "java/util/StringTokenizer.h"
#include "java/util/NoSuchElementException.h"
#include "java/util/ArrayDeque.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"

/*
C++ port note: without exceptions (`VSDK_WITHOUT_EXCEPTIONS`, Turbo C++ 3.0)
a negative length reports the IllegalArgumentException and ends the
program, so `EXPECT_THROW` does not run its statement there and counts the
expectation as skipped (see VitralTest.h).
*/

TEST(JdkCollectionsApiTest, NCopiesGivesNEqualElements)
{
    // 1. Arrange: lengths around the powers of two, where the list is added
    // to itself, and between them
    const long lengths[] = {0, 1, 2, 3, 7, 8, 9, 1000, 1024, 1025};
    const String sky("sky");
    int l;
    long i;

    for ( l = 0; l < 10; l++ ) {
        // Action
        const ArrayList<char> chars = Collections<char>::nCopies(lengths[l], 'z');
        const ArrayList<String> texts = Collections<String>::nCopies(lengths[l], sky);

        // Assert
        ASSERT_EQ(lengths[l], chars.size());
        ASSERT_EQ(lengths[l], texts.size());
        for ( i = 0; i < lengths[l]; i++ ) {
            EXPECT_EQ('z', chars.get(i));
            EXPECT_TRUE(texts.get(i).equals("sky"));
        }
    }
}

TEST(JdkCollectionsApiTest, NCopiesGivesAListThatCanBeModified)
{
    // 1. Arrange
    const String a("a");
    ArrayList<String> list = Collections<String>::nCopies(3L, a);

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
    EXPECT_THROW(Collections<int>::nCopies(-1L, 0), IllegalArgumentException);
}

TEST(JdkCollectionsApiTest, SwapExchangesTwoPositions)
{
    // 1. Arrange
    ArrayList<int> list;
    list.add(1);
    list.add(2);
    list.add(3);

    // Action
    Collections<int>::swap(list, 0, 2);

    // Assert
    EXPECT_EQ(3, list.get(0));
    EXPECT_EQ(1, list.get(2));
}

TEST(JdkCollectionsApiTest, EmptyDequeAndTokenizer)
{
    ArrayDeque<int> deque;
    EXPECT_THROW(deque.pop(), NoSuchElementException);
    EXPECT_THROW(deque.removeFirst(), NoSuchElementException);
    EXPECT_THROW(deque.removeLast(), NoSuchElementException);
    deque.push(5);
    EXPECT_EQ(5, deque.pop());
    EXPECT_EQ(0, deque.peekFirst());
    EXPECT_EQ(0, deque.peekLast());
    EXPECT_EQ(0, deque.size());
    StringTokenizer tokenizer(" ,", " ,");
    EXPECT_THROW(tokenizer.nextToken(), NoSuchElementException);
}

TEST(JdkCollectionsApiTest, TreeMapGivesThePreviousValue)
{
    TreeMap<int, int> map;
    EXPECT_TRUE(map.put(1, 10).isEmpty());
    EXPECT_EQ(10, map.put(1, 11).get());
    EXPECT_EQ(11, map.remove(1).get());
    EXPECT_TRUE(map.remove(1).isEmpty());
}

VITRAL_TEST_MAIN()
