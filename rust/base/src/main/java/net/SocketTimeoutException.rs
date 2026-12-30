use crate::java::io::{IOException, InterruptedIOException};
use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.net.SocketTimeoutException`: the time given with
    /// `setSoTimeout` ended before a read or an `accept` did. The socket can still
    /// be used.
    SocketTimeoutException, "java.net.SocketTimeoutException", InterruptedIOException, IOException, Exception, Throwable
);
