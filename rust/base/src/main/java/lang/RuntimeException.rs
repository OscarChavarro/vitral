use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.RuntimeException`.
    RuntimeException, "java.lang.RuntimeException", Exception, Throwable
);
