// The expected values are those of JDK 17

use std::panic::{AssertUnwindSafe, catch_unwind};
use std::process::Command;
use std::sync::{Arc, Mutex};

use vitral_base::java::lang::{IllegalArgumentException, Thread, ThrowableType};
use vitral_base::java::util::ArrayList;
use vitral_base::java::util::concurrent::atomic::{AtomicInteger, AtomicLong};
use vitral_base::java::util::function::IntConsumer;
use vitral_base::java::util::stream::IntStream;

/// An action written as a class.
#[derive(Clone, Copy)]
struct AddingAction<'a> {
    sumRef: &'a AtomicLong,
}

impl IntConsumer for AddingAction<'_> {
    type Result = ();

    fn accept(&self, value: i32) {
        self.sumRef.addAndGet(i64::from(value));
    }
}

/// Runs a parallel loop and says whether each index was seen exactly once.
fn isEachIndexSeenOnce(start: i32, end: i32) -> bool {
    let seen: Vec<AtomicInteger> = (start..end).map(|_| AtomicInteger::new()).collect();
    IntStream::range(start, end).parallel().forEach(|i: i32| {
        seen[(i - start) as usize].incrementAndGet();
    });
    seen.iter().all(|count| count.get() == 1)
}

#[test]
fn given_sequentialRange_when_forEach_then_theNumbersComeInOrder() {
    // Arrange
    let numbers = Mutex::new(ArrayList::new());

    // Act
    IntStream::range(-2, 3).forEach(|i: i32| {
        numbers.lock().unwrap().add(i);
    });

    // Assert
    let numbers = numbers.into_inner().unwrap();
    assert_eq!(5, numbers.size());
    for i in 0..5 {
        assert_eq!(i - 2, numbers[i64::from(i)]);
    }
}

#[test]
fn given_emptyOrInvertedRange_when_forEach_then_nothingIsCalled() {
    // Arrange
    let calls = AtomicInteger::new();
    let count = |_: i32| {
        calls.incrementAndGet();
    };

    // Act
    IntStream::range(4, 4).parallel().forEach(count);
    IntStream::range(4, -4).parallel().forEach(count);
    IntStream::range(4, -4).forEach(count);

    // Assert
    assert_eq!(0, calls.get());
}

#[test]
fn given_rangesOfManySizes_when_parallelForEach_then_eachNumberIsSeenOnce() {
    // Act and assert
    assert!(isEachIndexSeenOnce(0, 1));
    assert!(isEachIndexSeenOnce(0, 2));
    assert!(isEachIndexSeenOnce(-50, 50));
    assert!(isEachIndexSeenOnce(7, 1031));
    assert!(isEachIndexSeenOnce(0, 1000003));
    assert!(isEachIndexSeenOnce(i32::MAX - 1000, i32::MAX));
}

#[test]
fn given_manyShortLoops_when_parallelForEach_then_noneIsLost() {
    // Arrange
    let sum = AtomicLong::new();

    // Act
    for _ in 0..5000 {
        IntStream::range(0, 5).parallel().forEach(|i: i32| {
            sum.addAndGet(i64::from(i));
        });
    }

    // Assert
    assert_eq!(50000, sum.get());
}

#[test]
fn given_loopsInsideLoops_when_parallelForEach_then_theyAllEnd() {
    // Arrange
    let calls = AtomicLong::new();

    // Act
    IntStream::range(0, 100).parallel().forEach(|_: i32| {
        IntStream::range(0, 20).parallel().forEach(|_: i32| {
            IntStream::range(0, 10).parallel().forEach(|_: i32| {
                calls.incrementAndGet();
            });
        });
    });

    // Assert
    assert_eq!(20000, calls.get());
}

#[test]
fn given_severalThreads_when_eachOneRunsLoops_then_eachOneGetsItsResult() {
    // Arrange
    let mut sums = ArrayList::new();
    let mut threads = ArrayList::new();

    // Act
    for _ in 0..8 {
        let sum = Arc::new(AtomicLong::new());
        sums.add(Arc::clone(&sum));
        let mut thread = Thread::new(move || {
            for _ in 0..200 {
                IntStream::range(0, 100).parallel().forEach(|i: i32| {
                    sum.addAndGet(i64::from(i));
                });
            }
        });
        thread.start().unwrap();
        threads.add(thread);
    }
    for mut thread in threads {
        thread.join();
    }

    // Assert
    for sum in &sums {
        assert_eq!(200 * 4950, sum.get());
    }
}

