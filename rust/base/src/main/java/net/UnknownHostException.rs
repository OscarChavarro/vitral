use crate::java::io::IOException;
use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.net.UnknownHostException`: the address of a host could not
    /// be determined.
    UnknownHostException, "java.net.UnknownHostException", IOException, Exception, Throwable
);
