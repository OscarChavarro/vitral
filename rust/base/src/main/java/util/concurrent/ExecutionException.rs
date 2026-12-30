use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.util.concurrent.ExecutionException`: a task threw an
    /// exception.
    ///
    /// Deviation from Java: there is no cause; the message is the one that it had.
    ExecutionException, "java.util.concurrent.ExecutionException", Exception, Throwable
);
