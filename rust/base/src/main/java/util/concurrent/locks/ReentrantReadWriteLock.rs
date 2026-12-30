use std::sync::atomic::{AtomicI32, AtomicU32, AtomicU64, Ordering};
use std::sync::{Condvar, Mutex, PoisonError};

use crate::java::lang::IllegalMonitorStateException;
use crate::java::util::concurrent::locks::{_ReadHolds, _ThreadIdentity};

const SHARED_UNIT: u32 = 0x10000;
const EXCLUSIVE_MASK: u32 = 0xFFFF;

/// Emulation of `java.util.concurrent.locks.ReentrantReadWriteLock`, in its default
/// (not fair) mode: many threads can have the read lock at the same time, or one the
/// write lock. A thread that has the write lock can take the read one, and then
/// release the first: it is left with the second. The contrary, as in Java, waits
/// forever. As in the JDK, the state is one integer (readers in the upper half,
/// holds of the writer in the lower one), so that a lock that nobody disputes costs
/// one atomic operation.
///
/// Rust port note: the lock protects no data by itself, because safe Rust only lets
/// several threads change what is in a `Mutex`, in an `RwLock` or is atomic. It is
/// not released when a panic leaves the code between `lock` and `unlock`.
pub struct ReentrantReadWriteLock {
    state: AtomicU32,
    waitingThreads: AtomicI32,
    /// Valid while the state has holds of the writer.
    writer: AtomicU64,
    mutex: Mutex<()>,
    released: Condvar,
    /// Name of this lock in `_ReadHolds`: no other one has it.
    identity: u64,
}

/// Lock returned by `readLock()`.
pub struct ReadLock<'a> {
    owner: &'a ReentrantReadWriteLock,
}

/// Lock returned by `writeLock()`.
pub struct WriteLock<'a> {
    owner: &'a ReentrantReadWriteLock,
}

impl ReentrantReadWriteLock {
    pub fn new() -> ReentrantReadWriteLock {
        static NEXT_IDENTITY: AtomicU64 = AtomicU64::new(0);
        ReentrantReadWriteLock {
            state: AtomicU32::new(0),
            waitingThreads: AtomicI32::new(0),
            writer: AtomicU64::new(_ThreadIdentity::NOBODY),
            mutex: Mutex::new(()),
            released: Condvar::new(),
            identity: NEXT_IDENTITY.fetch_add(1, Ordering::Relaxed),
        }
    }

    pub fn readLock(&self) -> ReadLock<'_> {
        ReadLock { owner: self }
    }

    pub fn writeLock(&self) -> WriteLock<'_> {
        WriteLock { owner: self }
    }

    fn tryShared(&self) -> bool {
        let mut current = self.state.load(Ordering::SeqCst);
        while (current & EXCLUSIVE_MASK) == 0 || self.isWriteLockedByCurrentThread() {
            match self.state.compare_exchange(
                current,
                current.wrapping_add(SHARED_UNIT),
                Ordering::SeqCst,
                Ordering::SeqCst,
            ) {
                Ok(_) => return true,
                Err(found) => current = found,
            }
        }
        false
    }

    fn tryExclusive(&self) -> bool {
        if self.isWriteLockedByCurrentThread() {
            self.state.fetch_add(1, Ordering::SeqCst);
            return true;
        }
        if self
            .state
            .compare_exchange(0, 1, Ordering::SeqCst, Ordering::SeqCst)
            .is_err()
        {
            return false;
        }
        self.writer.store(_ThreadIdentity::current(), Ordering::SeqCst);
        true
    }

    fn acquire(&self, attempt: fn(&ReentrantReadWriteLock) -> bool) {
        if attempt(self) {
            return;
        }
        let mut guard = self.mutex.lock().unwrap_or_else(PoisonError::into_inner);
        // Who releases the lock changes the state before it reads this counter: either
        // it sees the counter, or the attempt sees the state
        self.waitingThreads.fetch_add(1, Ordering::SeqCst);
        while !attempt(self) {
            guard = self.released.wait(guard).unwrap_or_else(PoisonError::into_inner);
        }
        self.waitingThreads.fetch_sub(1, Ordering::SeqCst);
    }

    fn wakeUpWaitingThreads(&self) {
        if self.waitingThreads.load(Ordering::SeqCst) > 0 {
            let _guard = self.mutex.lock().unwrap_or_else(PoisonError::into_inner);
            self.released.notify_all();
        }
    }

    pub fn getReadLockCount(&self) -> i32 {
        (self.state.load(Ordering::SeqCst) >> 16) as i32
    }

    /// The number of times that the calling thread has the read lock.
    pub fn getReadHoldCount(&self) -> i32 {
        _ReadHolds::getCount(self.identity)
    }

    pub fn isWriteLocked(&self) -> bool {
        (self.state.load(Ordering::SeqCst) & EXCLUSIVE_MASK) != 0
    }

    pub fn isWriteLockedByCurrentThread(&self) -> bool {
        // The writer clears its name before it releases the lock, so nobody else can
        // read its own name here
        self.isWriteLocked() && self.writer.load(Ordering::SeqCst) == _ThreadIdentity::current()
    }

    pub fn getWriteHoldCount(&self) -> i32 {
        if self.isWriteLockedByCurrentThread() {
            (self.state.load(Ordering::SeqCst) & EXCLUSIVE_MASK) as i32
        } else {
            0
        }
    }
}

impl Default for ReentrantReadWriteLock {
    fn default() -> Self {
        ReentrantReadWriteLock::new()
    }
}

impl ReadLock<'_> {
    pub fn lock(&self) {
        self.owner.acquire(ReentrantReadWriteLock::tryShared);
        _ReadHolds::add(self.owner.identity);
    }

    pub fn tryLock(&self) -> bool {
        if !self.owner.tryShared() {
            return false;
        }
        _ReadHolds::add(self.owner.identity);
        true
    }

    /// An error when the calling thread does not have the read lock.
    pub fn unlock(&self) -> Result<(), IllegalMonitorStateException> {
        if !_ReadHolds::remove(self.owner.identity) {
            return Err(IllegalMonitorStateException::new(
                "attempt to unlock read lock, not locked by current thread",
            ));
        }
        if self.owner.state.fetch_sub(SHARED_UNIT, Ordering::SeqCst) == SHARED_UNIT {
            self.owner.wakeUpWaitingThreads();
        }
        Ok(())
    }
}

impl WriteLock<'_> {
    pub fn lock(&self) {
        self.owner.acquire(ReentrantReadWriteLock::tryExclusive);
    }

    pub fn tryLock(&self) -> bool {
        self.owner.tryExclusive()
    }

    /// An error when the calling thread does not have the write lock.
    pub fn unlock(&self) -> Result<(), IllegalMonitorStateException> {
        let holds = self.owner.getWriteHoldCount();
        if holds == 0 {
            return Err(IllegalMonitorStateException::default());
        }
        if holds == 1 {
            self.owner.writer.store(_ThreadIdentity::NOBODY, Ordering::SeqCst);
        }
        self.owner.state.fetch_sub(1, Ordering::SeqCst);
        if holds == 1 {
            self.owner.wakeUpWaitingThreads();
        }
        Ok(())
    }

    pub fn isHeldByCurrentThread(&self) -> bool {
        self.owner.isWriteLockedByCurrentThread()
    }

    pub fn getHoldCount(&self) -> i32 {
        self.owner.getWriteHoldCount()
    }
}
