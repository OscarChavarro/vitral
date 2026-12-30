use crate::java::io::{IOException, ObjectStreamException};
use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.io.StreamCorruptedException`: the control information of an
    /// object stream is wrong.
    StreamCorruptedException, "java.io.StreamCorruptedException", ObjectStreamException, IOException, Exception, Throwable
);
