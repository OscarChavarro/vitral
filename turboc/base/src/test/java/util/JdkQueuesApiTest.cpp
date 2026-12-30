#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "java/util/Iterator.h"
#include "java/util/PriorityQueue.txx"

// The legacy compilers have no local classes as template arguments, so the
// element class of the tests is at file scope

TEST(JdkQueuesApiTest, ArrayDequeGrowsFromBothEnds)
{
    // 1. Arrange
    ArrayDeque<int> stack;
    int i;

    // Action / Assert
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
}

TEST(JdkQueuesApiTest, ArrayDequeKeepsTheOrderOfBothEnds)
{
    // 1. Arrange
    int i;
    ArrayDeque<int> deque;

    // Action
    for ( i = 1; i <= 100; i++ ) {
        deque.addFirst(-i);
        deque.addLast(i);
    }

    // Assert
    EXPECT_EQ(200, deque.size());
    for ( i = 100; i >= 1; i-- ) {
        ASSERT_EQ(-i, deque.removeFirst());
        ASSERT_EQ(i, deque.removeLast());
    }
    EXPECT_TRUE(deque.isEmpty());
}

TEST(JdkQueuesApiTest, ArrayDequeCopiesWrappedElements)
{
    // 1. Arrange
    // After push the elements wrap around the end of the array
    ArrayDeque<int> original;
    original.addLast(3);
    original.push(2);
    original.push(1);

    // Action
    ArrayDeque<int> copy(original);
    ArrayDeque<int> assigned;
    assigned.push(100);
    assigned = original;

    // The copies do not share storage with the original
    original.push(0);

    // Assert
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

    // Action
    // The copies keep working when they grow
    ArrayDeque<int> empty(copy);

    // Assert
    EXPECT_TRUE(empty.isEmpty());

    // Action
    for ( i = 0; i < 100; i++ ) {
        copy.push(i);
    }
    ArrayDeque<int> large(copy);

    // Assert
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
    // 1. Arrange
    SelfAwareElement::invalidReads = 0;
    PriorityQueue<SelfAwareElement> queue(1);
    int i;

    // Action / Assert
    for ( i = 0; i < 101; i++ ) {
        queue.add(SelfAwareElement((i * 37) % 101));
        ASSERT_EQ(i + 1, queue.size());
    }

    // Assert
    EXPECT_EQ(0, SelfAwareElement::invalidReads);
    for ( i = 0; i < 101; i++ ) {
        ASSERT_EQ(i, queue.poll().getValue());
    }
    EXPECT_EQ(0, queue.size());
}

TEST(JdkQueuesApiTest, ArrayDequeAndPriorityQueueIterators)
{
    // 1. Arrange
    ArrayDeque<int> deque;
    deque.addLast(2);
    deque.addFirst(1);
    deque.addLast(3);
    PriorityQueue<int> queue;
    queue.add(5);
    queue.add(1);
    queue.add(3);
    Iterator<int> dequeIterator = deque.iterator();

    // Action / Assert
    int expected = 1;
    while ( dequeIterator.hasNext() ) {
        EXPECT_EQ(expected++, dequeIterator.next());
    }
    EXPECT_EQ(4, expected);

    // Action
    Iterator<int> queueIterator = queue.iterator();
    int sum = 0;
    int count = 0;
    while ( queueIterator.hasNext() ) {
        sum += queueIterator.next();
        count++;
    }

    // Assert
    EXPECT_EQ(3, count);
    EXPECT_EQ(9, sum);
    EXPECT_EQ(1, queue.peek());
}

/// The last element of the heap, 5, has to go towards the root
TEST(JdkQueuesApiTest, given_aPriorityQueue_when_removingAnElement_then_theOthersKeepTheOrder)
{
    // Arrange
    const int elements[] = {16, 3, 28, 6, 8, 4, 5};
    const int expected[] = {3, 4, 5, 6, 8, 28};
    PriorityQueue<int> queue;
    for ( int i = 0; i < 7; i++ ) {
        queue.add(elements[i]);
    }

    // Action
    const BOOLEAN removed = queue.remove(16);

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
    PriorityQueue<double> queue;

    // Action
    queue.add(+Double::NaN);
    queue.add(0.0);
    queue.add(-0.0);
    queue.add(-1.0);

    // Assert
    EXPECT_EQ(-1.0, queue.poll());
    EXPECT_EQ(0, Double::compare(-0.0, queue.poll()));
    EXPECT_EQ(0, Double::compare(0.0, queue.poll()));
    EXPECT_TRUE(Double::isNaN(queue.poll()));
}

VITRAL_TEST_MAIN()
