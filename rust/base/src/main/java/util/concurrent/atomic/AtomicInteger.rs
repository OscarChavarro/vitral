use std::sync::atomic::{AtomicI32, Ordering};

/// Emulation of `java.util.concurrent.atomic.AtomicInteger`: the methods without a mode
/// in their name are sequentially consistent, as the volatile variables of Java.
#[derive(Default)]
pub struct AtomicInteger {
    value: AtomicI32,
}

impl AtomicInteger {
    pub const fn new() -> AtomicInteger {
        AtomicInteger::new_int(0)
    }

    pub const fn new_int(initialValue: i32) -> AtomicInteger {
        AtomicInteger {
            value: AtomicI32::new(initialValue),
        }
    }

    pub fn get(&self) -> i32 {
        self.value.load(Ordering::SeqCst)
    }

    pub fn getPlain(&self) -> i32 {
        self.value.load(Ordering::Relaxed)
    }

    pub fn getOpaque(&self) -> i32 {
        self.value.load(Ordering::Relaxed)
    }

    pub fn getAcquire(&self) -> i32 {
        self.value.load(Ordering::Acquire)
    }

    pub fn set(&self, newValue: i32) {
        self.value.store(newValue, Ordering::SeqCst);
    }

    pub fn setPlain(&self, newValue: i32) {
        self.value.store(newValue, Ordering::Relaxed);
    }

    pub fn setOpaque(&self, newValue: i32) {
        self.value.store(newValue, Ordering::Relaxed);
    }

    pub fn setRelease(&self, newValue: i32) {
        self.value.store(newValue, Ordering::Release);
    }

    pub fn lazySet(&self, newValue: i32) {
        self.value.store(newValue, Ordering::Release);
    }

    pub fn getAndSet(&self, newValue: i32) -> i32 {
        self.value.swap(newValue, Ordering::SeqCst)
    }

    /// True if the value was the expected one, and then it is the new one.
    pub fn compareAndSet(&self, expectedValue: i32, newValue: i32) -> bool {
        self.value
            .compare_exchange(expectedValue, newValue, Ordering::SeqCst, Ordering::SeqCst)
            .is_ok()
    }

    /// As `compareAndSet`, but it may fail also with the expected value.
    pub fn weakCompareAndSetPlain(&self, expectedValue: i32, newValue: i32) -> bool {
        self.value
            .compare_exchange_weak(expectedValue, newValue, Ordering::Relaxed, Ordering::Relaxed)
            .is_ok()
    }

    /// As `compareAndSet`, but it may fail also with the expected value.
    pub fn weakCompareAndSetVolatile(&self, expectedValue: i32, newValue: i32) -> bool {
        self.value
            .compare_exchange_weak(expectedValue, newValue, Ordering::SeqCst, Ordering::SeqCst)
            .is_ok()
    }

    /// As `compareAndSet`, but it may fail also with the expected value.
    pub fn weakCompareAndSetAcquire(&self, expectedValue: i32, newValue: i32) -> bool {
        self.value
            .compare_exchange_weak(expectedValue, newValue, Ordering::Acquire, Ordering::Acquire)
            .is_ok()
    }

    /// As `compareAndSet`, but it may fail also with the expected value.
    pub fn weakCompareAndSetRelease(&self, expectedValue: i32, newValue: i32) -> bool {
        self.value
            .compare_exchange_weak(expectedValue, newValue, Ordering::Release, Ordering::Relaxed)
            .is_ok()
    }

    /// The value before the call, equal to the expected one if it was changed.
    pub fn compareAndExchange(&self, expectedValue: i32, newValue: i32) -> i32 {
        self.value
            .compare_exchange(expectedValue, newValue, Ordering::SeqCst, Ordering::SeqCst)
            .unwrap_or_else(|found| found)
    }

    /// The value before the call, equal to the expected one if it was changed.
    pub fn compareAndExchangeAcquire(&self, expectedValue: i32, newValue: i32) -> i32 {
        self.value
            .compare_exchange(expectedValue, newValue, Ordering::Acquire, Ordering::Acquire)
            .unwrap_or_else(|found| found)
    }

    /// The value before the call, equal to the expected one if it was changed.
    pub fn compareAndExchangeRelease(&self, expectedValue: i32, newValue: i32) -> i32 {
        self.value
            .compare_exchange(expectedValue, newValue, Ordering::Release, Ordering::Relaxed)
            .unwrap_or_else(|found| found)
    }

    pub fn incrementAndGet(&self) -> i32 {
        self.addAndGet(1)
    }

    pub fn decrementAndGet(&self) -> i32 {
        self.addAndGet(-1)
    }

    pub fn addAndGet(&self, delta: i32) -> i32 {
        self.getAndAdd(delta).wrapping_add(delta)
    }

    pub fn getAndIncrement(&self) -> i32 {
        self.getAndAdd(1)
    }

    pub fn getAndDecrement(&self) -> i32 {
        self.getAndAdd(-1)
    }

    pub fn getAndAdd(&self, delta: i32) -> i32 {
        self.value.fetch_add(delta, Ordering::SeqCst)
    }

    pub fn intValue(&self) -> i32 {
        self.get()
    }
}
