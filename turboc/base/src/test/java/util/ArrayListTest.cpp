#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/String.h"
#include "java/lang/UnsupportedOperationException.h"
#include "java/util/ArrayList.txx"
#include "java/util/Comparator.h"
#include "java/util/Iterator.h"
#include "java/util/NoSuchElementException.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

/*
Contract tests for `ArrayList`, the C++ emulation of
`java.util.ArrayList`: positional insertion and removal (with the Java
bounds checks), growth from the empty default state, value semantics of
copies for element types that own memory, and the writable element
references the hot loops of the toolkit use.

C++ port note: without exceptions (`VSDK_WITHOUT_EXCEPTIONS`, Turbo C++ 3.0)
an out of range index reports the IndexOutOfBoundsException and ends the
program, so `EXPECT_THROW` does not run its statement there and counts the
expectation as skipped (see VitralTest.h). The cpp case
`MovesTransferTheStorage` is not ported: the legacy compilers have no rvalue
references, and this ArrayList has no move operations.
*/

/** Element that owns heap memory and counts its live instances. */
class OwningItem {
private:
    int *value;

public:
    static int liveInstances;

    OwningItem() : value(new int(0)) { liveInstances++; }
    explicit OwningItem(int v) : value(new int(v)) { liveInstances++; }
    OwningItem(const OwningItem &other) : value(new int(*other.value))
    {
        liveInstances++;
    }
    OwningItem &operator=(const OwningItem &other)
    {
        if ( this != &other ) {
            *value = *other.value;
        }
        return *this;
    }
    ~OwningItem()
    {
        delete value;
        liveInstances--;
    }

    int get() const { return *value; }
    void set(int v) { *value = v; }
    BOOLEAN operator==(const OwningItem &other) const
    {
        return *value == *other.value;
    }
};

int OwningItem::liveInstances = 0;

/** Equality of the elements of ArrayList (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const OwningItem &a, const OwningItem &b)
{
    return a == b;
}

static ArrayList<int> listOf(int count)
{
    ArrayList<int> list;
    for ( int i = 0; i < count; i++ ) {
        list.add(i);
    }
    return list;
}

/**
C++ port note: the less-than functor of the cpp test, as the Comparator
that ArrayList::sort takes here.
*/
class OrderByKey : public Comparator<String> {
public:
    virtual int compare(const String &a, const String &b) const
    {
        if ( a.charAt(0) < b.charAt(0) ) {
            return -1;
        }
        if ( b.charAt(0) < a.charAt(0) ) {
            return 1;
        }
        return 0;
    }
};

TEST(ArrayListTest, DefaultListIsEmptyAndGrowsOnAdd)
{
    // Action
    int i;
    ArrayList<int> list;

    // Assert
    EXPECT_EQ(0, list.size());
    EXPECT_TRUE(list.isEmpty());
    EXPECT_EQ((int *)NULL, ArrayListStorage<int>::data(list));

    // Action / Assert
    for ( i = 0; i < 1000; i++ ) {
        EXPECT_TRUE(list.add(i));
    }

    // Assert
    ASSERT_EQ(1000, list.size());
    for ( i = 0; i < 1000; i++ ) {
        EXPECT_EQ(i, list.get(i));
    }
}

TEST(ArrayListTest, AddAtIndexOnEmptyListInsertsTheFirstElement)
{
    // 1. Arrange
    // A default list has no storage: add(0, e) must allocate it before any
    // access
    ArrayList<int> list;

    // Action
    list.add(0, 7);

    // Assert
    ASSERT_EQ(1, list.size());
    EXPECT_EQ(7, list.get(0));
}

TEST(ArrayListTest, AddAtIndexShiftsTheFollowingElements)
{
    // 1. Arrange
    ArrayList<int> list = listOf(3); // 0 1 2

    // Action
    list.add(0, 10);                 // 10 0 1 2
    list.add(2, 20);                 // 10 0 20 1 2
    list.add(list.size(), 30);       // 10 0 20 1 2 30

    // Assert
    const int expected[] = {10, 0, 20, 1, 2, 30};
    ASSERT_EQ(6, list.size());
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(expected[i], list.get(i));
    }
}

