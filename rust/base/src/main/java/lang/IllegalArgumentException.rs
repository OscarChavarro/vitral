use crate::java::lang::{Exception, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.IllegalArgumentException`.
    IllegalArgumentException, "java.lang.IllegalArgumentException", RuntimeException, Exception, Throwable
);
