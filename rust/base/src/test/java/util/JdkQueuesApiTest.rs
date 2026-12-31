use vitral_base::java::lang::Comparable;
use vitral_base::java::util::{ArrayDeque, Iterator, PriorityQueue};

/// Without `Clone`: the queue only moves it.
struct Element {
    value: i32,
}

impl Comparable for Element {
    fn compareTo(&self, other: &Self) -> i32 {
        self.value - other.value
    }
}

#[test]
fn ArrayDequeGrowsFromBothEnds() {
    // Arrange
    let mut stack = ArrayDeque::new();
    let mut deque = ArrayDeque::new();

    // Act / Assert
    for i in 0..100 {
        stack.push(i);
        assert_eq!(i + 1, stack.size());
        assert_eq!(Some(&i), stack.peekFirst());
        assert_eq!(Some(&0), stack.peekLast());
    }
    for i in (0..100).rev() {
        assert_eq!(i, stack.pop().unwrap());
    }

    // Assert
    assert!(stack.isEmpty());

    // Act
    for i in 1..=100 {
        deque.addFirst(-i);
        deque.addLast(i);
    }

    // Assert
    assert_eq!(200, deque.size());

    // Act / Assert
    for i in (1..=100).rev() {
        assert_eq!(-i, deque.removeFirst().unwrap());
        assert_eq!(i, deque.removeLast().unwrap());
    }

    // Assert
    assert!(deque.isEmpty());
}

#[test]
fn ArrayDequeCopiesWrappedElements() {
    // Arrange
    // After push the elements wrap around the end of the array
    let mut original = ArrayDeque::new();
    original.addLast(3);
    original.push(2);
    original.push(1);

    let mut copy = original.clone();
    let mut assigned = ArrayDeque::new();
    assigned.push(100);
    assigned.clone_from(&original);

    // Act
    // The copies do not share storage with the original
    original.push(0);

    // Assert
    assert_eq!(3, copy.size());
    assert_eq!(3, assigned.size());
    assert_eq!(4, original.size());

    // Act / Assert
    for i in 1..=3 {
        assert_eq!(i, copy.pop().unwrap());
        assert_eq!(i, assigned.pop().unwrap());
    }

    // Assert
    assert!(copy.isEmpty());
    assert!(assigned.isEmpty());

    // Act
    // The copies keep working when they grow
    let empty = copy.clone();
    for i in 0..100 {
        copy.push(i);
    }
    let mut large = copy.clone();

    // Assert
    assert!(empty.isEmpty());
    for i in (0..100).rev() {
        assert_eq!(i, large.pop().unwrap());
    }
}

#[test]
fn PriorityQueueGrowsReadingOnlyItsElements() {
    // Arrange
    let mut queue = PriorityQueue::new_int(1).unwrap();

    // Act / Assert
    for i in 0..101 {
        queue.add(Element { value: (i * 37) % 101 });
        assert_eq!(i + 1, queue.size());
    }
    for i in 0..101 {
        assert_eq!(i, queue.poll().unwrap().value);
    }

    // Assert
    assert_eq!(0, queue.size());
}

#[test]
fn ArrayDequeAndPriorityQueueIterators() {
    // Arrange
    let mut deque = ArrayDeque::new();
    deque.addLast(2);
    deque.addFirst(1);
    deque.addLast(3);
    let mut expected = 1;
    let mut queue = PriorityQueue::new();
    queue.add(5);
    queue.add(1);
    queue.add(3);
    let mut queueIterator = queue.iterator();
    let mut sum = 0;
    let mut count = 0;

    // Act
    let mut dequeIterator = deque.iterator();
    while queueIterator.hasNext() {
        sum += *queueIterator.next().unwrap();
        count += 1;
    }
    let peeked = *queue.peek().unwrap();

    // Act / Assert
    while dequeIterator.hasNext() {
        assert_eq!(expected, *dequeIterator.next().unwrap());
        expected += 1;
    }

    // Assert
    assert_eq!(4, expected);
    assert_eq!(3, count);
    assert_eq!(9, sum);
    assert_eq!(1, peeked);
    assert!(dequeIterator.next().is_err());
    assert!(queueIterator.next().is_err());
    assert!(deque.iter().eq(&[1, 2, 3]));
    assert!(deque.into_iter().eq([1, 2, 3]));
}

