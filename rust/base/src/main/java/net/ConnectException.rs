use crate::java::io::IOException;
use crate::java::lang::{Exception, Throwable};
use crate::java::net::SocketException;
use crate::throwable;

throwable!(
    /// Emulation of `java.net.ConnectException`: a connection with an address and
    /// port was not possible, for example because no server is there.
    ConnectException, "java.net.ConnectException", SocketException, IOException, Exception, Throwable
);
