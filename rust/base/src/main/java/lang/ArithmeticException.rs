use crate::java::lang::{Exception, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.ArithmeticException`.
    ///
    /// C++ port note: a division of integers by zero does not throw it, it ends the
    /// program.
    ArithmeticException, "java.lang.ArithmeticException", RuntimeException, Exception, Throwable
);
