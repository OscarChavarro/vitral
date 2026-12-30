use crate::java::lang::Throwable;
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.Error`: a serious problem that a program is not
    /// expected to catch. As in Java, it is not an `Exception`.
    Error, "java.lang.Error", Throwable
);
