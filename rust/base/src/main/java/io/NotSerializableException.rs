use crate::java::io::{IOException, ObjectStreamException};
use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.io.NotSerializableException`: the object can not be written.
    /// The message is the name of its class.
    NotSerializableException, "java.io.NotSerializableException", ObjectStreamException, IOException, Exception, Throwable
);
