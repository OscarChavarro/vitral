use crate::java::lang::{Exception, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.util.ConcurrentModificationException`.
    ConcurrentModificationException, "java.util.ConcurrentModificationException", RuntimeException, Exception, Throwable
);
