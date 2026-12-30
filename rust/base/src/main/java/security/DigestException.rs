use crate::java::lang::{Exception, Throwable};
use crate::java::security::GeneralSecurityException;
use crate::throwable;

throwable!(
    /// Emulation of `java.security.DigestException`: a message digest can not be
    /// given, for example because the space for it is too short.
    DigestException, "java.security.DigestException", GeneralSecurityException, Exception, Throwable
);
