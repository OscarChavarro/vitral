use crate::java::lang::{Exception, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.util.EmptyStackException`: `Stack.pop` or `Stack.peek` of an
    /// empty stack.
    EmptyStackException, "java.util.EmptyStackException", RuntimeException, Exception, Throwable
);
