use crate::java::io::IOException;
use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.io.InterruptedIOException`: an input or output operation
    /// ended before it was complete.
    /// C++ port note: the public field `bytesTransferred` of Java, which nothing
    /// sets, does not exist.
    InterruptedIOException, "java.io.InterruptedIOException", IOException, Exception, Throwable
);
