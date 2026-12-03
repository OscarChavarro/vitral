#include <gtest/gtest.h>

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

namespace {

struct Point {
    int x;
    Point() : x(0) {}
    explicit Point(int inX) : x(inX) {}
    bool equals(const Point &other) const { return x == other.x; }
};

}

TEST(JdkObjectsTest, EqualsUsesEqualsMethodOrIdentity)
{
    EXPECT_TRUE(java::Objects::equals(java::String("a"), java::String("a")));
    EXPECT_FALSE(java::Objects::equals(java::String("a"), java::String("b")));
    EXPECT_TRUE(java::Objects::equals(Point(3), Point(3)));
    EXPECT_TRUE(java::Objects::equals(4, 4));
    int value = 1;
    int other = 1;
    EXPECT_TRUE(java::Objects::equals(&value, &value));
    EXPECT_FALSE(java::Objects::equals(&value, &other));
}

TEST(JdkArrayListApiTest, StringElementsAreComparedWithEquals)
{
    java::ArrayList<java::String> list;
    list.add("one");
    list.add("two");
    EXPECT_EQ(1, list.indexOf(java::String("two")));
    EXPECT_TRUE(list.contains(java::String("one")));
    EXPECT_TRUE(list.remove(java::String("one")));
    EXPECT_FALSE(list.remove(java::String("one")));
    EXPECT_EQ(1, list.size());
}

TEST(JdkArrayListApiTest, SortNullUsesCompareTo)
{
    java::ArrayList<java::String> list;
    list.add("pear");
    list.add("apple");
    list.add("fig");
    list.sort(nullptr);
    EXPECT_STREQ("apple", list.get(0).c_str());
    EXPECT_STREQ("fig", list.get(1).c_str());
    EXPECT_STREQ("pear", list.get(2).c_str());
}

TEST(JdkArrayListApiTest, SortWithComparatorAndLambda)
{
    class Descending : public java::Comparator<int> {
      public:
        int compare(const int &a, const int &b) const override { return b - a; }
    };
    java::ArrayList<int> list;
    list.add(2);
    list.add(5);
    list.add(1);
    list.sort(Descending());
    EXPECT_EQ(5, list.get(0));
    EXPECT_EQ(1, list.get(2));
    list.sort([](const int &a, const int &b) { return a - b; });
    EXPECT_EQ(1, list.get(0));
    EXPECT_EQ(5, list.get(2));
}

TEST(JdkCollectionsApiTest, SwapExchangesTwoPositions)
{
    java::ArrayList<int> list;
    list.add(1);
    list.add(2);
    list.add(3);
    java::Collections::swap(list, 0, 2);
    EXPECT_EQ(3, list.get(0));
    EXPECT_EQ(1, list.get(2));
}

TEST(JdkTreeSetApiTest, IteratorFirstLastAndCopyToList)
{
    java::TreeSet<long> set;
    set.add(30);
    set.add(10);
    set.add(20);
    EXPECT_EQ(10, set.first());
    EXPECT_EQ(30, set.last());
    java::Iterator<long> iterator = set.iterator();
    long expected = 10;
    while ( iterator.hasNext() ) {
        EXPECT_EQ(expected, iterator.next());
        expected += 10;
    }
    EXPECT_THROW(iterator.next(), java::NoSuchElementException);

    java::TreeSet<double> values;
    values.add(2.5);
    values.add(-1.0);
    java::ArrayList<double> list(values);
    ASSERT_EQ(2, list.size());
    EXPECT_EQ(-1.0, list.get(0));
    EXPECT_EQ(2.5, list.get(1));

    java::TreeSet<int> empty;
    EXPECT_THROW(empty.first(), java::NoSuchElementException);
}

TEST(JdkTreeMapApiTest, KeySetAndValuesFollowKeyOrder)
{
    java::TreeMap<java::String, int> map;
    map.put("b", 2);
    map.put("c", 3);
    map.put("a", 1);
    java::ArrayList<java::String> keys(map.keySet());
    java::ArrayList<int> values = map.values();
    ASSERT_EQ(3, keys.size());
    EXPECT_STREQ("a", keys.get(0).c_str());
    EXPECT_STREQ("c", keys.get(2).c_str());
    EXPECT_EQ(1, values.get(0));
    EXPECT_EQ(3, values.get(2));
    EXPECT_EQ(2, *map.get(java::String("b")));
}

