use crate::java::io::IOException;
use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.nio.channels.ClosedChannelException`: an operation is
    /// tried on a closed channel.
    ClosedChannelException, "java.nio.channels.ClosedChannelException", IOException, Exception, Throwable
);
