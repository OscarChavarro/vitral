#include <gtest/gtest.h>
#include "java/lang/ArrayIndexOutOfBoundsException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/String.h"
#include "java/util/ConcurrentModificationException.h"
#include "java/util/Date.h"
#include "java/util/HashMap.h"
#include "java/util/HashSet.h"
#include "java/util/LinkedHashMap.h"
#include "java/util/LinkedHashSet.h"
#include "java/util/Stack.h"
#include "java/util/TimSort.h"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"
#include "java/util/concurrent/atomic/LongAdder.h"
#include "java/util/regex/Pattern.h"
#include "java/util/regex/PatternSyntaxException.h"

// The expected values are the ones that JDK 17 gives

TEST(HashSetTest, given_numbers_when_iterating_then_theOrderIsTheOneOfJava)
{
    // Arrange
    const int expected[] = {289, 34, 323, 68, 102, 136, 170, 204, 238, 272, 17, 306, 51, 340, 85, 119, 153, 187, 221, 255};
    java::HashSet<int> set;

    // Action
    for ( int i = 20; i > 0; i-- ) {
        EXPECT_TRUE(set.add(i * 17));
    }

    // Assert
    int i = 0;
    java::_HashSetIterator<int> iterator = set.iterator();
    while ( iterator.hasNext() ) {
        ASSERT_LT(i, 20);
        EXPECT_EQ(expected[i++], iterator.next());
    }
    EXPECT_EQ(20, i);
    EXPECT_EQ(3570, set.hashCode());
    EXPECT_FALSE(set.add(17));
    EXPECT_TRUE(set.remove(17));
    EXPECT_FALSE(set.remove(17));
    EXPECT_FALSE(set.contains(17));
}

TEST(HashSetTest, given_anotherCollection_when_copying_then_theyAreEqual)
{
    // Arrange
    java::ArrayList<java::String> names;
    names.add("a");
    names.add("b");
    names.add("a");

    // Action
    java::HashSet<java::String> set(names);
    java::HashSet<java::String> other(set);

    // Assert
    EXPECT_EQ(2, set.size());
    EXPECT_TRUE(set.containsAll(names));
    EXPECT_TRUE(set.equals(other));
    EXPECT_FALSE(set.addAll(names));
    other.clear();
    EXPECT_FALSE(set.equals(other));
    EXPECT_THROW(java::HashSet<int>(-1L), java::IllegalArgumentException);
}

TEST(HashSetTest, given_anIterator_when_theSetChanges_then_concurrentModificationException)
{
    // Arrange
    java::HashSet<int> set;
    set.add(1);
    set.add(2);
    set.add(3);
    java::_HashSetIterator<int> iterator = set.iterator();

    // Action, Assert
    EXPECT_THROW(iterator.remove(), java::IllegalStateException);
    iterator.next();
    iterator.remove();
    EXPECT_EQ(2, set.size());
    EXPECT_EQ(2, iterator.next());
    set.add(9);
    EXPECT_THROW(iterator.next(), java::ConcurrentModificationException);
}

TEST(StackTest, given_elements_when_pushingAndPopping_then_theLastOneIsFirst)
{
    // Arrange
    java::Stack<int> stack;
    stack.push(1);
    stack.push(2);
    stack.push(1);

    // Action, Assert
    EXPECT_EQ(1, stack.search(1));
    EXPECT_EQ(2, stack.search(2));
    EXPECT_EQ(-1, stack.search(9));
    EXPECT_EQ(1, stack.peek());
    EXPECT_EQ(1, stack.pop());
    EXPECT_EQ(2, stack.size());
    EXPECT_THROW(stack.get(2), java::ArrayIndexOutOfBoundsException);
    stack.clear();
    EXPECT_TRUE(stack.empty());
    EXPECT_THROW(stack.pop(), java::EmptyStackException);
    EXPECT_THROW(stack.peek(), java::EmptyStackException);
}

static void
fillList(java::List<int> &list)
{
    list.add(3);
    list.add(4);
    EXPECT_EQ(3, list.set(0, 5));
    EXPECT_EQ(5, list.get(0));
    EXPECT_EQ(4, list.remove(1));
    EXPECT_EQ(1, list.size());
    EXPECT_TRUE(list.contains(5));
}

TEST(CollectionInterfacesTest, given_theLists_when_usedAsAList_then_theyBehaveTheSame)
{
    java::ArrayList<int> list;
    java::Stack<int> stack;
    fillList(list);
    fillList(stack);
}

static void
fillSet(java::Set<int> &set)
{
    EXPECT_TRUE(set.add(2));
    EXPECT_FALSE(set.add(2));
    EXPECT_TRUE(set.add(1));
    EXPECT_TRUE(set.remove(2));
    const java::Collection<int> &collection = set;
    EXPECT_FALSE(collection.isEmpty());
    ASSERT_EQ(1, collection.toArray().size());
    EXPECT_EQ(1, collection.toArray().get(0));
    set.clear();
    EXPECT_EQ(0, set.size());
}

