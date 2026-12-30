use std::cell::RefCell;

/// The read locks that the calling thread has (internal to
/// `ReentrantReadWriteLock`), as the `HoldCounter` that the JDK keeps in a
/// `ThreadLocal`. A thread has few of them at the same time, so they are a list,
/// where a free place is used again.
///
/// Rust port note: a lock is known by its number, and not by its address, because an
/// object of Rust may move.
pub struct _ReadHolds {
    /// Number of the lock, or `None` in a free place.
    lock: Option<u64>,
    count: i32,
}

thread_local! {
    static HOLDS_OF_THREAD: RefCell<Vec<_ReadHolds>> = const { RefCell::new(Vec::new()) };
}

impl _ReadHolds {
    /// The place of `lock` in the list of a thread; with `None`, a free one.
    fn find(list: &mut [_ReadHolds], lock: Option<u64>) -> Option<&mut _ReadHolds> {
        list.iter_mut().find(|holds| holds.lock == lock)
    }

    pub fn add(lock: u64) {
        HOLDS_OF_THREAD.with_borrow_mut(|list| {
            if let Some(holds) = _ReadHolds::find(list, Some(lock)) {
                holds.count += 1;
            } else if let Some(free) = _ReadHolds::find(list, None) {
                free.lock = Some(lock);
                free.count = 1;
            } else {
                list.push(_ReadHolds {
                    lock: Some(lock),
                    count: 1,
                });
            }
        });
    }

    /// False when the calling thread does not have the read lock.
    pub fn remove(lock: u64) -> bool {
        HOLDS_OF_THREAD.with_borrow_mut(|list| {
            let Some(holds) = _ReadHolds::find(list, Some(lock)) else {
                return false;
            };
            holds.count -= 1;
            if holds.count == 0 {
                holds.lock = None;
            }
            true
        })
    }

    pub fn getCount(lock: u64) -> i32 {
        HOLDS_OF_THREAD.with_borrow_mut(|list| _ReadHolds::find(list, Some(lock)).map_or(0, |holds| holds.count))
    }
}
