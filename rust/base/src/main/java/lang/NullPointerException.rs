use crate::java::lang::{Exception, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.NullPointerException`.
    NullPointerException, "java.lang.NullPointerException", RuntimeException, Exception, Throwable
);
