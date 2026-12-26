#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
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
    HashSet<int> set;

    // Action
    for ( int i = 20; i > 0; i-- ) {
        EXPECT_TRUE(set.add(i * 17));
    }

    // Assert
    int i = 0;
    _HashSetIterator<int> iterator = set.iterator();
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
    ArrayList<String> names;
    names.add("a");
    names.add("b");
    names.add("a");

    // Action
    HashSet<String> set(names);
    HashSet<String> other(set);

    // Assert
    EXPECT_EQ(2, set.size());
    EXPECT_TRUE(set.containsAll(names));
    EXPECT_TRUE(set.equals(other));
    EXPECT_FALSE(set.addAll(names));
    other.clear();
    EXPECT_FALSE(set.equals(other));
    EXPECT_THROW(HashSet<int> none(-1L), IllegalArgumentException);
}

TEST(HashSetTest, given_anIterator_when_theSetChanges_then_concurrentModificationException)
{
    // Arrange
    HashSet<int> set;
    set.add(1);
    set.add(2);
    set.add(3);
    _HashSetIterator<int> iterator = set.iterator();

    // Action, Assert
    EXPECT_THROW(iterator.remove(), IllegalStateException);
    iterator.next();
    iterator.remove();
    EXPECT_EQ(2, set.size());
    EXPECT_EQ(2, iterator.next());
    set.add(9);
    EXPECT_THROW(iterator.next(), ConcurrentModificationException);
}

TEST(StackTest, given_elements_when_pushingAndPopping_then_theLastOneIsFirst)
{
    // Arrange
    Stack<int> stack;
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
    EXPECT_THROW(stack.get(2), ArrayIndexOutOfBoundsException);
    stack.clear();
    EXPECT_TRUE(stack.empty());
    EXPECT_THROW(stack.pop(), EmptyStackException);
    EXPECT_THROW(stack.peek(), EmptyStackException);
}

TEST(CollectionInterfacesTest, given_aStack_when_usedAsAList_then_asInJava)
{
    Stack<int> stack;
    List<int> &list = stack;
    list.add(3);
    list.add(4);
    EXPECT_EQ(3, list.set(0, 5));
    EXPECT_EQ(5, list.get(0));
    EXPECT_EQ(4, list.remove(1));
    EXPECT_EQ(1, list.size());
    EXPECT_TRUE(list.contains(5));
}

static void
fillSet(Set<int> &set)
{
    EXPECT_TRUE(set.add(2));
    EXPECT_FALSE(set.add(2));
    EXPECT_TRUE(set.add(1));
    EXPECT_TRUE(set.remove(2));
    const Collection<int> &collection = set;
    EXPECT_FALSE(collection.isEmpty());
    ASSERT_EQ(1, collection.toArray().size());
    EXPECT_EQ(1, collection.toArray().get(0));
    set.clear();
    EXPECT_EQ(0, set.size());
}

TEST(CollectionInterfacesTest, given_theSets_when_usedAsASet_then_theyBehaveTheSame)
{
    HashSet<int> hashSet;
    LinkedHashSet<int> linkedSet;
    TreeSet<int> treeSet;
    fillSet(hashSet);
    fillSet(linkedSet);
    fillSet(treeSet);
}

static void
fillMap(Map<String, int> &map)
{
    EXPECT_TRUE(map.put("a", 1).isEmpty());
    EXPECT_EQ(1, map.put("a", 2).get());
    ASSERT_TRUE(map.get("a") != NULL);
    EXPECT_EQ(2, *map.get("a"));
    EXPECT_TRUE(map.containsKey("a"));
    EXPECT_EQ(2, map.remove("a").get());
    EXPECT_TRUE(map.isEmpty());
}

TEST(CollectionInterfacesTest, given_theMaps_when_usedAsAMap_then_theyBehaveTheSame)
{
    HashMap<String, int> hashMap;
    LinkedHashMap<String, int> linkedMap;
    TreeMap<String, int> treeMap;
    fillMap(hashMap);
    fillMap(linkedMap);
    fillMap(treeMap);
}

class InconsistentComparator : public Comparator<int> {
  public:
    virtual int compare(const int &p, const int &q) const { return (p * 7 + q * 13) % 3 == 0 ? -1 : 1; }
};

class ThousandsComparator : public Comparator<int> {
  public:
    virtual int compare(const int &a, const int &b) const { return a / 1000 - b / 1000; }
};

TEST(TimSortTest, given_aComparatorThatIsNotConsistent_when_sorting_then_theOrderIsTheOneOfJava)
{
    // Arrange
    const int expected[] = {0, 47, 20, 53, 26, 37, 10, 6, 33, 60, 3, 30, 57, 43, 16, 12, 39, 9, 36, 63, 49, 22,
        56, 29, 2, 59, 50, 32, 5, 46, 23, 40, 19, 21, 48, 15, 42, 41, 14, 44, 17, 55, 28, 1, 58, 31, 4, 62, 35, 8,
        38, 11, 52, 25, 24, 18, 51, 61, 34, 7, 45, 27, 54, 13};
    int elements[64];
    int i;
    for ( i = 0; i < 64; i++ ) {
        elements[i] = (i * 37) % 64;
    }

    // Action
    TimSort<int>::sort(elements, 0, 64, InconsistentComparator());

    // Assert
    for ( i = 0; i < 64; i++ ) {
        EXPECT_EQ(expected[i], elements[i]);
    }
}

TEST(TimSortTest, given_equalElements_when_sorting_then_itIsStable)
{
    // Arrange: the thousands are the order, and the units tell apart equal
    // elements
    int elements[500];
    int i;
    for ( i = 0; i < 500; i++ ) {
        elements[i] = (int)((long)i * 7919 % 13) * 1000 + i;
    }

    // Action
    TimSort<int>::sort(elements, 0, 500, ThousandsComparator());

    // Assert
    for ( i = 1; i < 500; i++ ) {
        EXPECT_LT(elements[i - 1], elements[i]);
    }
}

TEST(DateTest, given_instants_when_comparingAndHashing_then_asInJava)
{
    const Date early(-VSDK_LL(5000000000));
    const Date late(VSDK_LL(1234567890123));
    EXPECT_TRUE(early.before(late));
    EXPECT_TRUE(late.after(early));
    EXPECT_EQ(-1, early.compareTo(late));
    EXPECT_EQ(0, early.compareTo(early));
    EXPECT_FALSE(early.equals(late));
    EXPECT_EQ(705032702, early.hashCode());
    EXPECT_EQ(1912276436, late.hashCode());
    EXPECT_GT(Date().getTime(), late.getTime());
}

TEST(LongAdderTest, given_additions_when_summing_then_theTotal)
{
    LongAdder adder;
    adder.add(5);
    adder.increment();
    adder.decrement();
    EXPECT_STREQ("5", adder.toString().c_str());
    EXPECT_EQ(5, adder.sumThenReset());
    EXPECT_EQ(0, adder.sum());
}

TEST(PatternSyntaxExceptionTest, given_anIndex_when_getMessage_then_aMarkBelowTheExpression)
{
        EXPECT_STREQ("d\nre", PatternSyntaxException("d", "re", -1).getMessage().c_str());
    EXPECT_STREQ("d near index 1\nre\n ^", PatternSyntaxException("d", "re", 1).getMessage().c_str());
    EXPECT_STREQ("d near index 2\nre", PatternSyntaxException("d", "re", 2).getMessage().c_str());
    EXPECT_THROW(Pattern::compile("a(b"), PatternSyntaxException);
}

VITRAL_TEST_MAIN()
