use std::sync::Arc;

use vitral_base::java::lang::Thread;
use vitral_base::java::util::concurrent::Executors;
use vitral_base::java::util::concurrent::atomic::{AtomicBoolean, AtomicInteger};
use vitral_base::java::util::concurrent::locks::ReentrantLock;

#[test]
fn NewConditionSignalsUnderTheLock() {
    // Arrange
    let lock = ReentrantLock::new();
    let condition = lock.newCondition();

    // Act
    lock.lock();
    condition.signalAll();
    condition.signal();
    lock.unlock();
}

#[test]
fn given_aConditionWithoutSignal_when_awaitedForATime_then_theTimeEnds() {
    // Arrange
    let lock = ReentrantLock::new();
    let condition = lock.newCondition();
    let mut left = 20000000;

    // Act
    lock.lock();
    while left > 0 {
        left = condition.awaitNanos(left);
    }
    lock.unlock();

    // Assert
    assert!(left <= 0);
    assert_eq!(0, condition.awaitNanos(0));
}

/// The counter is read and written in two steps: without the lock, a thread would
/// lose the changes of another.
#[test]
fn OnlyOneThreadHasTheLock() {
    // Arrange
    let lock = ReentrantLock::new();
    let count = AtomicInteger::new();
    let count = &count;
    let lock = &lock;

    // Act
    Executors::_scopedThreadPool(4, |executor| {
        for _ in 0..4 {
            executor.submit(move || {
                for _ in 0..3000 {
                    lock.lock();
                    lock.lock();
                    count.setPlain(count.getPlain() + 1);
                    lock.unlock();
                    count.setPlain(count.getPlain() + 1);
                    lock.unlock();
                }
                Ok(())
            });
        }
    })
    .unwrap();

    // Assert
    assert_eq!(24000, count.get());
}

/// The lock is of the thread that took it, until it releases all its holds.
#[test]
fn AnotherThreadNeitherReleasesNorTakesTheLock() {
    // Arrange
    let lock = Arc::new(ReentrantLock::new());
    let isTaken = Arc::new(AtomicBoolean::new());
    let isStarted = Arc::new(AtomicBoolean::new());
    let mut thread = Thread::new({
        let (lock, isTaken, isStarted) = (Arc::clone(&lock), Arc::clone(&isTaken), Arc::clone(&isStarted));
        move || {
            lock.unlock();
            isStarted.set(true);
            lock.lock();
            isTaken.set(true);
            lock.unlock();
        }
    });

    // Act
    lock.lock();
    lock.lock();
    thread.start().unwrap();
    while !isStarted.get() {
        Thread::sleep(1);
    }
    lock.unlock();
    Thread::sleep(5);
    let isTakenBefore = isTaken.get();
    lock.unlock();
    thread.join();

    // Assert
    assert!(!isTakenBefore);
    assert!(isTaken.get());
}

/// Two threads take turns, each one with its condition.
#[test]
fn ConditionsWakeUpTheThreadsThatWait() {
    // Arrange
    const TURNS: i32 = 200;
    let lock = ReentrantLock::new();
    let conditions = [lock.newCondition(), lock.newCondition()];
    let turn = AtomicInteger::new();
    let (lock, conditions, turn) = (&lock, &conditions, &turn);

    // Act
    Executors::_scopedThreadPool(2, |executor| {
        for own in 0..2 {
            executor.submit(move || {
                for _ in 0..TURNS {
                    lock.lock();
                    while turn.get() % 2 != own {
                        conditions[own as usize].r#await();
                    }
                    turn.incrementAndGet();
                    conditions[1 - own as usize].signal();
                    lock.unlock();
                }
                Ok(())
            });
        }
    })
    .unwrap();

    // Assert
    assert_eq!(2 * TURNS, turn.get());
}

#[test]
fn SignalAllWakesUpEveryThread() {
    // Arrange
    let lock = ReentrantLock::new();
    let condition = lock.newCondition();
    let waiting = AtomicInteger::new();
    let isOpen = AtomicBoolean::new();
    let wait = || {
        lock.lock();
        waiting.incrementAndGet();
        while !isOpen.get() {
            condition.r#await();
        }
        lock.unlock();
        Ok(())
    };

    // Act
    let futures = Executors::_scopedThreadPool(3, |executor| {
        let futures = [executor.submit(wait), executor.submit(wait), executor.submit(wait)];
        loop {
            lock.lock();
            if waiting.get() == 3 {
                break;
            }
            lock.unlock();
            Thread::sleep(1);
        }
        isOpen.set(true);
        condition.signalAll();
        lock.unlock();
        futures
    })
    .unwrap();

    // Assert
    assert!(futures.iter().all(|future| future.get().is_ok()));
}
