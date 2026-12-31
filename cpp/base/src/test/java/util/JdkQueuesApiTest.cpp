#include <memory>

#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "java/util/Iterator.h"
#include "java/util/PriorityQueue.txx"
#include "java/util/Random.h"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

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

TEST(JdkQueuesApiTest, ArrayDequeGrowsFromBothEnds)
{
    // 1. Arrange
    java::ArrayDeque<int> stack;
    java::ArrayDeque<int> deque;

    // Action / Assert
    for ( int i = 0; i < 100; i++ ) {
        stack.push(i);
        ASSERT_EQ(i + 1, stack.size());
        ASSERT_EQ(i, stack.peekFirst());
        ASSERT_EQ(0, stack.peekLast());
    }
    for ( int i = 99; i >= 0; i-- ) {
        ASSERT_EQ(i, stack.pop());
    }

    // Assert
    EXPECT_TRUE(stack.isEmpty());

    // Action
    for ( int i = 1; i <= 100; i++ ) {
        deque.addFirst(-i);
        deque.addLast(i);
    }

    // Assert
    EXPECT_EQ(200, deque.size());

    // Action / Assert
    for ( int i = 100; i >= 1; i-- ) {
        ASSERT_EQ(-i, deque.removeFirst());
        ASSERT_EQ(i, deque.removeLast());
    }

    // Assert
    EXPECT_TRUE(deque.isEmpty());
}

TEST(JdkQueuesApiTest, ArrayDequeCopiesWrappedElements)
{
    // 1. Arrange
    // After push the elements wrap around the end of the array
    java::ArrayDeque<int> original;
    original.addLast(3);
    original.push(2);
    original.push(1);

    java::ArrayDeque<int> copy(original);
    java::ArrayDeque<int> assigned;
    assigned.push(100);
    assigned = original;

    // Action
    // The copies do not share storage with the original
    original.push(0);

    // Assert
    ASSERT_EQ(3, copy.size());
    ASSERT_EQ(3, assigned.size());
    EXPECT_EQ(4, original.size());

    // Action / Assert
    for ( int i = 1; i <= 3; i++ ) {
        EXPECT_EQ(i, copy.pop());
        EXPECT_EQ(i, assigned.pop());
    }

    // Assert
    EXPECT_TRUE(copy.isEmpty());
    EXPECT_TRUE(assigned.isEmpty());

    // Action
    // The copies keep working when they grow
    java::ArrayDeque<int> empty(copy);
    for ( int i = 0; i < 100; i++ ) {
        copy.push(i);
    }
    java::ArrayDeque<int> large(copy);

    // Assert
    EXPECT_TRUE(empty.isEmpty());
    for ( int i = 99; i >= 0; i-- ) {
        ASSERT_EQ(i, large.pop());
    }
}

TEST(JdkQueuesApiTest, PriorityQueueGrowsReadingOnlyItsElements)
{
    // 1. Arrange
    SelfAwareElement::invalidReads = 0;
    java::PriorityQueue<SelfAwareElement> queue(1);

    // Action / Assert
    for ( int i = 0; i < 101; i++ ) {
        queue.add(SelfAwareElement((i * 37) % 101));
        ASSERT_EQ(i + 1, queue.size());
    }

    // Assert
    EXPECT_EQ(0, SelfAwareElement::invalidReads);

    // Action / Assert
    for ( int i = 0; i < 101; i++ ) {
        ASSERT_EQ(i, queue.poll().getValue());
    }

    // Assert
    EXPECT_EQ(0, queue.size());
}

TEST(JdkQueuesApiTest, ArrayDequeAndPriorityQueueIterators)
{
    // 1. Arrange
    java::ArrayDeque<int> deque;
    deque.addLast(2);
    deque.addFirst(1);
    deque.addLast(3);
    int expected = 1;
    java::PriorityQueue<int> queue;
    queue.add(5);
    queue.add(1);
    queue.add(3);
    java::Iterator<int> queueIterator = queue.iterator();
    int sum = 0;
    int count = 0;

    // Action
    java::Iterator<int> dequeIterator = deque.iterator();
    while ( queueIterator.hasNext() ) {
        sum += queueIterator.next();
        count++;
    }
    const int peeked = queue.peek();

    // Action / Assert
    while ( dequeIterator.hasNext() ) {
        EXPECT_EQ(expected++, dequeIterator.next());
    }

    // Assert
    EXPECT_EQ(4, expected);
    EXPECT_EQ(3, count);
    EXPECT_EQ(9, sum);
    EXPECT_EQ(1, peeked);
}

