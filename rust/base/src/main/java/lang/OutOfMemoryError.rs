use crate::java::lang::{Error, Throwable, VirtualMachineError};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.OutOfMemoryError`, thrown also by `Thread::start` when
    /// the system makes no thread.
    OutOfMemoryError, "java.lang.OutOfMemoryError", VirtualMachineError, Error, Throwable
);
