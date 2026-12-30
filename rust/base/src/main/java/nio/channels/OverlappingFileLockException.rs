use crate::java::lang::{Exception, IllegalStateException, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.nio.channels.OverlappingFileLockException`: this program
    /// already has a lock of the file.
    OverlappingFileLockException, "java.nio.channels.OverlappingFileLockException", IllegalStateException, RuntimeException, Exception, Throwable
);
