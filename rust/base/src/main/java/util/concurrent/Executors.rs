use std::sync::{Arc, Condvar, Mutex, MutexGuard, PoisonError};
use std::thread;

use crate::java::lang::{OutOfMemoryError, Runnable, Thread};
use crate::java::util::ArrayDeque;
use crate::java::util::ArrayList;
use crate::java::util::concurrent::{_TaskBase, _submit, Callable, ExecutorService, Future, ThreadFactory};

/// Emulation of `java.util.concurrent.Executors`.
pub struct Executors;

impl Executors {
    /// An error when the system can not make the threads.
    pub fn newFixedThreadPool(numberOfThreads: i32) -> Result<Box<dyn ExecutorService>, OutOfMemoryError> {
        Executors::newFixedThreadPool_ThreadFactory(numberOfThreads, &mut DefaultThreadFactory)
    }

    /// `threadFactory`: makes the threads of the pool. It is only used during this
    /// call: unlike in Java, every thread starts with the pool.
    pub fn newFixedThreadPool_ThreadFactory(
        numberOfThreads: i32,
        threadFactory: &mut dyn ThreadFactory,
    ) -> Result<Box<dyn ExecutorService>, OutOfMemoryError> {
        Ok(Box::new(FixedThreadPoolExecutor::new(numberOfThreads, threadFactory)?))
    }

    /// Runs `body` with a pool whose tasks may use by reference what the caller has,
    /// such as a scene that all of them read. When `body` ends, it waits for all the
    /// submitted tasks and gives the result of `body`.
    ///
    /// It is an addition of the Rust port: in C++ any task may have references, but
    /// here the tasks of `newFixedThreadPool` can not, because that pool may outlive
    /// what they refer to. The threads of this one only live during the call.
    pub fn _scopedThreadPool<'env, R>(
        numberOfThreads: i32,
        body: impl FnOnce(&_ScopedExecutor<'env>) -> R,
    ) -> Result<R, OutOfMemoryError> {
        let executor = _ScopedExecutor {
            tasks: TaskQueue::new(),
        };
        thread::scope(|scope| {
            // Also when a thread does not start or `body` panics: without it the
            // threads would never end
            let _ending = EndOfScope(&executor);
            for _ in 0..numberOfThreads.max(1) {
                thread::Builder::new()
                    .stack_size(Thread::_DEFAULT_STACK_SIZE)
                    .spawn_scoped(scope, || executor.tasks.runTasks())
                    .map_err(|_| Thread::_outOfThreads())?;
            }
            let result = body(&executor);
            executor.tasks.stop();
            Ok(result)
        })
    }
}

struct DefaultThreadFactory;

impl ThreadFactory for DefaultThreadFactory {
    fn newThread(&mut self, task: Box<dyn Runnable + Send>) -> Thread {
        Thread::new(task)
    }
}

/// The tasks that wait for a thread.
struct PendingTasks<'env> {
    queue: ArrayDeque<Box<dyn _TaskBase + 'env>>,
    stopped: bool,
}

/// The queue that the threads of an executor share.
struct TaskQueue<'env> {
    tasks: Mutex<PendingTasks<'env>>,
    /// There is a task in the queue, or the threads have to end.
    workAvailable: Condvar,
}

