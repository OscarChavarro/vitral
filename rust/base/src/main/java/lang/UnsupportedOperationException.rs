use crate::java::lang::{Exception, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.UnsupportedOperationException`.
    UnsupportedOperationException, "java.lang.UnsupportedOperationException", RuntimeException, Exception, Throwable
);
