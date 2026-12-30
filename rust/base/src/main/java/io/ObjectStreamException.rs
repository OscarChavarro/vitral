use crate::java::io::IOException;
use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.io.ObjectStreamException`: the problems of the object streams.
    ObjectStreamException, "java.io.ObjectStreamException", IOException, Exception, Throwable
);