TEST(JdkHashMapApiTest, StringKeysAreComparedWithEquals)
{
    java::HashMap<java::String, int> map;
    java::String key("key");
    map.put(key, 7);
    EXPECT_TRUE(map.containsKey(java::String("key")));
    EXPECT_EQ(7, *map.get(java::String("key")));
}

TEST(JdkQueuesApiTest, ArrayDequeGrowsFromBothEnds)
{
    java::ArrayDeque<int> stack;
    for ( int i = 0; i < 100; i++ ) {
        stack.push(i);
        ASSERT_EQ(i + 1, stack.size());
        ASSERT_EQ(i, stack.peekFirst());
        ASSERT_EQ(0, stack.peekLast());
    }
    for ( int i = 99; i >= 0; i-- ) {
        ASSERT_EQ(i, stack.pop());
    }
    EXPECT_TRUE(stack.isEmpty());

    java::ArrayDeque<int> deque;
    for ( int i = 1; i <= 100; i++ ) {
        deque.addFirst(-i);
        deque.addLast(i);
    }
    EXPECT_EQ(200, deque.size());
    for ( int i = 100; i >= 1; i-- ) {
        ASSERT_EQ(-i, deque.removeFirst());
        ASSERT_EQ(i, deque.removeLast());
    }
    EXPECT_TRUE(deque.isEmpty());
}

TEST(JdkQueuesApiTest, ArrayDequeCopiesWrappedElements)
{
    // After push the elements wrap around the end of the array
    java::ArrayDeque<int> original;
    original.addLast(3);
    original.push(2);
    original.push(1);

    java::ArrayDeque<int> copy(original);
    java::ArrayDeque<int> assigned;
    assigned.push(100);
    assigned = original;

    // The copies do not share storage with the original
    original.push(0);
    EXPECT_EQ(4, original.size());

    ASSERT_EQ(3, copy.size());
    ASSERT_EQ(3, assigned.size());
    for ( int i = 1; i <= 3; i++ ) {
        EXPECT_EQ(i, copy.pop());
        EXPECT_EQ(i, assigned.pop());
    }
    EXPECT_TRUE(copy.isEmpty());
    EXPECT_TRUE(assigned.isEmpty());

    // The copies keep working when they grow
    java::ArrayDeque<int> empty(copy);
    EXPECT_TRUE(empty.isEmpty());
    for ( int i = 0; i < 100; i++ ) {
        copy.push(i);
    }
    java::ArrayDeque<int> large(copy);
    for ( int i = 99; i >= 0; i-- ) {
        ASSERT_EQ(i, large.pop());
    }
}

namespace {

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

    bool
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

}

TEST(JdkQueuesApiTest, PriorityQueueGrowsReadingOnlyItsElements)
{
    SelfAwareElement::invalidReads = 0;
    java::PriorityQueue<SelfAwareElement> queue(1);
    for ( int i = 0; i < 101; i++ ) {
        queue.add(SelfAwareElement((i * 37) % 101));
        ASSERT_EQ(i + 1, queue.size());
    }
    EXPECT_EQ(0, SelfAwareElement::invalidReads);
    for ( int i = 0; i < 101; i++ ) {
        ASSERT_EQ(i, queue.poll().getValue());
    }
    EXPECT_EQ(0, queue.size());
}

TEST(JdkQueuesApiTest, ArrayDequeAndPriorityQueueIterators)
{
    java::ArrayDeque<int> deque;
    deque.addLast(2);
    deque.addFirst(1);
    deque.addLast(3);
    java::Iterator<int> dequeIterator = deque.iterator();
    int expected = 1;
    while ( dequeIterator.hasNext() ) {
        EXPECT_EQ(expected++, dequeIterator.next());
    }
    EXPECT_EQ(4, expected);

    java::PriorityQueue<int> queue;
    queue.add(5);
    queue.add(1);
    queue.add(3);
    java::Iterator<int> queueIterator = queue.iterator();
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
