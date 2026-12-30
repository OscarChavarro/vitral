use crate::java::lang::{Exception, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.IndexOutOfBoundsException`.
    IndexOutOfBoundsException, "java.lang.IndexOutOfBoundsException", RuntimeException, Exception, Throwable
);
