use crate::java::io::{IOException, ObjectStreamException};
use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.io.WriteAbortedException`: the program that wrote the stream
    /// failed while writing an object. Its exception is not read.
    WriteAbortedException, "java.io.WriteAbortedException", ObjectStreamException, IOException, Exception, Throwable
);