TEST(CollectionInterfacesTest, given_theSets_when_usedAsASet_then_theyBehaveTheSame)
{
    java::HashSet<int> hashSet;
    java::LinkedHashSet<int> linkedSet;
    java::TreeSet<int> treeSet;
    fillSet(hashSet);
    fillSet(linkedSet);
    fillSet(treeSet);
}

static void
fillMap(java::Map<java::String, int> &map)
{
    EXPECT_TRUE(map.put("a", 1).isEmpty());
    EXPECT_EQ(1, map.put("a", 2).get());
    ASSERT_NE(nullptr, map.get("a"));
    EXPECT_EQ(2, *map.get("a"));
    EXPECT_TRUE(map.containsKey("a"));
    EXPECT_EQ(2, map.remove("a").get());
    EXPECT_TRUE(map.isEmpty());
}

TEST(CollectionInterfacesTest, given_theMaps_when_usedAsAMap_then_theyBehaveTheSame)
{
    java::HashMap<java::String, int> hashMap;
    java::LinkedHashMap<java::String, int> linkedMap;
    java::TreeMap<java::String, int> treeMap;
    fillMap(hashMap);
    fillMap(linkedMap);
    fillMap(treeMap);
}

class Unequal {
};

TEST(CollectionInterfacesTest, given_aTypeWithoutEquals_when_comparing_then_onlyTheSameObjectIsEqual)
{
    const Unequal a;
    const Unequal b;
    EXPECT_TRUE(java::Objects::equals(a, a));
    EXPECT_FALSE(java::Objects::equals(a, b));
}

TEST(TimSortTest, given_aComparatorThatIsNotConsistent_when_sorting_then_theOrderIsTheOneOfJava)
{
    // Arrange
    const int expected[] = {0, 47, 20, 53, 26, 37, 10, 6, 33, 60, 3, 30, 57, 43, 16, 12, 39, 9, 36, 63, 49, 22,
        56, 29, 2, 59, 50, 32, 5, 46, 23, 40, 19, 21, 48, 15, 42, 41, 14, 44, 17, 55, 28, 1, 58, 31, 4, 62, 35, 8,
        38, 11, 52, 25, 24, 18, 51, 61, 34, 7, 45, 27, 54, 13};
    java::ArrayList<int> list;
    for ( int i = 0; i < 64; i++ ) {
        list.add((i * 37) % 64);
    }

    // Action
    list.sort([](const int &p, const int &q) { return (p * 7 + q * 13) % 3 == 0 ? -1 : 1; });

    // Assert
    for ( int i = 0; i < 64; i++ ) {
        EXPECT_EQ(expected[i], list.get(i)) << i;
    }
}

TEST(TimSortTest, given_aPredicateAndAComparator_when_sorting_then_bothAreStableAndEqual)
{
    // Arrange: the tens are the order, and the units tell apart equal elements
    java::ArrayList<int> byPredicate;
    for ( int i = 0; i < 500; i++ ) {
        byPredicate.add((i * 7919 % 13) * 1000 + i);
    }
    java::ArrayList<int> byComparator(byPredicate);

    // Action
    byPredicate.sort([](const int &a, const int &b) { return a / 1000 < b / 1000; });
    byComparator.sort([](const int &a, const int &b) { return a / 1000 - b / 1000; });

    // Assert
    EXPECT_TRUE(byPredicate.equals(byComparator));
    for ( int i = 1; i < 500; i++ ) {
        EXPECT_LT(byPredicate.get(i - 1), byPredicate.get(i));
    }
}

TEST(DateTest, given_instants_when_comparingAndHashing_then_asInJava)
{
    const java::Date early(-5000000000LL);
    const java::Date late(1234567890123LL);
    EXPECT_TRUE(early.before(late));
    EXPECT_TRUE(late.after(early));
    EXPECT_EQ(-1, early.compareTo(late));
    EXPECT_EQ(0, early.compareTo(early));
    EXPECT_FALSE(early.equals(late));
    EXPECT_EQ(705032702, early.hashCode());
    EXPECT_EQ(1912276436, late.hashCode());
    EXPECT_GT(java::Date().getTime(), late.getTime());
}

TEST(LongAdderTest, given_additions_when_summing_then_theTotal)
{
    java::LongAdder adder;
    adder.add(5);
    adder.increment();
    adder.decrement();
    EXPECT_STREQ("5", adder.toString().c_str());
    EXPECT_EQ(5, adder.sumThenReset());
    EXPECT_EQ(0, adder.sum());
}

TEST(PatternSyntaxExceptionTest, given_anIndex_when_getMessage_then_aMarkBelowTheExpression)
{
    using java::util::regex::PatternSyntaxException;
    EXPECT_STREQ("d\nre", PatternSyntaxException("d", "re", -1).getMessage().c_str());
    EXPECT_STREQ("d near index 1\nre\n ^", PatternSyntaxException("d", "re", 1).getMessage().c_str());
    EXPECT_STREQ("d near index 2\nre", PatternSyntaxException("d", "re", 2).getMessage().c_str());
    EXPECT_THROW(java::util::regex::Pattern::compile("a(b"), PatternSyntaxException);
}
