use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.ReflectiveOperationException`, base of the errors of
    /// the operations on classes and their members.
    ReflectiveOperationException, "java.lang.ReflectiveOperationException", Exception, Throwable
);