/// Java gives null for an empty queue; C++ gives the default value
TEST(JdkQueuesApiTest, PriorityQueueLimits)
{
    // 1. Arrange
    java::PriorityQueue<int> queue(1);

    // Action / Assert
    EXPECT_THROW(java::PriorityQueue<int>(0), java::IllegalArgumentException);
    EXPECT_THROW(java::PriorityQueue<int>(-1), java::IllegalArgumentException);
    EXPECT_EQ(0, queue.peek());
    EXPECT_EQ(0, queue.poll());
    EXPECT_EQ(0, queue.size());
    for ( int i = 30; i > 0; i-- ) {
        EXPECT_TRUE(queue.add(i));
    }
    for ( int i = 1; i <= 30; i++ ) {
        EXPECT_EQ(i, queue.poll());
    }
}

/// The last element of the heap, 5, has to go towards the root
TEST(JdkQueuesApiTest, given_aPriorityQueue_when_removingAnElement_then_theOthersKeepTheOrder)
{
    // Arrange
    const int elements[] = {16, 3, 28, 6, 8, 4, 5};
    const int expected[] = {3, 4, 5, 6, 8, 28};
    java::PriorityQueue<int> queue;
    for ( int i = 0; i < 7; i++ ) {
        queue.add(elements[i]);
    }

    // Action
    const bool removed = queue.remove(16);

    // Assert
    EXPECT_TRUE(removed);
    EXPECT_FALSE(queue.remove(16));
    ASSERT_EQ(6, queue.size());
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(expected[i], queue.poll());
    }
}

TEST(JdkQueuesApiTest, given_decimals_when_polling_then_theyHaveTheOrderOfDoubleCompareTo)
{
    // Arrange
    java::PriorityQueue<double> queue;

    // Action
    queue.add(+java::Double::NaN);
    queue.add(0.0);
    queue.add(-0.0);
    queue.add(-1.0);

    // Assert
    EXPECT_EQ(-1.0, queue.poll());
    EXPECT_EQ(0, java::Double::compare(-0.0, queue.poll()));
    EXPECT_EQ(0, java::Double::compare(0.0, queue.poll()));
    EXPECT_TRUE(java::Double::isNaN(queue.poll()));
}

/// The digest is the one of a program for JDK 17 with the same operations
TEST(JdkQueuesApiTest, given_randomOperations_when_iteratingAPriorityQueue_then_theHeapIsTheOneOfJava)
{
    // Arrange
    unsigned int digest = 0;
    const auto mix = [&digest](int value) { digest = digest * 31 + static_cast<unsigned int>(value); };
    java::PriorityQueue<int> queue;
    java::Random random(3);

    // Action
    for ( int i = 0; i < 3000; i++ ) {
        const int value = random.nextInt(50);
        switch ( random.nextInt(6) ) {
          case 0:
          case 1:
          case 2:
            queue.offer(value);
            break;
          case 3:
            mix(queue.remove(value) ? 1 : 0);
            break;
          case 4:
            mix(queue.poll());
            break;
          default:
            if ( i % 7 == 0 ) {
                mix(queue.removeIf([value](const int &element) { return element % 5 == value % 5; }) ? 1 : 0);
            }
            mix(queue.contains(value) ? 1 : 0);
            break;
        }
        if ( i % 10 == 0 ) {
            queue.forEach(mix);
        }
    }

    // Assert
    EXPECT_EQ(1462122891, static_cast<int>(digest));
    EXPECT_EQ(39, queue.size());
}

TEST(JdkQueuesApiTest, given_aPriorityQueue_when_toArrayAndClear_then_itsElementsAndNone)
{
    // Arrange
    java::PriorityQueue<int> queue;
    queue.add(5);
    queue.add(1);
    queue.add(3);
    int target[4] = {0, 0, 0, 7};

    // Action
    const std::unique_ptr<int[]> elements(queue.toArray());
    const int *result = queue.toArray(target);
    queue.clear();

    // Assert
    const int expected[] = {1, 5, 3, 7};
    EXPECT_EQ(target, result);
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_EQ(expected[i], target[i]);
    }
    for ( int i = 0; i < 3; i++ ) {
        EXPECT_EQ(expected[i], elements[i]);
    }
    EXPECT_EQ(0, queue.size());
    EXPECT_FALSE(queue.contains(1));
}

TEST(JdkQueuesApiTest, given_aDequeWithACapacity_when_pollingAndClearing_then_theDefaultValueAtTheEnd)
{
    // Arrange
    java::ArrayDeque<int> deque(40);
    for ( int i = 1; i <= 100; i++ ) {
        deque.addLast(i);
    }

    // Action, Assert
    EXPECT_EQ(1, deque.pollFirst());
    EXPECT_EQ(100, deque.pollLast());
    EXPECT_EQ(98, deque.size());
    deque.clear();
    EXPECT_TRUE(deque.isEmpty());
    EXPECT_EQ(0, deque.pollFirst());
    EXPECT_EQ(0, deque.pollLast());
    deque.addFirst(8);
    EXPECT_EQ(8, deque.pollLast());
}
