use vitral_base::java::lang::ThrowableType;
use vitral_base::java::util::concurrent::Executors;
use vitral_base::java::util::concurrent::atomic::{AtomicBoolean, AtomicInteger};
use vitral_base::java::util::concurrent::locks::ReentrantReadWriteLock;

/// Result of a call in another thread.
fn inOtherThread(call: impl FnMut() -> bool + Send) -> bool {
    let mut call = call;
    Executors::_scopedThreadPool(1, |executor| executor.submit(move || Ok(call())))
        .unwrap()
        .get()
        .unwrap()
}

#[test]
fn SharesTheReadLock() {
    let lock = ReentrantReadWriteLock::new();
    lock.readLock().lock();
    lock.readLock().lock();
    assert_eq!(lock.getReadLockCount(), 2);
    assert!(inOtherThread(|| {
        let isTaken = lock.readLock().tryLock();
        lock.readLock().unlock().unwrap();
        isTaken
    }));
    assert!(!inOtherThread(|| lock.writeLock().tryLock()));
    lock.readLock().unlock().unwrap();
    lock.readLock().unlock().unwrap();
    assert_eq!(lock.getReadLockCount(), 0);
}

#[test]
fn WriterEntersAgainAndExcludesTheOthers() {
    let lock = ReentrantReadWriteLock::new();
    lock.writeLock().lock();
    lock.writeLock().lock();
    assert_eq!(lock.getWriteHoldCount(), 2);
    assert_eq!(lock.writeLock().getHoldCount(), 2);
    assert!(lock.isWriteLockedByCurrentThread());
    assert!(lock.writeLock().isHeldByCurrentThread());
    assert!(!inOtherThread(|| lock.isWriteLockedByCurrentThread()));
    assert!(!inOtherThread(|| lock.readLock().tryLock()));
    lock.writeLock().unlock().unwrap();
    assert!(!inOtherThread(|| lock.writeLock().tryLock()));
    lock.writeLock().unlock().unwrap();
    assert!(!lock.isWriteLocked());
}

#[test]
fn WriterBecomesReader() {
    let lock = ReentrantReadWriteLock::new();
    lock.writeLock().lock();
    lock.readLock().lock();
    lock.writeLock().unlock().unwrap();
    assert!(inOtherThread(|| {
        let isTaken = lock.readLock().tryLock();
        lock.readLock().unlock().unwrap();
        isTaken
    }));
    assert!(!inOtherThread(|| lock.writeLock().tryLock()));
    lock.readLock().unlock().unwrap();
}

#[test]
fn ReaderDoesNotBecomeWriter() {
    let lock = ReentrantReadWriteLock::new();
    lock.readLock().lock();
    assert!(!lock.writeLock().tryLock());
    lock.readLock().unlock().unwrap();
}

#[test]
fn ThrowsWhenTheLockIsNotHeld() {
    let lock = ReentrantReadWriteLock::new();
    assert_eq!(
        "attempt to unlock read lock, not locked by current thread",
        *lock.readLock().unlock().unwrap_err().getMessage()
    );
    assert_eq!("", *lock.writeLock().unlock().unwrap_err().getMessage());
    lock.writeLock().lock();
    assert!(!inOtherThread(|| lock.writeLock().unlock().is_ok()));
    lock.writeLock().unlock().unwrap();
}

#[test]
fn OnlyTheThreadThatHasTheReadLockReleasesIt() {
    let lock = ReentrantReadWriteLock::new();
    let another = ReentrantReadWriteLock::new();
    lock.readLock().lock();
    lock.readLock().lock();
    another.readLock().lock();
    assert_eq!(lock.getReadHoldCount(), 2);
    assert!(!inOtherThread(|| {
        lock.getReadHoldCount() != 0 || lock.readLock().unlock().is_ok()
    }));
    assert_eq!(lock.getReadLockCount(), 2);
    lock.readLock().unlock().unwrap();
    lock.readLock().unlock().unwrap();
    assert_eq!(lock.getReadHoldCount(), 0);
    assert_eq!(another.getReadHoldCount(), 1);
    assert!(lock.readLock().unlock().is_err());
    another.readLock().unlock().unwrap();
}

/// The two numbers are changed in several steps, so that a reader that enters with
/// a writer finds them different.
#[test]
fn KeepsTheDataWholeWithSeveralThreads() {
    // Arrange
    let lock = ReentrantReadWriteLock::new();
    let isWrong = AtomicBoolean::new();
    let first = AtomicInteger::new();
    let second = AtomicInteger::new();
    let writer = || {
        for _ in 0..5000 {
            lock.writeLock().lock();
            first.setPlain(first.getPlain() + 1);
            second.setPlain(second.getPlain() + 1);
            lock.writeLock().unlock()?;
        }
        Ok(())
    };
    let reader = || {
        for _ in 0..5000 {
            lock.readLock().lock();
            if first.getPlain() != second.getPlain() {
                isWrong.set(true);
            }
            lock.readLock().unlock()?;
        }
        Ok(())
    };

    // Act
    let futures = Executors::_scopedThreadPool(4, |executor| {
        [
            executor.submit(writer),
            executor.submit(reader),
            executor.submit(writer),
            executor.submit(reader),
        ]
    })
    .unwrap();

    // Assert
    assert!(futures.iter().all(|future| future.get().is_ok()));
    assert!(!isWrong.get());
    assert_eq!(first.get(), 10000);
    assert_eq!(second.get(), 10000);
}

/// A lock keeps its holds when the object that has it moves.
#[test]
fn AHeldLockMayMove() {
    let lock = ReentrantReadWriteLock::new();
    lock.readLock().lock();
    let moved = Box::new(lock);
    assert_eq!(moved.getReadHoldCount(), 1);
    moved.readLock().unlock().unwrap();
    assert_eq!(moved.getReadLockCount(), 0);
}
