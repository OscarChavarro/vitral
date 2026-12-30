use crate::java::lang::{Exception, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.util.NoSuchElementException`.
    NoSuchElementException, "java.util.NoSuchElementException", RuntimeException, Exception, Throwable
);
