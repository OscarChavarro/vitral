/// Emulation of the `java.util.concurrent.locks.Condition` interface, as given by
/// `ReentrantLock.newCondition()`. As in Java, the lock must be held (once) when
/// calling `await`, `signal` or `signalAll`.
///
/// Rust port note: `await` is a word of the language, so it is written `r#await`.
pub trait Condition: Send + Sync {
    /// Releases the lock until signalled (or spuriously woken up, as Java allows),
    /// then takes it again.
    fn r#await(&self);

    /// As `await`, for a limited time.
    ///
    /// `nanosTimeout`: longest wait, in nanoseconds. Gives an estimate of the time
    /// left, or a value <= 0 if it ended.
    fn awaitNanos(&self, nanosTimeout: i64) -> i64;

    fn signal(&self);

    fn signalAll(&self);
}
