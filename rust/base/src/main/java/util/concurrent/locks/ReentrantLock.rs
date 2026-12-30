use std::sync::{Arc, Condvar, Mutex, MutexGuard, PoisonError};
use std::time::{Duration, Instant};

use crate::java::util::concurrent::locks::{_ThreadIdentity, Condition};

/// Emulation of `java.util.concurrent.locks.ReentrantLock`. As in C++, `unlock` does
/// nothing when the calling thread does not have the lock (Java throws an
/// exception).
///
/// Rust port note: the lock protects no data by itself, because safe Rust only lets
/// several threads change what is in a `Mutex` or is atomic. It is for the code that
/// has to be alone, or that waits for a condition; the data of a class are in a
/// `Mutex`. It is not released when a panic leaves the code between `lock` and
/// `unlock`. The conditions share the state of the lock, so they may outlive it.
pub struct ReentrantLock {
    mutex: Arc<RecursiveMutex>,
}

impl ReentrantLock {
    pub fn new() -> ReentrantLock {
        ReentrantLock {
            mutex: Arc::new(RecursiveMutex {
                holds: Mutex::new(Holds {
                    owner: _ThreadIdentity::NOBODY,
                    count: 0,
                    waitingThreads: 0,
                }),
                released: Condvar::new(),
            }),
        }
    }

    pub fn lock(&self) {
        self.mutex.acquire(self.mutex.getHolds());
    }

    pub fn unlock(&self) {
        self.mutex.release(&mut self.mutex.getHolds());
    }

    /// As Java `ReentrantLock.newCondition`: a new condition bound to this lock.
    pub fn newCondition(&self) -> Box<dyn Condition> {
        Box::new(LockCondition {
            mutex: Arc::clone(&self.mutex),
            condition: Condvar::new(),
        })
    }
}

impl Default for ReentrantLock {
    fn default() -> Self {
        ReentrantLock::new()
    }
}

/// The thread that has a lock, and how many times.
struct Holds {
    owner: u64,
    count: i32,
    /// The threads that wait for the lock: without them, its release wakes nobody up.
    waitingThreads: i32,
}

/// The recursive mutex of POSIX. `holds` is only locked for a moment, to change it.
struct RecursiveMutex {
    holds: Mutex<Holds>,
    released: Condvar,
}

impl RecursiveMutex {
    fn getHolds(&self) -> MutexGuard<'_, Holds> {
        self.holds.lock().unwrap_or_else(PoisonError::into_inner)
    }

    /// Waits until the lock is free or of the calling thread, and takes it.
    fn acquire(&self, mut holds: MutexGuard<'_, Holds>) {
        let current = _ThreadIdentity::current();
        while holds.count > 0 && holds.owner != current {
            holds.waitingThreads += 1;
            holds = self.released.wait(holds).unwrap_or_else(PoisonError::into_inner);
            holds.waitingThreads -= 1;
        }
        holds.owner = current;
        holds.count += 1;
    }

    /// Releases the lock once. False when the calling thread does not have it.
    fn release(&self, holds: &mut Holds) -> bool {
        if holds.owner != _ThreadIdentity::current() {
            return false;
        }
        holds.count -= 1;
        if holds.count == 0 {
            holds.owner = _ThreadIdentity::NOBODY;
            if holds.waitingThreads > 0 {
                self.released.notify_one();
            }
        }
        true
    }
}

/// The conditions of a lock, over its mutex.
struct LockCondition {
    mutex: Arc<RecursiveMutex>,
    condition: Condvar,
}

impl Condition for LockCondition {
    fn r#await(&self) {
        let mut holds = self.mutex.getHolds();
        // The wait starts before any other thread can take the lock and signal
        if self.mutex.release(&mut holds) {
            let holds = self.condition.wait(holds).unwrap_or_else(PoisonError::into_inner);
            self.mutex.acquire(holds);
        }
    }

    fn awaitNanos(&self, nanosTimeout: i64) -> i64 {
        if nanosTimeout <= 0 {
            return 0;
        }
        let start = Instant::now();
        let mut holds = self.mutex.getHolds();
        if self.mutex.release(&mut holds) {
            let (holds, _) = self
                .condition
                .wait_timeout(holds, Duration::from_nanos(nanosTimeout as u64))
                .unwrap_or_else(PoisonError::into_inner);
            self.mutex.acquire(holds);
        }
        nanosTimeout - start.elapsed().as_nanos() as i64
    }

    fn signal(&self) {
        self.condition.notify_one();
    }

    fn signalAll(&self) {
        self.condition.notify_all();
    }
}
