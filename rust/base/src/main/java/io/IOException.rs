use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.io.IOException`: thrown by the streams when a read, write,
    /// flush, close or positioning operation fails.
    IOException, "java.io.IOException", Exception, Throwable
);
