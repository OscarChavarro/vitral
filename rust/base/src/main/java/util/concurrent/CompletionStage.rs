use std::panic::{AssertUnwindSafe, catch_unwind};
use std::sync::{Arc, Mutex, MutexGuard, PoisonError};

use crate::java::lang::{Exception, String, Throwable, ThrowableType, Void};
use crate::java::util::ArrayList;
use crate::java::util::concurrent::{_FutureState, Future};
use crate::java::util::function::Function;

/// What a `CompletionStage` does when the one before it ends (internal to it).
trait CompletionAction<T>: Send {
    fn completed(&self, value: T);
    fn failed(&self, message: String);
}

/// The result state shared by the copies of a `CompletionStage` and by the task that
/// completes it (internal to both), in an `Arc`.
pub struct _CompletionState<T> {
    futureRef: Arc<_FutureState<T>>,
    /// Destroyed after they run in `finish`, or with this object. Its lock is taken
    /// before the one of the future.
    actions: Mutex<ArrayList<Box<dyn CompletionAction<T>>>>,
}

impl<T: Clone + Send + 'static> _CompletionState<T> {
    pub fn new() -> _CompletionState<T> {
        _CompletionState {
            futureRef: Arc::new(_FutureState::new()),
            actions: Mutex::new(ArrayList::new()),
        }
    }

    fn getActions(&self) -> MutexGuard<'_, ArrayList<Box<dyn CompletionAction<T>>>> {
        self.actions.lock().unwrap_or_else(PoisonError::into_inner)
    }

    /// The stage has a result when it is called.
    fn runAndDelete(&self, action: Box<dyn CompletionAction<T>>) {
        match self.futureRef.waitResult() {
            Ok(value) => action.completed(value),
            Err(message) => action.failed(message),
        }
    }

    fn finish(&self, result: Result<T, String>) {
        let mut actions = self.getActions();
        if !self.futureRef.finish(result) {
            return;
        }
        let pending = std::mem::take(&mut *actions);
        drop(actions);
        // Out of the lock, as they can use this stage
        for action in pending {
            self.runAndDelete(action);
        }
    }

    pub fn getFuture(&self) -> &Arc<_FutureState<T>> {
        &self.futureRef
    }

    /// Gives the result; only the first one counts, as in Java.
    pub fn complete(&self, value: T) {
        self.finish(Ok(value));
    }

    /// As `complete`, for a failure.
    pub fn completeExceptionally(&self, message: impl AsRef<[u8]>) {
        self.finish(Err(String::from(message.as_ref())));
    }

    /// Runs the action when there is a result: now if there is one already.
    fn whenDone(&self, action: impl CompletionAction<T> + 'static) {
        let mut actions = self.getActions();
        if !self.futureRef.isDone() {
            actions.add(Box::new(action));
            return;
        }
        drop(actions);
        self.runAndDelete(Box::new(action));
    }

    /// Gives the result of a function: its value or its exception. A panic of the
    /// function is also a failure.
    fn completeWith(&self, function: impl FnOnce() -> Result<T, Throwable>) {
        match catch_unwind(AssertUnwindSafe(function)) {
            Ok(Ok(value)) => self.complete(value),
            Ok(Err(problem)) => self.completeExceptionally(problem.getMessage()),
            Err(_) => self.completeExceptionally("unknown exception"),
        }
    }
}

impl<T: Clone + Send + 'static> Default for _CompletionState<T> {
    fn default() -> Self {
        _CompletionState::new()
    }
}

/// The action of `thenApply` and, with `Void`, the one of `thenAccept`.
struct ApplyAction<T, R> {
    nextRef: Arc<_CompletionState<R>>,
    mapper: Function<T, Result<R, Throwable>>,
}

impl<T, R: Clone + Send + 'static> CompletionAction<T> for ApplyAction<T, R> {
    fn completed(&self, value: T) {
        self.nextRef.completeWith(|| self.mapper.apply(value));
    }

    fn failed(&self, message: String) {
        self.nextRef.completeExceptionally(message);
    }
}

/// The action of `exceptionally`.
struct RecoverAction<T> {
    nextRef: Arc<_CompletionState<T>>,
    recover: Function<Throwable, Result<T, Throwable>>,
}

impl<T: Clone + Send + 'static> CompletionAction<T> for RecoverAction<T> {
    fn completed(&self, value: T) {
        self.nextRef.complete(value);
    }

    fn failed(&self, message: String) {
        self.nextRef
            .completeWith(|| self.recover.apply(Exception::new(message).into()));
    }
}

/// Emulation of `java.util.concurrent.CompletionStage`, with what the port uses of
/// its implementation, `CompletableFuture`: a result that will be ready later, and
/// what to do then. The copies of a stage share its result.
///
/// The functions run in the thread that completes the stage, or at once when it is
/// already complete. A stage whose function throws an exception, or that comes after
/// one that failed, fails too.
///
/// Deviations from Java: of an exception only its message is kept; a stage without a
/// value has a `None` of `Void`.
///
/// Rust port note: the functions return a `Result`, whose `Err` is the exception that
/// they throw in C++. So the one of `thenAccept` is a `Function` and not a
/// `Consumer`, which has no result.
pub struct CompletionStage<T> {
    stateRef: Arc<_CompletionState<T>>,
}

impl<T: Clone + Send + 'static> CompletionStage<T> {
    /// A stage that ends when its state is completed.
    pub fn new(stateRef: Arc<_CompletionState<T>>) -> CompletionStage<T> {
        CompletionStage { stateRef }
    }

    /// A stage with the result of the function for the value of this one.
    pub fn thenApply<R: Clone + Send + 'static>(
        &self,
        mapper: Function<T, Result<R, Throwable>>,
    ) -> CompletionStage<R> {
        let nextRef = Arc::new(_CompletionState::new());
        self.stateRef.whenDone(ApplyAction {
            nextRef: Arc::clone(&nextRef),
            mapper,
        });
        CompletionStage::new(nextRef)
    }

    /// A stage that ends after the function took the value of this one.
    pub fn thenAccept(&self, consumer: Function<T, Result<(), Throwable>>) -> CompletionStage<Option<Void>> {
        self.thenApply(Function::new(move |value| consumer.apply(value).map(|()| None)))
    }

    /// A stage with the value of this one or, if it failed, the one that the function
    /// gives for the exception.
    pub fn exceptionally(&self, recover: Function<Throwable, Result<T, Throwable>>) -> CompletionStage<T> {
        let nextRef = Arc::new(_CompletionState::new());
        self.stateRef.whenDone(RecoverAction {
            nextRef: Arc::clone(&nextRef),
            recover,
        });
        CompletionStage::new(nextRef)
    }

    /// The result as a future, to wait for it.
    pub fn toCompletableFuture(&self) -> Future<T> {
        Future::_new(Arc::clone(self.stateRef.getFuture()))
    }

    /// As Java `CompletableFuture.completedFuture`.
    pub fn completedFuture(value: T) -> CompletionStage<T> {
        let stateRef = Arc::new(_CompletionState::new());
        stateRef.complete(value);
        CompletionStage::new(stateRef)
    }

    /// As Java `CompletableFuture.failedFuture`.
    pub fn failedFuture(problem: &impl ThrowableType) -> CompletionStage<T> {
        let stateRef = Arc::new(_CompletionState::new());
        stateRef.completeExceptionally(problem.getMessage());
        CompletionStage::new(stateRef)
    }
}

impl<T> Clone for CompletionStage<T> {
    fn clone(&self) -> Self {
        CompletionStage {
            stateRef: Arc::clone(&self.stateRef),
        }
    }
}
