use crate::java::lang::{Exception, IllegalStateException, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.util.FormatterClosedException`.
    FormatterClosedException, "java.util.FormatterClosedException", IllegalStateException, RuntimeException, Exception, Throwable
);
