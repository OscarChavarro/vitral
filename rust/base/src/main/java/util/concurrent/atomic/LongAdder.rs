use crate::java::lang::String;
use crate::java::util::concurrent::atomic::AtomicLong;

/// Emulation of `java.util.concurrent.atomic.LongAdder`: a sum that several threads
/// add to.
///
/// As in C++, it is one atomic number (Java spreads the sum over several ones for
/// many threads).
#[derive(Default)]
pub struct LongAdder {
    value: AtomicLong,
}

impl LongAdder {
    pub const fn new() -> LongAdder {
        LongAdder {
            value: AtomicLong::new(),
        }
    }

    pub fn add(&self, delta: i64) {
        self.value.addAndGet(delta);
    }

    pub fn increment(&self) {
        self.value.addAndGet(1);
    }

    pub fn decrement(&self) {
        self.value.addAndGet(-1);
    }

    pub fn sum(&self) -> i64 {
        self.value.get()
    }

    pub fn reset(&self) {
        self.value.set(0);
    }

    pub fn sumThenReset(&self) -> i64 {
        self.value.getAndSet(0)
    }

    pub fn toString(&self) -> String {
        String::valueOf(self.sum())
    }
}
