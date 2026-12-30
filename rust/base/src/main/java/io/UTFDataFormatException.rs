use crate::java::io::IOException;
use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.io.UTFDataFormatException`: a text is not in the modified
    /// UTF-8 of `DataInput`, or is too long for it.
    UTFDataFormatException, "java.io.UTFDataFormatException", IOException, Exception, Throwable
);
