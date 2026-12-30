use crate::java::lang::{Exception, IllegalStateException, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.nio.channels.AlreadyBoundException`: a channel that has
    /// a local address is bound again.
    AlreadyBoundException, "java.nio.channels.AlreadyBoundException", IllegalStateException, RuntimeException, Exception, Throwable
);
