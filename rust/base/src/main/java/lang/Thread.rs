use std::sync::{Arc, Mutex, PoisonError};
use std::thread::{Builder, JoinHandle};
use std::time::Duration;

use crate::java::lang::{IllegalArgumentException, OutOfMemoryError, Runnable, String};

/// Emulation of `java.lang.Thread`: runs the `run` method of its target in a new
/// thread of execution, once `start` is called.
///
/// As in Java, a started thread keeps running when the object is destroyed (it is
/// detached), so a thread may even destroy its own `Thread` object.
///
/// Rust port note: in C++ the target belongs to the caller, who reads it after
/// `join`. Here the thread may outlive the caller, so it takes the target, and what
/// both use is in an `Arc`. The target is destroyed with this object, or when its
/// `run` ends if that is later. For tasks that use the data of the caller by
/// reference there is `Executors::_scopedThreadPool`. A panic of the target ends only
/// its thread, as an exception that nobody catches in Java, and `join` returns.
pub struct Thread {
    target: Arc<Mutex<Box<dyn Runnable + Send>>>,
    name: String,
    stackSize: i64,
    /// The thread, when it was started and not joined.
    thread: Option<JoinHandle<()>>,
}

impl Thread {
    /// Room for the stack of a thread that does not ask for one: the usual one of
    /// Linux, which C++ gets from the system. The one of Rust is smaller.
    pub const _DEFAULT_STACK_SIZE: usize = 8 * 1024 * 1024;

    pub fn new(target: impl Runnable + Send + 'static) -> Thread {
        Thread::new_String_long(target, "Thread", 0)
    }

    /// `stackSize`: room in bytes for the stack of the thread, or 0 for
    /// `_DEFAULT_STACK_SIZE`. There are no groups of threads in the port.
    pub fn new_String_long(target: impl Runnable + Send + 'static, name: impl AsRef<[u8]>, stackSize: i64) -> Thread {
        Thread {
            target: Arc::new(Mutex::new(Box::new(target))),
            name: String::from(name.as_ref()),
            stackSize,
            thread: None,
        }
    }

    pub fn setName(&mut self, name: impl AsRef<[u8]>) {
        self.name = String::from(name.as_ref());
    }

    pub fn getName(&self) -> &String {
        &self.name
    }

    /// The exception of a system that makes no more threads.
    pub fn _outOfThreads() -> OutOfMemoryError {
        OutOfMemoryError::new(
            "unable to create native thread: possibly out of memory or process/resource limits reached",
        )
    }

    /// Starts the execution of the `run` of the target in a new thread. An error if
    /// the system can not make another thread.
    pub fn start(&mut self) -> Result<(), OutOfMemoryError> {
        let target = Arc::clone(&self.target);
        let stackSize = if self.stackSize > 0 {
            self.stackSize as usize
        } else {
            Thread::_DEFAULT_STACK_SIZE
        };
        let thread = Builder::new()
            .name(self.name._asStr().into_owned())
            .stack_size(stackSize)
            .spawn(move || target.lock().unwrap_or_else(PoisonError::into_inner).run())
            .map_err(|_| Thread::_outOfThreads())?;
        self.thread = Some(thread);
        Ok(())
    }

    /// Waits for the end of the thread, if it was started and not joined.
    pub fn join(&mut self) {
        let isOther = |thread: &mut JoinHandle<()>| thread.thread().id() != std::thread::current().id();
        if let Some(thread) = self.thread.take_if(isOther) {
            // An error is a panic of the target, which was already written
            let _ = thread.join();
        }
    }

    /// `millis`: time to wait, in milliseconds.
    pub fn sleep(millis: i64) {
        if millis > 0 {
            std::thread::sleep(Duration::from_millis(millis as u64));
        }
    }

    /// `millis`: time to wait, in milliseconds. `nanos`: nanoseconds to add, from 0
    /// to 999999. An error if any of them is out of its range.
    pub fn sleep_int(millis: i64, nanos: i32) -> Result<(), IllegalArgumentException> {
        if millis < 0 {
            return Err(IllegalArgumentException::new("timeout value is negative"));
        }
        if !(0..=999999).contains(&nanos) {
            return Err(IllegalArgumentException::new("nanosecond timeout value out of range"));
        }
        std::thread::sleep(Duration::from_millis(millis as u64) + Duration::from_nanos(nanos as u64));
        Ok(())
    }
}