TEST(ArrayListTest, RepeatedAddFirstReversesTheInsertionOrder)
{
    // 1. Arrange
    // As Java 21 `List.addFirst`, across several growths of the storage
    int i;
    ArrayList<int> list;

    // Action
    for ( i = 0; i < 100; i++ ) {
        list.add(0, i);
    }

    // Assert
    ASSERT_EQ(100, list.size());
    for ( i = 0; i < 100; i++ ) {
        EXPECT_EQ(99 - i, list.get(i));
    }
}

TEST(ArrayListTest, AddAtIndexOutOfRangeThrowsAndKeepsTheList)
{
    // 1. Arrange
    ArrayList<int> list = listOf(3);
    ArrayList<int> empty;

    // Action / Assert
    EXPECT_THROW(list.add(-1, 5), IndexOutOfBoundsException);
    EXPECT_THROW(list.add(4, 5), IndexOutOfBoundsException);
    EXPECT_THROW(empty.add(1, 5), IndexOutOfBoundsException);

    // Assert
    ASSERT_EQ(3, list.size());
    EXPECT_EQ(0, list.get(0));
    EXPECT_EQ(2, list.get(2));
    EXPECT_EQ(0, empty.size());
}

TEST(ArrayListTest, RemoveAtIndexShiftsAndChecksBounds)
{
    // 1. Arrange
    ArrayList<int> list = listOf(5); // 0 1 2 3 4

    // Action
    list.remove(0L);                 // 1 2 3 4
    list.remove(2L);                 // 1 2 4

    // Assert
    ASSERT_EQ(3, list.size());
    EXPECT_EQ(1, list.get(0));
    EXPECT_EQ(2, list.get(1));
    EXPECT_EQ(4, list.get(2));

    // Action / Assert
    EXPECT_THROW(list.remove(-1L), IndexOutOfBoundsException);
    EXPECT_THROW(list.remove(3L), IndexOutOfBoundsException);

    // Assert
    EXPECT_EQ(3, list.size());
}

TEST(ArrayListTest, RemoveElementRemovesTheFirstEqualOne)
{
    // 1. Arrange
    ArrayList<String> list;
    list.add("a");
    list.add("b");
    list.add("a");

    // Action
    list.remove(String("a"));

    // Assert
    ASSERT_EQ(2, list.size());
    EXPECT_TRUE(list.get(0).equals("b"));
    EXPECT_TRUE(list.get(1).equals("a"));

    // Action
    list.remove(String("missing"));

    // Assert
    EXPECT_EQ(2, list.size());
}

TEST(ArrayListTest, SetIndexOfAndContains)
{
    // 1. Arrange
    ArrayList<int> list = listOf(4);

    // Action
    list.set(2, 42);
    const int indexOfPresent = list.indexOf(42);
    const int indexOfReplaced = list.indexOf(2);
    const BOOLEAN containsPresent = list.contains(3);
    const BOOLEAN containsMissing = list.contains(7);

    // Assert
    EXPECT_EQ(2, indexOfPresent);
    EXPECT_EQ(-1, indexOfReplaced);
    EXPECT_TRUE(containsPresent);
    EXPECT_FALSE(containsMissing);
}

TEST(ArrayListTest, ClearKeepsTheListUsable)
{
    // 1. Arrange
    ArrayList<String> list;
    list.add("first");
    list.add("second");

    // Action
    list.clear();

    // Assert
    EXPECT_TRUE(list.isEmpty());

    // Action
    list.add("third");

    // Assert
    ASSERT_EQ(1, list.size());
    EXPECT_TRUE(list.get(0).equals("third"));
}

