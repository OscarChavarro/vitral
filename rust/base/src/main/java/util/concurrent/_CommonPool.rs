use std::sync::{LazyLock, Mutex, MutexGuard, PoisonError};
use std::thread;

use crate::java::lang::{Runtime, Thread};
use crate::java::util::concurrent::_ParallelRange;
use crate::java::util::function::{_ActionResult, IntConsumer};

/// Blocks for each thread: as the parallel streams of Java, that divide until there
/// are four times more parts than threads.
const BLOCKS_PER_THREAD: i64 = 4;

/// The threads of the parallel loops of the program, as the common pool of
/// `java.util.concurrent.ForkJoinPool`: with the calling thread, one for each
/// processor.
///
/// Rust port note: in C++ the threads remain from one loop to the next. Here they live
/// during one loop, because only a `thread::scope` lets safe code use by reference what
/// the caller has. What the loops share is the number of threads that can start: a loop
/// inside another one runs in its own thread when there are no more.
pub struct _CommonPool {
    freeThreads: Mutex<i32>,
}

impl _CommonPool {
    pub fn getInstance() -> &'static _CommonPool {
        static INSTANCE: LazyLock<_CommonPool> = LazyLock::new(|| _CommonPool {
            freeThreads: Mutex::new(Runtime::getRuntime().availableProcessors() - 1),
        });
        &INSTANCE
    }

    fn getFreeThreads(&self) -> MutexGuard<'_, i32> {
        self.freeThreads.lock().unwrap_or_else(PoisonError::into_inner)
    }

    /// Reserves as many threads as wanted, or the ones that there are.
    fn reserveThreads(&self, wanted: i64) -> i32 {
        let mut freeThreads = self.getFreeThreads();
        let reserved = wanted.min(i64::from(*freeThreads)) as i32;
        *freeThreads -= reserved;
        reserved
    }

    fn releaseThreads(&self, count: i32) {
        *self.getFreeThreads() += count;
    }

    /// Calls `action.accept(i)` from `start` to `end` - 1, in the calling thread and the
    /// ones that are free, and waits for all of them.
    pub fn forRange<A: IntConsumer + Sync>(&self, start: i32, end: i32, action: &A) -> A::Result {
        let size = i64::from(end) - i64::from(start);
        if size <= 0 {
            return A::Result::_completed();
        }

        let parts = i64::from(Runtime::getRuntime().availableProcessors()) * BLOCKS_PER_THREAD;
        let blockSize = (size / parts).max(1);
        let blocks = (size + blockSize - 1) / blockSize;
        let range = _ParallelRange::new(i64::from(start), i64::from(end), blockSize, action);
        let helpers = self.reserveThreads(blocks - 1);

        thread::scope(|scope| {
            let mut started = 0;
            // The first helpers may finish a short loop before the others start
            while started < helpers && !range.isExhausted() {
                let helper = thread::Builder::new()
                    .stack_size(Thread::_DEFAULT_STACK_SIZE)
                    .spawn_scoped(scope, || {
                        range.work();
                        self.releaseThreads(1);
                    });
                if helper.is_err() {
                    // The loop goes on with the threads that there are
                    break;
                }
                started += 1;
            }
            self.releaseThreads(helpers - started);
            range.work();
        });
        range.getResult()
    }
}