/// Java gives null for an empty queue.
#[test]
fn PriorityQueueLimits() {
    // Arrange
    let mut queue = PriorityQueue::new_int(1).unwrap();

    // Act / Assert
    for capacity in [0, -1] {
        assert!(PriorityQueue::<i32>::new_int(capacity).is_err());
    }
    assert!(queue.peek().is_none());
    assert!(queue.poll().is_none());
    assert_eq!(0, queue.size());
    for i in (1..=30).rev() {
        assert!(queue.add(i));
    }
    for i in 1..=30 {
        assert_eq!(Some(i), queue.poll());
    }
}

#[test]
fn given_aDequeWithACapacity_when_itIsClearedAndPolled_then_itIsEmpty() {
    let mut deque = ArrayDeque::new_long(100);
    deque.addLast(1);
    deque.addLast(2);
    deque.addLast(3);

    assert_eq!(Some(3), deque.pollLast());
    assert_eq!(Some(1), deque.pollFirst());
    assert_eq!(Some(&2), deque.peekLast());
    deque.clear();
    assert!(deque.isEmpty());
    assert!(deque.peekFirst().is_none());
    assert!(deque.pollLast().is_none());
}

#[test]
fn given_aQueue_when_elementsAreRemoved_then_theOthersComeInOrder() {
    // Arrange
    let mut queue: PriorityQueue<i32> = (0..20).map(|i| (i * 7) % 20).collect();

    // Act
    let someRemoved = queue.removeIf(|value| value % 3 == 0);
    let noneRemoved = queue.removeIf(|value| *value > 100);

    // Assert
    assert!(someRemoved);
    assert!(!noneRemoved);
    assert!(queue.contains(&4));
    assert!(queue.remove(&4));
    assert!(!queue.remove(&4));
    assert!(!queue.contains(&4));
    let mut sum = 0;
    queue.forEach(|value| sum += value);
    assert_eq!(190 - 63 - 4, sum);
    let mut target = [-1; 13];
    assert_eq!(queue.toArray(), queue.toArray_T(&mut target)[..12]);
    assert_eq!(-1, target[12]);
    assert!(queue.offer(0));
    for expected in [0, 1, 2, 5, 7, 8, 10, 11, 13, 14, 16, 17, 19] {
        assert_eq!(Some(expected), queue.poll());
    }
    queue.add(1);
    queue.clear();
    assert_eq!(0, queue.size());
}

/// The last element of the heap, 5, has to go towards the root.
#[test]
fn given_aPriorityQueue_when_removingAnElement_then_theOthersKeepTheOrder() {
    let mut queue: PriorityQueue<i32> = [16, 3, 28, 6, 8, 4, 5].into_iter().collect();

    assert!(queue.remove(&16));
    assert!(!queue.remove(&16));

    let polled: Vec<i32> = std::iter::from_fn(|| queue.poll()).collect();
    assert_eq!(vec![3, 4, 5, 6, 8, 28], polled);
}

#[test]
fn given_decimals_when_polling_then_theyHaveTheOrderOfDoubleCompareTo() {
    let mut queue: PriorityQueue<f64> = [f64::NAN, 0.0, -0.0, -1.0].into_iter().collect();

    let polled: Vec<f64> = std::iter::from_fn(|| queue.poll()).collect();

    assert_eq!("[-1.0, -0.0, 0.0, NaN]", format!("{polled:?}"));
}

#[test]
fn given_queuesAsCollectionsOfRust_when_traversing_then_theirElements() {
    // Arrange
    let mut deque: ArrayDeque<i32> = (1..4).collect();
    deque.addFirst(0);
    let mut queue = PriorityQueue::default();
    for value in [5, 1, 3, 4, 2] {
        queue.add(value);
    }

    // Act / Assert
    assert_eq!("[0, 1, 2, 3]", format!("{deque:?}"));
    assert_eq!(6, (&deque).into_iter().sum::<i32>());
    // The order of the heap, as `PriorityQueue.toString` of JDK 17
    assert_eq!("[1, 2, 3, 5, 4]", format!("{queue:?}"));
    assert!(queue.iter().eq(&[1, 2, 3, 5, 4]));
    let mut sum = 0;
    for value in &queue {
        sum += value;
    }
    assert_eq!(15, sum);
    assert!(queue.into_iter().eq([1, 2, 3, 5, 4]));
    assert!(ArrayDeque::<i32>::default().isEmpty());
}
