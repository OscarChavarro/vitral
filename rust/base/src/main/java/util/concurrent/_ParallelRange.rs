use std::panic::{AssertUnwindSafe, catch_unwind, resume_unwind};
use std::sync::{Mutex, PoisonError};
use std::thread;

use crate::java::util::concurrent::atomic::AtomicLong;
use crate::java::util::function::{_ActionResult, IntConsumer};

/// A parallel loop of `_CommonPool`: the numbers that remain, that its threads take in
/// blocks.
pub struct _ParallelRange<'a, A: IntConsumer> {
    end: i64,
    blockSize: i64,
    actionRef: &'a A,
    /// First number that no thread has taken.
    next: AtomicLong,
    /// The first failure: what the action threw, or its panic.
    failure: Mutex<Option<thread::Result<A::Result>>>,
}

impl<'a, A: IntConsumer> _ParallelRange<'a, A> {
    pub fn new(start: i64, end: i64, blockSize: i64, action: &'a A) -> _ParallelRange<'a, A> {
        _ParallelRange {
            end,
            blockSize,
            actionRef: action,
            next: AtomicLong::new_long(start),
            failure: Mutex::new(None),
        }
    }

    /// True when all the numbers are taken; their calls may not have finished.
    pub fn isExhausted(&self) -> bool {
        self.next.get() >= self.end
    }

    /// Takes blocks and calls the action until there are no more. A failure is kept for
    /// `getResult`, and the blocks not taken are discarded.
    pub fn work(&self) {
        // What a panic leaves by halves is only seen by the caller, that gets the panic
        let result = catch_unwind(AssertUnwindSafe(|| self.callAction()));
        if result.as_ref().is_ok_and(|result| !result._isFailure()) {
            return;
        }
        self.next.set(self.end);
        self.failure
            .lock()
            .unwrap_or_else(PoisonError::into_inner)
            .get_or_insert(result);
    }

    fn callAction(&self) -> A::Result {
        loop {
            let first = self.next.getAndAdd(self.blockSize);
            if first >= self.end {
                return A::Result::_completed();
            }
            for i in first..(first + self.blockSize).min(self.end) {
                let result = self.actionRef.accept(i as i32);
                if result._isFailure() {
                    return result;
                }
            }
        }
    }

    /// The result of the loop, after the end of all its threads. A panic of the action
    /// goes on in the caller.
    pub fn getResult(self) -> A::Result {
        match self.failure.into_inner().unwrap_or_else(PoisonError::into_inner) {
            None => A::Result::_completed(),
            Some(Ok(result)) => result,
            Some(Err(panic)) => resume_unwind(panic),
        }
    }
}
