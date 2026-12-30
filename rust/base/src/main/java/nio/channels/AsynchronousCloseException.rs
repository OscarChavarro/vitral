use crate::java::io::IOException;
use crate::java::lang::{Exception, Throwable};
use crate::java::nio::channels::ClosedChannelException;
use crate::throwable;

throwable!(
    /// Emulation of `java.nio.channels.AsynchronousCloseException`: another thread
    /// closes the channel while this one is blocked in an operation on it.
    AsynchronousCloseException, "java.nio.channels.AsynchronousCloseException", ClosedChannelException, IOException, Exception, Throwable
);
