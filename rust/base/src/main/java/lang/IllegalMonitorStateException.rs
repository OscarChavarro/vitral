use crate::java::lang::{Exception, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.IllegalMonitorStateException`.
    IllegalMonitorStateException, "java.lang.IllegalMonitorStateException", RuntimeException, Exception, Throwable
);
