use std::sync::{Arc, Mutex};

use vitral_base::java::lang::{Runnable, Thread, Throwable, ThrowableType};
use vitral_base::java::util::ArrayList;
use vitral_base::java::util::concurrent::atomic::AtomicLong;
use vitral_base::java::util::concurrent::{Callable, Executors, Future, ThreadFactory};

/// Gives the double of a number; a negative one is an error, which is not an
/// `Exception`, as `java.lang.Error`.
struct ExecutorsTestTask {
    number: i32,
}

impl ExecutorsTestTask {
    fn new(number: i32) -> ExecutorsTestTask {
        ExecutorsTestTask { number }
    }
}

impl Callable<i32> for ExecutorsTestTask {
    fn call(&mut self) -> Result<i32, Throwable> {
        if self.number < 0 {
            return Err(Throwable::_make::<Throwable>("negative number".into()));
        }
        Ok(2 * self.number)
    }
}

struct ExecutorsTestThreadFactory {
    count: i32,
}

impl ThreadFactory for ExecutorsTestThreadFactory {
    fn newThread(&mut self, task: Box<dyn Runnable + Send>) -> Thread {
        self.count += 1;
        Thread::new_String_long(task, "test", 1024 * 1024)
    }
}

#[test]
fn EveryTaskGivesItsResult() {
    // Arrange
    let executor = Executors::newFixedThreadPool(4).unwrap();
    let mut futures: ArrayList<Future<i32>> = ArrayList::new();

    // Act
    for i in 0..100 {
        futures.add(executor.submit(ExecutorsTestTask::new(i)));
    }

    // Assert
    for j in 0..100 {
        assert_eq!(2 * j, futures[i64::from(j)].get().unwrap());
    }
}

#[test]
fn TheFailureOfATaskIsThrownByItsFuture() {
    // Arrange
    let executor = Executors::newFixedThreadPool(2).unwrap();

    // Act
    let failed = executor.submit(ExecutorsTestTask::new(-1));
    let next = executor.submit(ExecutorsTestTask::new(3));
    let problem = failed.get().unwrap_err();

    // Assert
    assert_eq!("negative number", *problem.getMessage());
    assert_eq!(6, next.get().unwrap());
}

#[test]
fn TheFactoryMakesTheThreads() {
    // Arrange
    let mut factory = ExecutorsTestThreadFactory { count: 0 };

    // Act
    let executor = Executors::newFixedThreadPool_ThreadFactory(3, &mut factory).unwrap();
    let result = executor.submit(ExecutorsTestTask::new(21)).get().unwrap();

    // Assert
    assert_eq!(3, factory.count);
    assert_eq!(42, result);

    // Act
    executor.shutdownNow();

    // Assert
    let problem = executor.submit(ExecutorsTestTask::new(1)).get().unwrap_err();
    assert_eq!("executor rejected task", *problem.getMessage());
}

/// Fails with something that is not an exception of Java.
fn foreignFailure() -> Result<i32, Throwable> {
    panic!("expected by the test")
}

/// Tells that it has started, and waits until it can end.
#[derive(Clone)]
struct WaitingTask {
    started: Arc<AtomicLong>,
    canEnd: Arc<AtomicLong>,
}

impl Callable<i32> for WaitingTask {
    fn call(&mut self) -> Result<i32, Throwable> {
        self.started.set(1);
        while self.canEnd.get() == 0 {
            Thread::sleep(1);
        }
        Ok(7)
    }
}

#[test]
fn AnyFailureEndsTheFuture() {
    // Arrange
    let executor = Executors::newFixedThreadPool(1).unwrap();

    // Act
    let future = executor.submit(foreignFailure);

    // Assert
    assert_eq!("unknown exception", *future.get().unwrap_err().getMessage());
    assert!(future.isDone());
    // The thread takes the next task
    assert_eq!(4, executor.submit(ExecutorsTestTask::new(2)).get().unwrap());
}

