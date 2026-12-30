use crate::java::io::IOException;
use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.io.FileNotFoundException`: a file could not be opened.
    FileNotFoundException, "java.io.FileNotFoundException", IOException, Exception, Throwable
);
