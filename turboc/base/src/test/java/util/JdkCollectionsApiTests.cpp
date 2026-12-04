#include "vsdk/toolkit/common/VSDK.h"
#include "VitralTest.h"

#include "java/lang/String.h"
#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "java/util/HashMap.h"
#include "java/util/Iterator.h"
#include "java/util/NoSuchElementException.h"
#include "java/util/Objects.h"
#include "java/util/PriorityQueue.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

/*
C++ port note: the conversions of cpp that need member templates are written
out: `ArrayList<T>(set.iterator())` for `ArrayList<T>(set)`, and
`list.sort(_NaturalOrderComparator<T>())` for `list.sort(nullptr)`. The
legacy compilers have no lambdas, and no local classes as template arguments.
*/

struct Point {
    int x;
    Point() : x(0) {}
    explicit Point(int inX) : x(inX) {}
    BOOLEAN equals(const Point &other) const { return x == other.x; }
};

inline BOOLEAN
vsdkEquals(const Point &a, const Point &b) {
    return a.equals(b);
}

class Descending : public Comparator<int> {
  public:
    int compare(const int &a, const int &b) const { return b - a; }
};

TEST(JdkObjectsTest, EqualsUsesEqualsMethodOrIdentity)
{
    EXPECT_TRUE(Objects<String>::equals(String("a"), String("a")));
    EXPECT_FALSE(Objects<String>::equals(String("a"), String("b")));
    EXPECT_TRUE(Objects<Point>::equals(Point(3), Point(3)));
    EXPECT_TRUE(Objects<int>::equals(4, 4));
    int value = 1;
    int other = 1;
    EXPECT_TRUE(Objects<int *>::equals(&value, &value));
    EXPECT_FALSE(Objects<int *>::equals(&value, &other));
}

TEST(JdkArrayListApiTest, StringElementsAreComparedWithEquals)
{
    ArrayList<String> list;
    list.add("one");
    list.add("two");
    EXPECT_EQ(1, list.indexOf(String("two")));
    EXPECT_TRUE(list.contains(String("one")));
    EXPECT_TRUE(list.remove(String("one")));
    EXPECT_FALSE(list.remove(String("one")));
    EXPECT_EQ(1, list.size());
}

TEST(JdkArrayListApiTest, SortInNaturalOrderUsesCompareTo)
{
    ArrayList<String> list;
    list.add("pear");
    list.add("apple");
    list.add("fig");
    list.sort(_NaturalOrderComparator<String>());
    EXPECT_STREQ("apple", list.get(0).c_str());
    EXPECT_STREQ("fig", list.get(1).c_str());
    EXPECT_STREQ("pear", list.get(2).c_str());
}

TEST(JdkArrayListApiTest, SortWithComparator)
{
    ArrayList<int> list;
    list.add(2);
    list.add(5);
    list.add(1);
    list.sort(Descending());
    EXPECT_EQ(5, list.get(0));
    EXPECT_EQ(1, list.get(2));
}

TEST(JdkCollectionsApiTest, SwapExchangesTwoPositions)
{
    ArrayList<int> list;
    list.add(1);
    list.add(2);
    list.add(3);
    Collections<int>::swap(list, 0, 2);
    EXPECT_EQ(3, list.get(0));
    EXPECT_EQ(1, list.get(2));
}

TEST(JdkTreeSetApiTest, IteratorFirstLastAndCopyToList)
{
    TreeSet<long> set;
    set.add(30);
    set.add(10);
    set.add(20);
    EXPECT_EQ(10, set.first());
    EXPECT_EQ(30, set.last());
    Iterator<long> iterator = set.iterator();
    long expected = 10;
    while ( iterator.hasNext() ) {
        EXPECT_EQ(expected, iterator.next());
        expected += 10;
    }
    EXPECT_THROW(iterator.next(), NoSuchElementException);

    TreeSet<double> values;
    values.add(2.5);
    values.add(-1.0);
    ArrayList<double> list(values.iterator());
    ASSERT_EQ(2, list.size());
    EXPECT_EQ(-1.0, list.get(0));
    EXPECT_EQ(2.5, list.get(1));

    TreeSet<int> empty;
    EXPECT_THROW(empty.first(), NoSuchElementException);
}

TEST(JdkTreeMapApiTest, KeySetAndValuesFollowKeyOrder)
{
    TreeMap<String, int> map;
    map.put("b", 2);
    map.put("c", 3);
    map.put("a", 1);
    TreeSet<String> keySet = map.keySet();
    ArrayList<String> keys(keySet.iterator());
    ArrayList<int> values = map.values();
    ASSERT_EQ(3, keys.size());
    EXPECT_STREQ("a", keys.get(0).c_str());
    EXPECT_STREQ("c", keys.get(2).c_str());
    EXPECT_EQ(1, values.get(0));
    EXPECT_EQ(3, values.get(2));
    EXPECT_EQ(2, *map.get(String("b")));
}