#[test]
fn ShutdownNowCancelsTheWaitingTasks() {
    // Arrange
    let task = WaitingTask {
        started: Arc::new(AtomicLong::new()),
        canEnd: Arc::new(AtomicLong::new()),
    };
    let executor = Executors::newFixedThreadPool(1).unwrap();
    let running = executor.submit(task.clone());
    while task.started.get() == 0 {
        Thread::sleep(1);
    }
    let waiting = executor.submit(task.clone());
    // The task ends when the waiting one is cancelled, that is, during the shutdown
    let mut releaser = Thread::new({
        let (waiting, canEnd) = (waiting.clone(), Arc::clone(&task.canEnd));
        move || {
            let _ = waiting.get();
            canEnd.set(1);
        }
    });
    releaser.start().unwrap();

    // Act
    executor.shutdownNow();
    releaser.join();

    // Assert
    assert_eq!(7, running.get().unwrap());
    assert_eq!("task was cancelled", *waiting.get().unwrap_err().getMessage());
    // An executor that has ended does not take more tasks
    assert!(executor.submit(foreignFailure).get().is_err());
}

#[test]
fn AtomicLongGivesThePreviousValue() {
    // Arrange
    let value = AtomicLong::new_long(5);

    // Act / Assert
    assert_eq!(5, value.getAndIncrement());
    assert_eq!(6, value.getAndAdd(4));
    assert_eq!(10, value.getAndSet(-1));
    assert_eq!(-1, value.get());
}

/// After `get`, what the task shared belongs only to the caller.
#[test]
fn ATaskIsDestroyedBeforeItsFutureEnds() {
    let executor = Executors::newFixedThreadPool(2).unwrap();
    for i in 0..200 {
        let data = Arc::new(Mutex::new(0));
        let dataOfTask = Arc::clone(&data);
        let future = executor.submit(move || {
            *dataOfTask.lock().unwrap() = i;
            Ok(())
        });

        future.get().unwrap();

        assert_eq!(i, Arc::try_unwrap(data).unwrap().into_inner().unwrap());
    }
}

#[test]
fn AScopedPoolRunsTasksThatReadAndWriteWhatTheCallerHas() {
    // Arrange
    let scene: Vec<i64> = (0..1000).collect();
    let mut image = vec![0i64; 1000];

    // Act
    let sums: Vec<i64> = Executors::_scopedThreadPool(4, |executor| {
        let futures: Vec<Future<i64>> = image
            .chunks_mut(100)
            .enumerate()
            .map(|(number, tile)| {
                let scene = &scene;
                executor.submit(move || {
                    for (i, pixel) in tile.iter_mut().enumerate() {
                        *pixel = 2 * scene[100 * number + i];
                    }
                    Ok(tile.iter().sum())
                })
            })
            .collect();
        futures.iter().map(|future| future.get().unwrap()).collect()
    })
    .unwrap();

    // Assert
    assert_eq!(10, sums.len());
    assert_eq!(999000, sums.iter().sum::<i64>());
    assert!(image.iter().enumerate().all(|(i, &pixel)| pixel == 2 * i as i64));
}

#[test]
fn AScopedPoolWaitsForItsTasksAndKeepsTheirFailures() {
    // Arrange
    let runs = AtomicLong::new();

    // Act
    let failed = Executors::_scopedThreadPool(2, |executor| {
        let failed = executor.submit(foreignFailure);
        for _ in 0..50 {
            executor.submit(|| {
                runs.incrementAndGet();
                Ok(())
            });
        }
        failed
    })
    .unwrap();

    // Assert
    assert_eq!(50, runs.get());
    assert!(failed.get().is_err());
}

#[test]
fn AScopedPoolThatIsShutDownCancelsTheWaitingTasks() {
    let started = AtomicLong::new();
    let canEnd = AtomicLong::new();
    let wait = || {
        started.set(1);
        while canEnd.get() == 0 {
            Thread::sleep(1);
        }
        Ok(7)
    };

    let (running, waiting, late) = Executors::_scopedThreadPool(1, |executor| {
        let running = executor.submit(wait);
        while started.get() == 0 {
            Thread::sleep(1);
        }
        let waiting = executor.submit(wait);
        executor.shutdownNow();
        let late = executor.submit(wait);
        canEnd.set(1);
        (running, waiting, late)
    })
    .unwrap();

    assert_eq!(7, running.get().unwrap());
    assert_eq!("task was cancelled", *waiting.get().unwrap_err().getMessage());
    assert_eq!("executor rejected task", *late.get().unwrap_err().getMessage());
}

#[test]
fn AScopedPoolEndsWhenItsBodyPanics() {
    let result = std::panic::catch_unwind(|| {
        Executors::_scopedThreadPool(2, |_| {
            panic!("expected by the test");
        })
    });
    assert!(result.is_err());
}
