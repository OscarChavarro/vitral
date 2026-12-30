use crate::java::lang::{Exception, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.IllegalStateException`.
    IllegalStateException, "java.lang.IllegalStateException", RuntimeException, Exception, Throwable
);
