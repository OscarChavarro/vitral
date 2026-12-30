use crate::java::io::IOException;
use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.net.SocketException`: an error creating or using a socket,
    /// for example one that is closed.
    SocketException, "java.net.SocketException", IOException, Exception, Throwable
);