impl<'env> TaskQueue<'env> {
    fn new() -> TaskQueue<'env> {
        TaskQueue {
            tasks: Mutex::new(PendingTasks {
                queue: ArrayDeque::new(),
                stopped: false,
            }),
            workAvailable: Condvar::new(),
        }
    }

    fn getTasks(&self) -> MutexGuard<'_, PendingTasks<'env>> {
        self.tasks.lock().unwrap_or_else(PoisonError::into_inner)
    }

    /// Waits for a task, or gives `None` when there will be no more.
    fn take(&self) -> Option<Box<dyn _TaskBase + 'env>> {
        let mut tasks = self.getTasks();
        while tasks.queue.isEmpty() && !tasks.stopped {
            tasks = self.workAvailable.wait(tasks).unwrap_or_else(PoisonError::into_inner);
        }
        tasks.queue.pollFirst()
    }

    /// Body of the threads of the pool.
    fn runTasks(&self) {
        while let Some(mut task) = self.take() {
            task.run();
        }
    }

    fn add(&self, task: Box<dyn _TaskBase + 'env>) -> Result<(), Box<dyn _TaskBase + 'env>> {
        let mut tasks = self.getTasks();
        if tasks.stopped {
            return Err(task);
        }
        tasks.queue.addLast(task);
        drop(tasks);
        // Out of the lock, so that the thread that wakes up finds it free
        self.workAvailable.notify_one();
        Ok(())
    }

    /// Does not take more tasks. False when it was already so.
    fn stop(&self) -> bool {
        let first = !std::mem::replace(&mut self.getTasks().stopped, true);
        self.workAvailable.notify_all();
        first
    }

    /// As `stop`, and as in Java, the tasks that did not start never run.
    fn stopNow(&self) -> bool {
        let first = self.stop();
        // Destroyed out of the lock, as they may use the executor
        let dropped = std::mem::take(&mut self.getTasks().queue);
        drop(dropped);
        first
    }
}

/// The executor of `Executors::newFixedThreadPool`. Its threads take the tasks of
/// the queue until the shutdown.
///
/// Rust port note: in C++ the threads run the executor itself; here they share only
/// its queue.
struct FixedThreadPoolExecutor {
    tasks: Arc<TaskQueue<'static>>,
    /// Joined in `shutdownNow`, called also when the executor is destroyed.
    workers: Mutex<ArrayList<Thread>>,
}

impl FixedThreadPoolExecutor {
    fn new(
        numberOfThreads: i32,
        threadFactory: &mut dyn ThreadFactory,
    ) -> Result<FixedThreadPoolExecutor, OutOfMemoryError> {
        let tasks = Arc::new(TaskQueue::new());
        let mut workers = ArrayList::new();
        for _ in 0..numberOfThreads.max(1) {
            let tasksOfThread = Arc::clone(&tasks);
            workers.add(threadFactory.newThread(Box::new(move || tasksOfThread.runTasks())));
        }
        let executor = FixedThreadPoolExecutor {
            tasks,
            workers: Mutex::new(workers),
        };
        // With an error, the destruction of the executor ends the threads that did
        // start
        for worker in &mut *executor.getWorkers() {
            worker.start()?;
        }
        Ok(executor)
    }

    fn getWorkers(&self) -> MutexGuard<'_, ArrayList<Thread>> {
        self.workers.lock().unwrap_or_else(PoisonError::into_inner)
    }
}

impl ExecutorService for FixedThreadPoolExecutor {
    fn _enqueue(&self, task: Box<dyn _TaskBase>) -> Result<(), Box<dyn _TaskBase>> {
        self.tasks.add(task)
    }

    fn shutdownNow(&self) {
        if !self.tasks.stopNow() {
            return;
        }
        let workers = std::mem::take(&mut *self.getWorkers());
        for mut worker in workers {
            worker.join();
        }
    }
}

impl Drop for FixedThreadPoolExecutor {
    fn drop(&mut self) {
        self.shutdownNow();
    }
}

/// The executor of `Executors::_scopedThreadPool`: as an `ExecutorService`, with
/// tasks that may use what lives during `'env` by reference.
pub struct _ScopedExecutor<'env> {
    tasks: TaskQueue<'env>,
}

impl<'env> _ScopedExecutor<'env> {
    /// Runs the task in a thread of the executor.
    pub fn submit<T: Send + 'env>(&self, callable: impl Callable<T> + Send + 'env) -> Future<T> {
        _submit(callable, |task| self.tasks.add(task))
    }

    /// The tasks that did not start never run. It does not wait for the others, as
    /// the end of `_scopedThreadPool` does.
    pub fn shutdownNow(&self) {
        self.tasks.stopNow();
    }
}

/// Ends the threads of a scope that is left.
struct EndOfScope<'a, 'env>(&'a _ScopedExecutor<'env>);

impl Drop for EndOfScope<'_, '_> {
    /// After an ordinary end there is nothing more to do.
    fn drop(&mut self) {
        if !self.0.tasks.getTasks().stopped {
            self.0.shutdownNow();
        }
    }
}