TEST(JdkHashMapApiTest, StringKeysAreComparedWithEquals)
{
    HashMap<String, int> map;
    String key("key");
    map.put(key, 7);
    EXPECT_TRUE(map.containsKey(String("key")));
    EXPECT_EQ(7, *map.get(String("key")));
}

TEST(JdkQueuesApiTest, ArrayDequeGrowsFromBothEnds)
{
    ArrayDeque<int> stack;
    int i;
    for ( i = 0; i < 100; i++ ) {
        stack.push(i);
        ASSERT_EQ(i + 1, stack.size());
        ASSERT_EQ(i, stack.peekFirst());
        ASSERT_EQ(0, stack.peekLast());
    }
    for ( i = 99; i >= 0; i-- ) {
        ASSERT_EQ(i, stack.pop());
    }
    EXPECT_TRUE(stack.isEmpty());

    ArrayDeque<int> deque;
    for ( i = 1; i <= 100; i++ ) {
        deque.addFirst(-i);
        deque.addLast(i);
    }
    EXPECT_EQ(200, deque.size());
    for ( i = 100; i >= 1; i-- ) {
        ASSERT_EQ(-i, deque.removeFirst());
        ASSERT_EQ(i, deque.removeLast());
    }
    EXPECT_TRUE(deque.isEmpty());
}

TEST(JdkQueuesApiTest, ArrayDequeCopiesWrappedElements)
{
    // After push the elements wrap around the end of the array
    ArrayDeque<int> original;
    original.addLast(3);
    original.push(2);
    original.push(1);

    ArrayDeque<int> copy(original);
    ArrayDeque<int> assigned;
    assigned.push(100);
    assigned = original;

    // The copies do not share storage with the original
    original.push(0);
    EXPECT_EQ(4, original.size());

    ASSERT_EQ(3, copy.size());
    ASSERT_EQ(3, assigned.size());
    int i;
    for ( i = 1; i <= 3; i++ ) {
        EXPECT_EQ(i, copy.pop());
        EXPECT_EQ(i, assigned.pop());
    }
    EXPECT_TRUE(copy.isEmpty());
    EXPECT_TRUE(assigned.isEmpty());

    // The copies keep working when they grow
    ArrayDeque<int> empty(copy);
    EXPECT_TRUE(empty.isEmpty());
    for ( i = 0; i < 100; i++ ) {
        copy.push(i);
    }
    ArrayDeque<int> large(copy);
    for ( i = 99; i >= 0; i-- ) {
        ASSERT_EQ(i, large.pop());
    }
}

// Knows its own address, so that reading memory where no element was
// constructed is detected
class SelfAwareElement {
  private:
    const SelfAwareElement *self;
    int value;

  public:
    static int invalidReads;

    SelfAwareElement(): self(this), value(0) {}
    explicit SelfAwareElement(int inValue): self(this), value(inValue) {}
    SelfAwareElement(const SelfAwareElement &other): self(this), value(other.value)
    {
        check(other);
    }

    SelfAwareElement &
    operator=(const SelfAwareElement &other)
    {
        check(other);
        value = other.value;
        return *this;
    }

    int
    getValue() const
    {
        return value;
    }

    BOOLEAN
    operator<(const SelfAwareElement &other) const
    {
        return value < other.value;
    }

    static void
    check(const SelfAwareElement &element)
    {
        if ( element.self != &element ) {
            invalidReads++;
        }
    }
};

int SelfAwareElement::invalidReads = 0;

TEST(JdkQueuesApiTest, PriorityQueueGrowsReadingOnlyItsElements)
{
    SelfAwareElement::invalidReads = 0;
    PriorityQueue<SelfAwareElement> queue(1);
    int i;
    for ( i = 0; i < 101; i++ ) {
        queue.add(SelfAwareElement((i * 37) % 101));
        ASSERT_EQ(i + 1, queue.size());
    }
    EXPECT_EQ(0, SelfAwareElement::invalidReads);
    for ( i = 0; i < 101; i++ ) {
        ASSERT_EQ(i, queue.poll().getValue());
    }
    EXPECT_EQ(0, queue.size());
}

TEST(JdkQueuesApiTest, ArrayDequeAndPriorityQueueIterators)
{
    ArrayDeque<int> deque;
    deque.addLast(2);
    deque.addFirst(1);
    deque.addLast(3);
    Iterator<int> dequeIterator = deque.iterator();
    int expected = 1;
    while ( dequeIterator.hasNext() ) {
        EXPECT_EQ(expected++, dequeIterator.next());
    }
    EXPECT_EQ(4, expected);

    PriorityQueue<int> queue;
    queue.add(5);
    queue.add(1);
    queue.add(3);
    Iterator<int> queueIterator = queue.iterator();
    int sum = 0;
    int count = 0;
    while ( queueIterator.hasNext() ) {
        sum += queueIterator.next();
        count++;
    }
    EXPECT_EQ(3, count);
    EXPECT_EQ(9, sum);
    EXPECT_EQ(1, queue.peek());
}

VITRAL_TEST_MAIN()
