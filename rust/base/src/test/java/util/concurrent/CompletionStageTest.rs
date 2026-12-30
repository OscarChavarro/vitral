use std::sync::{Arc, Mutex};
use std::thread::ThreadId;

use vitral_base::java::lang::{IllegalStateException, String, Thread, Throwable, ThrowableType};
use vitral_base::java::util::concurrent::atomic::AtomicInteger;
use vitral_base::java::util::concurrent::{_CompletionState, CompletionStage};
use vitral_base::java::util::function::Function;

#[test]
fn given_aStageOfAnotherThread_when_chaining_then_theResultsFollow() {
    // Arrange
    let stateRef = Arc::new(_CompletionState::new());
    let first = CompletionStage::new(Arc::clone(&stateRef));
    let accepted = Arc::new(AtomicInteger::new());
    let second = first.thenApply(Function::new(|value: i32| Ok(String::valueOf(value + 1))));
    let last = second.thenAccept(Function::new({
        let accepted = Arc::clone(&accepted);
        move |text: String| {
            accepted.set(text.length());
            Ok(())
        }
    }));
    let mut thread = Thread::new({
        let stateRef = Arc::clone(&stateRef);
        move || {
            Thread::sleep(20);
            stateRef.complete(20);
        }
    });

    // Act
    thread.start().unwrap();

    // Assert
    assert_eq!("21", second.toCompletableFuture().get().unwrap());
    assert!(last.toCompletableFuture().get().unwrap().is_none());
    assert_eq!(2, accepted.get());
    thread.join();
    stateRef.complete(99);
    assert_eq!(20, first.toCompletableFuture().get().unwrap());
}

#[test]
fn given_aFailure_when_chaining_then_onlyExceptionallyRuns() {
    // Arrange
    let calls = Arc::new(AtomicInteger::new());
    let failed: CompletionStage<i32> = CompletionStage::completedFuture(1)
        .thenApply(Function::new(|_: i32| Err(IllegalStateException::new("bad").into())));

    // Act
    let next = failed.thenApply(Function::new({
        let calls = Arc::clone(&calls);
        move |value: i32| {
            calls.incrementAndGet();
            Ok(value)
        }
    }));
    let recovered = next.exceptionally(Function::new(|problem: Throwable| Ok(problem.getMessage().length())));

    // Assert
    assert_eq!("bad", *next.toCompletableFuture().get().unwrap_err().getMessage());
    assert_eq!(0, calls.get());
    assert_eq!(3, recovered.toCompletableFuture().get().unwrap());
    let recoveredAgain = recovered.exceptionally(Function::new(|_| Ok(0)));
    assert_eq!(3, recoveredAgain.toCompletableFuture().get().unwrap());
    let failedFuture = CompletionStage::<i32>::failedFuture(&IllegalStateException::new("x"));
    assert!(failedFuture.toCompletableFuture().get().is_err());
}

#[test]
fn given_severalActions_when_completed_then_theyRunInOrderInTheThreadThatCompletes() {
    // Arrange
    let stateRef = Arc::new(_CompletionState::new());
    let stage = CompletionStage::new(Arc::clone(&stateRef));
    let calls: Arc<Mutex<Vec<(i32, ThreadId)>>> = Arc::new(Mutex::new(Vec::new()));
    let register = |number: i32| {
        let calls = Arc::clone(&calls);
        stage.thenAccept(Function::new(move |_: i32| {
            calls.lock().unwrap().push((number, std::thread::current().id()));
            Ok(())
        }))
    };
    for number in 0..3 {
        register(number);
    }
    let completer = Arc::new(Mutex::new(None));
    let mut thread = Thread::new({
        let completer = Arc::clone(&completer);
        move || {
            *completer.lock().unwrap() = Some(std::thread::current().id());
            stateRef.complete(1);
        }
    });

    // Act
    thread.start().unwrap();
    thread.join();
    register(3);

    // Assert: the last one runs at once, in the thread that adds it
    let other = completer.lock().unwrap().unwrap();
    let own = std::thread::current().id();
    assert_eq!(
        vec![(0, other), (1, other), (2, other), (3, own)],
        *calls.lock().unwrap()
    );
}

#[test]
fn given_aPanicOfAFunction_when_completed_then_onlyItsStageFails() {
    // Arrange
    let stateRef = Arc::new(_CompletionState::new());
    let stage = CompletionStage::new(Arc::clone(&stateRef));
    let wrong: CompletionStage<i32> = stage.thenApply(Function::new(|_: i32| panic!("expected by the test")));
    let right = stage.thenApply(Function::new(|value: i32| Ok(value + 1)));

    // Act
    stateRef.complete(1);

    // Assert
    assert!(wrong.toCompletableFuture().get().is_err());
    assert_eq!(2, right.toCompletableFuture().get().unwrap());
}

/// An action may add others to the stage that runs it.
#[test]
fn given_anActionThatUsesItsStage_when_completed_then_itIsFree() {
    let stateRef = Arc::new(_CompletionState::new());
    let stage = CompletionStage::new(Arc::clone(&stateRef));
    let inner = stage.clone();
    let nested = stage.thenApply(Function::new(move |value: i32| {
        let next = inner.thenApply(Function::new(|value: i32| Ok(value * 10)));
        Ok(value + next.toCompletableFuture().get()?)
    }));

    stateRef.complete(2);

    assert_eq!(22, nested.toCompletableFuture().get().unwrap());
}
