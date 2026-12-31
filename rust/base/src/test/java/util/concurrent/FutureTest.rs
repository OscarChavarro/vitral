use vitral_base::java::lang::{String, Throwable, ThrowableType};
use vitral_base::java::util::concurrent::atomic::{AtomicInteger, AtomicReference};
use vitral_base::java::util::concurrent::locks::{ReentrantLock, ReentrantReadWriteLock};
use vitral_base::java::util::concurrent::{
    _CompletionState, _submit, ConcurrentLinkedQueue, ExecutionException, Executors, Future,
};

#[test]
fn given_aFutureWithoutTask_when_asked_then_itIsNotDone() {
    let future: Future<i32> = Future::new();
    assert!(!future.isDone());
    assert!(!future.clone().isDone());
}

#[test]
fn given_aTaskThatFailsWithoutMessage_when_asked_then_executionExceptionWithOne() {
    let executor = Executors::newFixedThreadPool(1).unwrap();
    let future: Future<i32> =
        executor.submit(|| -> Result<i32, Throwable> { Err(Throwable::_make::<Throwable>(String::new())) });
    let problem = future.get().unwrap_err();
    assert!(problem.isInstanceOf::<ExecutionException>());
    assert_eq!("Task execution failed", problem.getMessage().to_string());
    assert!(future.isDone());
}

/// The executor of this test runs each task twice, in the thread of the caller.
#[test]
fn given_aTaskThatRunsAgain_when_asked_then_itsFunctionIsCalledOnce() {
    let calls = AtomicInteger::new();
    let future = _submit(
        || -> Result<i32, Throwable> { Ok(calls.incrementAndGet()) },
        |mut task| {
            task.run();
            task.run();
            Ok(())
        },
    );
    assert_eq!(1, future.get().unwrap());
    assert_eq!(1, calls.get());
}

#[test]
fn given_theSharedStates_when_default_then_theyAreNotDone() {
    assert!(!Future::<i32>::default().isDone());
    assert!(!_CompletionState::<i32>::default().getFuture().isDone());
    assert!(ConcurrentLinkedQueue::<i32>::default().isEmpty());
    assert!(AtomicReference::<i32>::default().get().is_none());
    let lock = ReentrantLock::default();
    lock.lock();
    lock.unlock();
    assert!(!ReentrantReadWriteLock::default().isWriteLocked());
}
