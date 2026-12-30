use crate::java::io::IOException;
use crate::java::lang::{Exception, Throwable};
use crate::java::net::SocketException;
use crate::throwable;

throwable!(
    /// Emulation of `java.net.BindException`: a socket can not use the requested
    /// local port, for example because another socket has it.
    BindException, "java.net.BindException", SocketException, IOException, Exception, Throwable
);
