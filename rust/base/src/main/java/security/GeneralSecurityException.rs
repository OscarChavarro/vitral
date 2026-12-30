use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.security.GeneralSecurityException`: the parent of the
    /// exceptions of the security classes.
    GeneralSecurityException, "java.security.GeneralSecurityException", Exception, Throwable
);