TEST(ArrayListTest, OperatorBracketGivesAWritableReference)
{
    // 1. Arrange
    ArrayList<OwningItem> list;
    list.add(OwningItem(1));
    list.add(OwningItem(2));

    // Action
    list.get(1).set(20);
    OwningItem &first = list.get(0);
    first.set(10);

    // Assert
    EXPECT_EQ(10, list.get(0).get());
    EXPECT_EQ(20, list.get(1).get());
    const ArrayList<OwningItem> &view = list;
    EXPECT_EQ(20, view.get(1).get());
}

TEST(ArrayListTest, CopiesAreIndependentForOwningElements)
{
    // 1. Arrange
    const int before = OwningItem::liveInstances;
    {
        ArrayList<OwningItem> original;
        for ( int i = 0; i < 25; i++ ) {
            original.add(OwningItem(i));
        }

        // Action
        ArrayList<OwningItem> copy(original);
        ArrayList<OwningItem> assigned;
        assigned.add(OwningItem(-1));
        assigned = original;
        copy.get(0).set(100);
        assigned.get(1).set(200);

        // Assert
        EXPECT_EQ(0, original.get(0).get());
        EXPECT_EQ(1, original.get(1).get());
        EXPECT_EQ(100, copy.get(0).get());
        EXPECT_EQ(200, assigned.get(1).get());
        EXPECT_EQ(25, copy.size());
        EXPECT_EQ(25, assigned.size());

        // Action
        // Self-assignment keeps the content (through a reference, so that
        // the compiler does not warn on the explicit self-assignment)
        ArrayList<OwningItem>& sameList = assigned;
        assigned = sameList;

        // Assert
        EXPECT_EQ(25, assigned.size());
        EXPECT_EQ(200, assigned.get(1).get());
    }
    EXPECT_EQ(before, OwningItem::liveInstances);
}

TEST(ArrayListTest, StringElementsKeepTheirOwnCopies)
{
    // 1. Arrange
    ArrayList<String> list;
    String text("name");

    // Action
    list.add(text);
    text = "changed";
    list.add(0, text);

    // Assert
    ASSERT_EQ(2, list.size());
    EXPECT_TRUE(list.get(0).equals("changed"));
    EXPECT_TRUE(list.get(1).equals("name"));
}

TEST(ArrayListTest, AddAllAppendsAndHandlesSelf)
{
    // 1. Arrange
    ArrayList<int> list = listOf(3);

    // Action
    list.addAll(list);

    // Assert
    ASSERT_EQ(6, list.size());
    EXPECT_EQ(2, list.get(5));
    EXPECT_TRUE(list.equals(list));
}

TEST(ArrayListTest, AddAllKeepsTheOrderGrowsAndCopiesItselfRepeatedly)
{
    // 1. Arrange: chars, whose stores may change any memory
    ArrayList<char> list;
    list.add('a');
    list.add('b');
    list.add('c');
    ArrayList<char> other;
    int i;
    for ( i = 0; i < 1000; i++ ) {
        other.add((char)('0' + i % 10));
    }
    const ArrayList<char> empty;

    // Action
    const BOOLEAN changedByOther = list.addAll(other);
    const BOOLEAN changedByEmpty = list.addAll(empty);
    ArrayList<char> doubled;
    doubled.add('x');
    doubled.add('y');
    doubled.add('z');
    for ( i = 0; i < 5; i++ ) {
        doubled.addAll(doubled);
    }

    // Assert
    EXPECT_TRUE(changedByOther);
    EXPECT_FALSE(changedByEmpty);
    ASSERT_EQ(1003, list.size());
    EXPECT_EQ('c', list.get(2));
    for ( i = 0; i < 1000; i++ ) {
        EXPECT_EQ((char)('0' + i % 10), list.get(3 + i));
    }
    ASSERT_EQ(96, doubled.size());
    for ( i = 0; i < 96; i++ ) {
        EXPECT_EQ((char)('x' + i % 3), doubled.get(i));
    }
}

