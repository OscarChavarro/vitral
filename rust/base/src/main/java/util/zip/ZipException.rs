use crate::java::io::IOException;
use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.util.zip.ZipException`: an error of the ZIP or GZIP format.
    ZipException, "java.util.zip.ZipException", IOException, Exception, Throwable
);
