use crate::java::lang::Throwable;
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.Exception`.
    Exception, "java.lang.Exception", Throwable
);
