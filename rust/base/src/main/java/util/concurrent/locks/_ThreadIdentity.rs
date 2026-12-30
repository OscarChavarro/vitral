use std::cell::Cell;
use std::sync::atomic::{AtomicU64, Ordering};

/// The number of the calling thread, for the owner of a lock (internal to the
/// locks): it can be in an atomic variable, as the `pthread_t` of C++. No other
/// thread has the same one, also after it ends, and none has `NOBODY`.
pub struct _ThreadIdentity;

static LAST: AtomicU64 = AtomicU64::new(_ThreadIdentity::NOBODY);

thread_local! {
    static CURRENT: Cell<u64> = const { Cell::new(_ThreadIdentity::NOBODY) };
}

impl _ThreadIdentity {
    pub const NOBODY: u64 = 0;

    pub fn current() -> u64 {
        CURRENT.with(|current| {
            if current.get() == _ThreadIdentity::NOBODY {
                current.set(LAST.fetch_add(1, Ordering::Relaxed) + 1);
            }
            current.get()
        })
    }
}
