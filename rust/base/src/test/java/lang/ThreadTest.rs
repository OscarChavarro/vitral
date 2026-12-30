use std::hint::black_box;
use std::sync::{Arc, Mutex};

use vitral_base::java::lang::{Error, OutOfMemoryError, Runnable, System, Thread, ThrowableType};
use vitral_base::java::util::concurrent::atomic::AtomicLong;
use vitral_base::java::util::concurrent::{Executors, ThreadFactory};

struct Counter {
    runs: Arc<AtomicLong>,
}

impl Runnable for Counter {
    fn run(&mut self) {
        self.runs.incrementAndGet();
    }
}

#[test]
fn ThreadRunsItsTarget() {
    // Arrange
    let runs = Arc::new(AtomicLong::new());
    let mut thread = Thread::new(Counter {
        runs: Arc::clone(&runs),
    });
    thread.setName("counter");

    // Act
    thread.start().unwrap();
    thread.join();

    // Assert
    assert_eq!(1, runs.get());
    assert_eq!("counter", *thread.getName());
}

#[test]
fn ThreadMayDestroyItsOwnObject() {
    // Arrange
    let done = Arc::new(AtomicLong::new());
    let place: Arc<Mutex<Option<Thread>>> = Arc::new(Mutex::new(None));
    let doneOfThread = Arc::clone(&done);
    let placeOfThread = Arc::clone(&place);
    let thread = Thread::new(move || {
        let own = placeOfThread.lock().unwrap().take();
        doneOfThread.set(if own.is_some() { 1 } else { 2 });
        drop(own);
        doneOfThread.addAndGet(10);
    });

    // Act
    place.lock().unwrap().insert(thread).start().unwrap();
    for _ in 0..2000 {
        if done.get() > 10 {
            break;
        }
        Thread::sleep(5);
    }

    // Assert
    assert_eq!(11, done.get());
}

#[test]
fn ThreadHasTheStackThatWasAsked() {
    // Arrange
    let sum = Arc::new(AtomicLong::new());
    let sumOfThread = Arc::clone(&sum);
    let user = move || {
        // The default stack of the system has 8 MB
        let mut room = [0u8; 24 * 1024 * 1024];
        for i in (0..room.len()).step_by(4096) {
            black_box(&mut room)[i] = 1;
            sumOfThread.addAndGet(i64::from(black_box(&room)[i]));
        }
    };
    let mut thread = Thread::new_String_long(user, "stack", 32 * 1024 * 1024);

    // Act
    thread.start().unwrap();
    thread.join();

    // Assert
    assert_eq!(24 * 256, sum.get());
    assert_eq!("stack", *thread.getName());
}

#[test]
fn SleepWaitsAtLeastTheGivenTime() {
    // Arrange
    let wall = System::currentTimeMillis();
    let start = System::nanoTime();

    // Act
    Thread::sleep(5);
    Thread::sleep(0);
    Thread::sleep(-1);
    let elapsed = System::nanoTime() - start;

    // Assert
    assert!(elapsed >= 5000000);
    // After the year 2020
    assert!(wall > 1577836800000);
}

#[test]
fn SleepWaitsLessThanAMillisecond() {
    // Arrange
    let start = System::nanoTime();

    // Act
    Thread::sleep_int(0, 200000).unwrap();
    let elapsed = System::nanoTime() - start;

    // Assert: only the lower bound does not depend on the load of the machine
    assert!(elapsed >= 200000);
}

#[test]
fn SleepRejectsTimesOutOfRange() {
    assert!(Thread::sleep_int(-1, 0).is_err());
    assert!(Thread::sleep_int(0, -1).is_err());
    assert!(Thread::sleep_int(0, 1000000).is_err());
}

#[test]
fn StartFailsWhenTheSystemHasNoRoomForTheThread() {
    // Arrange: a stack that does not fit in the address space
    let runs = Arc::new(AtomicLong::new());
    let counter = Counter {
        runs: Arc::clone(&runs),
    };
    let mut thread = Thread::new_String_long(counter, "huge", 1 << 50);

    // Act
    let problem = thread.start().unwrap_err();
    thread.join();

    // Assert: as in Java, a handler of `Error` gets it
    assert!(problem.isInstanceOf::<Error>());
    assert_eq!(0, runs.get());
}

#[test]
fn PoolEndsItsThreadsWhenOneDoesNotStart() {
    // Arrange
    struct LastIsHuge {
        made: i32,
    }
    impl ThreadFactory for LastIsHuge {
        fn newThread(&mut self, task: Box<dyn Runnable + Send>) -> Thread {
            self.made += 1;
            Thread::new_String_long(task, "pool", if self.made == 3 { 1 << 50 } else { 0 })
        }
    }
    let mut factory = LastIsHuge { made: 0 };

    // Act
    let problem = Executors::newFixedThreadPool_ThreadFactory(3, &mut factory)
        .err()
        .unwrap();

    // Assert
    assert!(problem.isInstanceOf::<OutOfMemoryError>());
    assert_eq!(3, factory.made);
}

#[test]
fn ADestroyedThreadKeepsRunning() {
    // Arrange
    let done = Arc::new(AtomicLong::new());
    let doneOfThread = Arc::clone(&done);
    let mut thread = Thread::new(move || {
        Thread::sleep(5);
        doneOfThread.set(1);
    });

    // Act
    thread.start().unwrap();
    drop(thread);
    for _ in 0..2000 {
        if done.get() == 1 {
            break;
        }
        Thread::sleep(5);
    }

    // Assert
    assert_eq!(1, done.get());
}

#[test]
fn JoinDoesNothingWithoutAThreadToWaitFor() {
    // Arrange
    let runs = Arc::new(AtomicLong::new());
    let mut thread = Thread::new(Counter {
        runs: Arc::clone(&runs),
    });

    // Act
    thread.join();
    let before = runs.get();
    thread.start().unwrap();
    thread.join();
    thread.join();
    drop(thread);

    // Assert: the target ended with the thread and its object
    assert_eq!(0, before);
    assert_eq!(1, Arc::try_unwrap(runs).ok().unwrap().get());
}

#[test]
fn APanicOfTheTargetEndsOnlyItsThread() {
    let mut thread = Thread::new(|| panic!("expected by the test"));
    thread.start().unwrap();
    thread.join();
}
