use std::sync::{Arc, Condvar, Mutex, MutexGuard, PoisonError};

use crate::java::lang::String;
use crate::java::util::concurrent::ExecutionException;

/// The result state shared by the copies of a `Future` and by the task that
/// completes it (internal to `Future`, `ExecutorService` and `CompletionStage`).
///
/// Rust port note: the flags, the value and the message of C++ are one `Option`, as
/// there is no value before the task ends. It is counted by the `Arc` that holds it.
pub struct _FutureState<T> {
    /// `None` until the task ends; then its value, or the message of its failure.
    result: Mutex<Option<Result<T, String>>>,
    cond: Condvar,
}

impl<T> _FutureState<T> {
    pub fn new() -> _FutureState<T> {
        _FutureState {
            result: Mutex::new(None),
            cond: Condvar::new(),
        }
    }

    fn getResult(&self) -> MutexGuard<'_, Option<Result<T, String>>> {
        self.result.lock().unwrap_or_else(PoisonError::into_inner)
    }

    pub fn isDone(&self) -> bool {
        self.getResult().is_some()
    }

    /// Gives the result, and wakes up those that wait for it. Only the first one
    /// counts: false for the others.
    pub fn finish(&self, value: Result<T, String>) -> bool {
        let mut result = self.getResult();
        if result.is_some() {
            return false;
        }
        *result = Some(value);
        self.cond.notify_all();
        true
    }

    /// Waits for the result.
    pub fn waitResult(&self) -> Result<T, String>
    where
        T: Clone,
    {
        let mut result = self.getResult();
        loop {
            if let Some(value) = &*result {
                return value.clone();
            }
            result = self.cond.wait(result).unwrap_or_else(PoisonError::into_inner);
        }
    }
}

/// Emulation of `java.util.concurrent.Future`: copies of a future share one result
/// state, as Java references to the same future do.
pub struct Future<T> {
    stateRef: Arc<_FutureState<T>>,
}

impl<T> Future<T> {
    /// A future that is never completed.
    pub fn new() -> Future<T> {
        Future::_new(Arc::new(_FutureState::new()))
    }

    /// Shares the given state.
    pub fn _new(stateRef: Arc<_FutureState<T>>) -> Future<T> {
        Future { stateRef }
    }

    /// True when the task ended (with a result or an exception).
    pub fn isDone(&self) -> bool {
        self.stateRef.isDone()
    }

    /// Waits for the task and gives its result, or an error when the task threw an
    /// exception.
    pub fn get(&self) -> Result<T, ExecutionException>
    where
        T: Clone,
    {
        self.stateRef.waitResult().map_err(|message| {
            if message.isEmpty() {
                ExecutionException::new("Task execution failed")
            } else {
                ExecutionException::new(message)
            }
        })
    }
}

impl<T> Default for Future<T> {
    fn default() -> Self {
        Future::new()
    }
}

impl<T> Clone for Future<T> {
    fn clone(&self) -> Self {
        Future::_new(Arc::clone(&self.stateRef))
    }
}