TEST(ArrayListTest, AddAllAtAnIndexInsertsInOrderGrowsAndCopiesItself)
{
    // 1. Arrange
    ArrayList<int> list = listOf(3);
    ArrayList<int> other;
    other.add(8);
    other.add(9);
    const ArrayList<int> empty;
    ArrayList<int> itself = listOf(3);

    // Action
    const BOOLEAN changedInside = list.addAll(1, other);
    const BOOLEAN changedAtStart = list.addAll(0, other);
    const BOOLEAN changedAtEnd = list.addAll(list.size(), other);
    const BOOLEAN changedByEmpty = list.addAll(2, empty);
    const BOOLEAN changedByItself = itself.addAll(1, itself);

    // Assert: the results of JDK 17
    const int expected[] = {8, 9, 0, 8, 9, 1, 2, 8, 9};
    const int expectedItself[] = {0, 0, 1, 2, 1, 2};
    EXPECT_TRUE(changedInside);
    EXPECT_TRUE(changedAtStart);
    EXPECT_TRUE(changedAtEnd);
    EXPECT_FALSE(changedByEmpty);
    EXPECT_TRUE(changedByItself);
    ASSERT_EQ(9, list.size());
    int i;
    for ( i = 0; i < 9; i++ ) {
        EXPECT_EQ(expected[i], list.get(i));
    }
    ASSERT_EQ(6, itself.size());
    for ( i = 0; i < 6; i++ ) {
        EXPECT_EQ(expectedItself[i], itself.get(i));
    }
}

TEST(ArrayListTest, AddAllOutOfRangeThrowsAndLeavesTheListUnchanged)
{
    // 1. Arrange
    ArrayList<int> list = listOf(3);
    const ArrayList<int> empty;
    String before;
    String after;

    // Action
    try {
        list.addAll(-1, list);
    }
    catch ( const IndexOutOfBoundsException &e ) {
        before = e.getMessage();
    }
    try {
        list.addAll(4, empty);
    }
    catch ( const IndexOutOfBoundsException &e ) {
        after = e.getMessage();
    }

    // Assert
    EXPECT_STREQ("Index: -1, Size: 3", before.c_str());
    EXPECT_STREQ("Index: 4, Size: 3", after.c_str());
    EXPECT_EQ(3, list.size());
}

TEST(ArrayListTest, AddAllOfStringsCopiesEachElement)
{
    // 1. Arrange
    ArrayList<String> list;
    list.add("first");
    ArrayList<String> other;
    other.add("second");

    // Action
    list.addAll(other);
    list.addAll(list);
    other.set(0, "changed");

    // Assert
    ASSERT_EQ(4, list.size());
    EXPECT_TRUE(list.get(1).equals("second"));
    EXPECT_TRUE(list.get(2).equals("first"));
    EXPECT_TRUE(list.get(3).equals("second"));
}

TEST(ArrayListTest, SortIsStable)
{
    // 1. Arrange
    ArrayList<String> list;
    list.add("b1");
    list.add("a1");
    list.add("b2");
    list.add("a2");

    // Action
    list.sort(OrderByKey());

    // Assert
    const char *expected[] = {"a1", "a2", "b1", "b2"};
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_TRUE(list.get(i).equals(expected[i]));
    }
}

TEST(ArrayListTest, IteratorVisitsTheElementsInOrder)
{
    // 1. Arrange
    ArrayList<int> list = listOf(5);
    Iterator<int> iterator = list.iterator();
    int sum = 0;
    int expected = 0;

    // Action / Assert
    while ( iterator.hasNext() ) {
        int value = iterator.next();
        EXPECT_EQ(expected++, value);
        sum += value;
    }
    EXPECT_EQ(10, sum);
    EXPECT_THROW(iterator.next(), NoSuchElementException);
    EXPECT_THROW(iterator.remove(), UnsupportedOperationException);
}

/*
C++ port note: `list.sort(_NaturalOrderComparator<T>())` stands for the
`list.sort(nullptr)` of cpp, which needs a member template. The legacy
compilers have no lambdas, and no local classes as template arguments, so the
comparator is at file scope.
*/

