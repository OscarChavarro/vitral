use std::sync::atomic::{AtomicBool, Ordering};

/// Emulation of `java.util.concurrent.atomic.AtomicBoolean`: the methods without a mode
/// in their name are sequentially consistent, as the volatile variables of Java.
#[derive(Default)]
pub struct AtomicBoolean {
    value: AtomicBool,
}

impl AtomicBoolean {
    pub const fn new() -> AtomicBoolean {
        AtomicBoolean::new_boolean(false)
    }

    pub const fn new_boolean(initialValue: bool) -> AtomicBoolean {
        AtomicBoolean {
            value: AtomicBool::new(initialValue),
        }
    }

    pub fn get(&self) -> bool {
        self.value.load(Ordering::SeqCst)
    }

    pub fn getPlain(&self) -> bool {
        self.value.load(Ordering::Relaxed)
    }

    pub fn getOpaque(&self) -> bool {
        self.value.load(Ordering::Relaxed)
    }

    pub fn getAcquire(&self) -> bool {
        self.value.load(Ordering::Acquire)
    }

    pub fn set(&self, newValue: bool) {
        self.value.store(newValue, Ordering::SeqCst);
    }

    pub fn setPlain(&self, newValue: bool) {
        self.value.store(newValue, Ordering::Relaxed);
    }

    pub fn setOpaque(&self, newValue: bool) {
        self.value.store(newValue, Ordering::Relaxed);
    }

    pub fn setRelease(&self, newValue: bool) {
        self.value.store(newValue, Ordering::Release);
    }

    pub fn lazySet(&self, newValue: bool) {
        self.value.store(newValue, Ordering::Release);
    }

    pub fn getAndSet(&self, newValue: bool) -> bool {
        self.value.swap(newValue, Ordering::SeqCst)
    }

    /// True if the value was the expected one, and then it is the new one.
    pub fn compareAndSet(&self, expectedValue: bool, newValue: bool) -> bool {
        self.value
            .compare_exchange(expectedValue, newValue, Ordering::SeqCst, Ordering::SeqCst)
            .is_ok()
    }

    /// As `compareAndSet`, but it may fail also with the expected value.
    pub fn weakCompareAndSetPlain(&self, expectedValue: bool, newValue: bool) -> bool {
        self.value
            .compare_exchange_weak(expectedValue, newValue, Ordering::Relaxed, Ordering::Relaxed)
            .is_ok()
    }

    /// As `compareAndSet`, but it may fail also with the expected value.
    pub fn weakCompareAndSetVolatile(&self, expectedValue: bool, newValue: bool) -> bool {
        self.value
            .compare_exchange_weak(expectedValue, newValue, Ordering::SeqCst, Ordering::SeqCst)
            .is_ok()
    }

    /// As `compareAndSet`, but it may fail also with the expected value.
    pub fn weakCompareAndSetAcquire(&self, expectedValue: bool, newValue: bool) -> bool {
        self.value
            .compare_exchange_weak(expectedValue, newValue, Ordering::Acquire, Ordering::Acquire)
            .is_ok()
    }

    /// As `compareAndSet`, but it may fail also with the expected value.
    pub fn weakCompareAndSetRelease(&self, expectedValue: bool, newValue: bool) -> bool {
        self.value
            .compare_exchange_weak(expectedValue, newValue, Ordering::Release, Ordering::Relaxed)
            .is_ok()
    }

    /// The value before the call, equal to the expected one if it was changed.
    pub fn compareAndExchange(&self, expectedValue: bool, newValue: bool) -> bool {
        self.value
            .compare_exchange(expectedValue, newValue, Ordering::SeqCst, Ordering::SeqCst)
            .unwrap_or_else(|found| found)
    }

    /// The value before the call, equal to the expected one if it was changed.
    pub fn compareAndExchangeAcquire(&self, expectedValue: bool, newValue: bool) -> bool {
        self.value
            .compare_exchange(expectedValue, newValue, Ordering::Acquire, Ordering::Acquire)
            .unwrap_or_else(|found| found)
    }

    /// The value before the call, equal to the expected one if it was changed.
    pub fn compareAndExchangeRelease(&self, expectedValue: bool, newValue: bool) -> bool {
        self.value
            .compare_exchange(expectedValue, newValue, Ordering::Release, Ordering::Relaxed)
            .unwrap_or_else(|found| found)
    }
}