#[test]
fn given_failingAction_when_parallelForEach_then_theCallerGetsItsExceptionAfterTheOtherCalls() {
    // Arrange
    let running = AtomicInteger::new();

    for _ in 0..50 {
        // Act
        let result = IntStream::range(0, 500).parallel().forEach(|i: i32| {
            running.incrementAndGet();
            let result = if i % 100 == 37 {
                Err(IllegalArgumentException::new("wrong number"))
            } else {
                Ok(())
            };
            running.decrementAndGet();
            result
        });

        // Assert: with its own type, and no call goes on
        assert_eq!("wrong number", *result.unwrap_err().getMessage());
        assert_eq!(0, running.get());
    }
    assert!(isEachIndexSeenOnce(0, 500));
}

#[test]
fn given_failingAction_when_sequentialForEach_then_theNextCallsAreNotMade() {
    // Arrange
    let calls = AtomicInteger::new();

    // Act
    let result = IntStream::range(0, 10).forEach(|i: i32| {
        calls.incrementAndGet();
        if i == 3 {
            return Err(IllegalArgumentException::new("wrong number"));
        }
        Ok(())
    });

    // Assert
    assert_eq!("wrong number", *result.unwrap_err().getMessage());
    assert_eq!(4, calls.get());
}

#[test]
fn given_panickingAction_when_parallelForEach_then_theCallerGetsItsPanic() {
    // Act
    let result = catch_unwind(AssertUnwindSafe(|| {
        IntStream::range(0, 500).parallel().forEach(|i: i32| {
            if i == 37 {
                panic!("expected by the test");
            }
        });
    }));

    // Assert
    let panic = result.unwrap_err();
    assert_eq!(Some(&"expected by the test"), panic.downcast_ref::<&str>());
    assert!(isEachIndexSeenOnce(0, 500));
}

#[test]
fn given_actionWrittenAsAClass_when_forEach_then_itsMethodIsCalled() {
    // Arrange
    let sum = AtomicLong::new();
    let action = AddingAction { sumRef: &sum };

    // Act
    IntStream::range(0, 101).parallel().forEach(action);
    IntStream::range(0, 101).forEach(action);

    // Assert
    assert_eq!(2 * 5050, sum.get());
}

#[test]
fn given_stream_when_itsModeChanges_then_theLastOneStays() {
    // Arrange
    let stream = IntStream::range(0, 3);

    // Assert
    assert!(!stream.isParallel());
    let stream = stream.parallel();
    assert!(stream.isParallel());
    assert!(!stream.sequential().isParallel());
}

#[test]
fn given_actionThatCanFail_when_itDoesNot_then_theLoopIsCompleted() {
    for stream in [IntStream::range(0, 100), IntStream::range(0, 100).parallel()] {
        // Arrange
        let sum = AtomicLong::new();

        // Act
        let result = stream.forEach(|i: i32| -> Result<(), IllegalArgumentException> {
            sum.addAndGet(i64::from(i));
            Ok(())
        });

        // Assert
        assert!(result.is_ok());
        assert_eq!(4950, sum.get());
    }
}

/// Name of the variable that makes `childProgram` work.
const TASK: &str = "VITRAL_TEST_CHILD";

/// It is not a test, but the program that the next one runs.
#[test]
fn childProgram() {
    if std::env::var(TASK).as_deref() == Ok("loopWithoutThreads") {
        assert!(isEachIndexSeenOnce(0, 1000));
        assert!(isEachIndexSeenOnce(0, 1000));
    }
}

/// The limit is of another process, whose user can not have more threads.
#[test]
fn given_aSystemWithoutMoreThreads_when_parallelForEach_then_theCallingThreadMakesAllTheCalls() {
    // Arrange: the shells have different options for this limit
    let script = "ulimit -u 1 2> /dev/null || ulimit -p 1 2> /dev/null; exec \"$0\" \"$@\"";
    let mut command = Command::new("sh");
    command
        .args(["-c", script])
        .arg(std::env::current_exe().unwrap())
        .args([
            "java::util::stream::IntStreamTest::childProgram",
            "--exact",
            "--test-threads=1",
        ])
        .env(TASK, "loopWithoutThreads");

    // Act
    let output = command.output().unwrap();

    // Assert
    assert!(output.status.success(), "{}", String::from_utf8_lossy(&output.stdout));
}
