use std::panic::{AssertUnwindSafe, catch_unwind};
use std::sync::Arc;

use crate::java::lang::{String, ThrowableType};
use crate::java::util::concurrent::{_FutureState, Callable, Future};

/// A submitted task (internal to the executors). It is destroyed after it runs, or
/// without running when the executor ends.
pub trait _TaskBase: Send {
    fn run(&mut self);
}

/// Emulation of `java.util.concurrent.ExecutorService`: runs the submitted tasks.
///
/// Rust port note: the executor may outlive the caller, so a task has what it uses by
/// value or in an `Arc`. The tasks that use the data of the caller by reference go
/// to `Executors::_scopedThreadPool`.
pub trait ExecutorService: Send + Sync {
    /// Takes the task, or gives it back when the executor has ended.
    fn _enqueue(&self, task: Box<dyn _TaskBase>) -> Result<(), Box<dyn _TaskBase>>;

    /// Ends the executor: the tasks that did not start never run, and it waits for
    /// the others.
    fn shutdownNow(&self);
}

impl dyn ExecutorService {
    /// Runs the task in a thread of the executor.
    pub fn submit<T: Send + 'static>(&self, callable: impl Callable<T> + Send + 'static) -> Future<T> {
        _submit(callable, |task| self._enqueue(task))
    }
}

/// Gives a task to an executor, with its operation `enqueue`.
pub fn _submit<'env, T: Send + 'env>(
    callable: impl Callable<T> + Send + 'env,
    enqueue: impl FnOnce(Box<dyn _TaskBase + 'env>) -> Result<(), Box<dyn _TaskBase + 'env>>,
) -> Future<T> {
    let stateRef = Arc::new(_FutureState::new());
    let task = Box::new(TaskImpl {
        callable_: Some(callable),
        stateRef: Arc::clone(&stateRef),
    });
    if let Err(rejected) = enqueue(task) {
        stateRef.finish(Err(String::from("executor rejected task")));
        drop(rejected);
    }
    Future::_new(stateRef)
}

/// The task of a `Callable`, that completes its future.
struct TaskImpl<T, C> {
    callable_: Option<C>,
    stateRef: Arc<_FutureState<T>>,
}

impl<T: Send, C: Callable<T> + Send> _TaskBase for TaskImpl<T, C> {
    fn run(&mut self) {
        let Some(mut callable) = self.callable_.take() else {
            return;
        };
        // The callable is destroyed before the future ends: who waits for the future
        // is then the only one that has what they shared
        let result = catch_unwind(AssertUnwindSafe(move || callable.call()));
        self.stateRef.finish(match result {
            Ok(Ok(value)) => Ok(value),
            Ok(Err(problem)) => Err(problem.getMessage().clone()),
            Err(_) => Err(String::from("unknown exception")),
        });
    }
}

impl<T, C> Drop for TaskImpl<T, C> {
    /// Destroyed without running (`shutdownNow` drops the pending tasks): its future
    /// ends as Java's cancelled one does, instead of making `get` wait forever.
    fn drop(&mut self) {
        if self.callable_.is_some() {
            self.stateRef.finish(Err(String::from("task was cancelled")));
        }
    }
}
