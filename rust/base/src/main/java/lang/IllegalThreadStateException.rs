use crate::java::lang::{Exception, IllegalArgumentException, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.IllegalThreadStateException`.
    IllegalThreadStateException, "java.lang.IllegalThreadStateException", IllegalArgumentException, RuntimeException, Exception, Throwable
);
