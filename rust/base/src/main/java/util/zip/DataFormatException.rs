use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.util.zip.DataFormatException`: compressed data that are
    /// damaged, or that are not in the format of the reader.
    DataFormatException, "java.util.zip.DataFormatException", Exception, Throwable
);