class Descending : public Comparator<int> {
  public:
    int compare(const int &a, const int &b) const { return b - a; }
};

TEST(ArrayListTest, StringElementsAreComparedWithEquals)
{
    // 1. Arrange
    ArrayList<String> list;
    list.add("one");
    list.add("two");

    // Action
    const int index = list.indexOf(String("two"));
    const BOOLEAN contained = list.contains(String("one"));
    const BOOLEAN removed = list.remove(String("one"));
    const BOOLEAN removedAgain = list.remove(String("one"));

    // Assert
    EXPECT_EQ(1, index);
    EXPECT_TRUE(contained);
    EXPECT_TRUE(removed);
    EXPECT_FALSE(removedAgain);
    EXPECT_EQ(1, list.size());
}

TEST(ArrayListTest, SortInNaturalOrderUsesCompareTo)
{
    // 1. Arrange
    ArrayList<String> list;
    list.add("pear");
    list.add("apple");
    list.add("fig");

    // Action
    list.sort(_NaturalOrderComparator<String>());

    // Assert
    EXPECT_STREQ("apple", list.get(0).c_str());
    EXPECT_STREQ("fig", list.get(1).c_str());
    EXPECT_STREQ("pear", list.get(2).c_str());
}

TEST(ArrayListTest, SortWithComparator)
{
    // 1. Arrange
    ArrayList<int> list;
    list.add(2);
    list.add(5);
    list.add(1);

    // Action
    list.sort(Descending());

    // Assert
    EXPECT_EQ(5, list.get(0));
    EXPECT_EQ(1, list.get(2));
}

TEST(ArrayListTest, GetAndSetCheckTheirIndex)
{
    // 1. Arrange
    ArrayList<int> list = listOf(3);
    const ArrayList<int> &constantList = list;
    ArrayList<int> empty;

    // Action / Assert
    EXPECT_THROW(list.get(-1), IndexOutOfBoundsException);
    EXPECT_THROW(list.get(3), IndexOutOfBoundsException);
    EXPECT_THROW(constantList.get(3), IndexOutOfBoundsException);
    EXPECT_THROW(list.set(3, 5), IndexOutOfBoundsException);
    EXPECT_THROW(list.set(-1, 5), IndexOutOfBoundsException);
    EXPECT_THROW(empty.get(0), IndexOutOfBoundsException);

    // Assert
    EXPECT_EQ(3, list.size());
}

#ifndef VSDK_WITHOUT_EXCEPTIONS
TEST(ArrayListTest, OutOfBoundsMessagesAreTheOnesOfJava)
{
    // 1. Arrange
    ArrayList<int> list = listOf(3);
    String getMessage;
    String addMessage;

    // Action
    try {
        list.get(5);
    }
    catch ( const IndexOutOfBoundsException &e ) {
        getMessage = e.getMessage();
    }
    try {
        list.add(5, 0);
    }
    catch ( const IndexOutOfBoundsException &e ) {
        addMessage = e.getMessage();
    }

    // Assert
    EXPECT_STREQ("Index 5 out of bounds for length 3", getMessage.c_str());
    EXPECT_STREQ("Index: 5, Size: 3", addMessage.c_str());
}
#endif

TEST(ArrayListTest, SetAndRemoveGiveThePreviousElement)
{
    // 1. Arrange
    ArrayList<String> list;
    list.add(String("a"));
    list.add(String("b"));

    // Action
    const String replaced = list.set(1, String("c"));
    const String removed = list.remove(0L);

    // Assert
    EXPECT_STREQ("b", replaced.c_str());
    EXPECT_STREQ("a", removed.c_str());
    ASSERT_EQ(1, list.size());
    EXPECT_STREQ("c", list.get(0).c_str());
}

TEST(ArrayListTest, NegativeCapacityThrows)
{
    // Action / Assert
    EXPECT_THROW(ArrayList<int>(-1L), IllegalArgumentException);
}

VITRAL_TEST_MAIN()
