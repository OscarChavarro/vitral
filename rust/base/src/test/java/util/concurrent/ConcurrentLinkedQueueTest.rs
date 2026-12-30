use std::sync::Arc;

use vitral_base::java::lang::Thread;
use vitral_base::java::util::ArrayList;
use vitral_base::java::util::concurrent::ConcurrentLinkedQueue;
use vitral_base::java::util::concurrent::atomic::AtomicLong;

#[test]
fn given_aList_when_polling_then_theElementsLeaveInOrder() {
    let queue = ConcurrentLinkedQueue::new_List(&ArrayList::from(vec![1, 2]));
    queue.add(3);

    assert!(!queue.isEmpty());
    assert_eq!(Some(1), queue.poll());
    assert_eq!(Some(2), queue.poll());
    assert_eq!(Some(3), queue.poll());
    assert_eq!(None, queue.poll());
    assert!(queue.isEmpty());
}

#[test]
fn given_severalThreads_when_addingAndPolling_then_eachElementLeavesOnce() {
    // Arrange
    const ELEMENTS: i64 = 4000;
    let queue = Arc::new(ConcurrentLinkedQueue::new());
    let sum = Arc::new(AtomicLong::new());
    let taken = Arc::new(AtomicLong::new());
    let mut threads: Vec<Thread> = Vec::new();
    for first in 0..2 {
        let queueOfAdder = Arc::clone(&queue);
        threads.push(Thread::new(move || {
            for i in 0..ELEMENTS / 2 {
                queueOfAdder.add(2 * i + first);
            }
        }));
        let (queue, sum, taken) = (Arc::clone(&queue), Arc::clone(&sum), Arc::clone(&taken));
        threads.push(Thread::new(move || {
            while taken.get() < ELEMENTS {
                match queue.poll() {
                    Some(element) => {
                        sum.addAndGet(element);
                        taken.incrementAndGet();
                    }
                    None => Thread::sleep(1),
                }
            }
        }));
    }

    // Act
    for thread in &mut threads {
        thread.start().unwrap();
    }
    for thread in &mut threads {
        thread.join();
    }

    // Assert
    assert_eq!(ELEMENTS, taken.get());
    assert_eq!(ELEMENTS * (ELEMENTS - 1) / 2, sum.get());
    assert!(queue.isEmpty());
}
