use crate::java::io::IOException;
use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.io.EOFException`: the end of a file or of a stream was
    /// reached where more bytes were needed.
    EOFException, "java.io.EOFException", IOException, Exception, Throwable
);
