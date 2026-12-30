use crate::java::lang::{Exception, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.nio.BufferUnderflowException`: a relative get operation
    /// reaches the limit of its buffer.
    BufferUnderflowException, "java.nio.BufferUnderflowException", RuntimeException, Exception, Throwable
);
