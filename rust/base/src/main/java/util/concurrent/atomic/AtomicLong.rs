use std::sync::atomic::{AtomicI64, Ordering};

/// Emulation of `java.util.concurrent.atomic.AtomicLong`: the methods without a mode
/// in their name are sequentially consistent, as the volatile variables of Java.
#[derive(Default)]
pub struct AtomicLong {
    value: AtomicI64,
}

impl AtomicLong {
    pub const fn new() -> AtomicLong {
        AtomicLong::new_long(0)
    }

    pub const fn new_long(initialValue: i64) -> AtomicLong {
        AtomicLong {
            value: AtomicI64::new(initialValue),
        }
    }

    pub fn get(&self) -> i64 {
        self.value.load(Ordering::SeqCst)
    }

    pub fn getPlain(&self) -> i64 {
        self.value.load(Ordering::Relaxed)
    }

    pub fn getOpaque(&self) -> i64 {
        self.value.load(Ordering::Relaxed)
    }

    pub fn getAcquire(&self) -> i64 {
        self.value.load(Ordering::Acquire)
    }

    pub fn set(&self, newValue: i64) {
        self.value.store(newValue, Ordering::SeqCst);
    }

    pub fn setPlain(&self, newValue: i64) {
        self.value.store(newValue, Ordering::Relaxed);
    }

    pub fn setOpaque(&self, newValue: i64) {
        self.value.store(newValue, Ordering::Relaxed);
    }

    pub fn setRelease(&self, newValue: i64) {
        self.value.store(newValue, Ordering::Release);
    }

    pub fn getAndSet(&self, newValue: i64) -> i64 {
        self.value.swap(newValue, Ordering::SeqCst)
    }

    /// True if the value was the expected one, and then it is the new one.
    pub fn compareAndSet(&self, expectedValue: i64, newValue: i64) -> bool {
        self.value
            .compare_exchange(expectedValue, newValue, Ordering::SeqCst, Ordering::SeqCst)
            .is_ok()
    }

    pub fn incrementAndGet(&self) -> i64 {
        self.addAndGet(1)
    }

    pub fn decrementAndGet(&self) -> i64 {
        self.addAndGet(-1)
    }

    pub fn addAndGet(&self, delta: i64) -> i64 {
        self.getAndAdd(delta).wrapping_add(delta)
    }

    pub fn getAndIncrement(&self) -> i64 {
        self.getAndAdd(1)
    }

    pub fn getAndAdd(&self, delta: i64) -> i64 {
        self.value.fetch_add(delta, Ordering::SeqCst)
    }
}
