use crate::java::lang::{Exception, Throwable};
use crate::java::security::GeneralSecurityException;
use crate::throwable;

throwable!(
    /// Emulation of `java.security.NoSuchAlgorithmException`: an algorithm is asked
    /// for by a name that is not one of the available ones.
    NoSuchAlgorithmException, "java.security.NoSuchAlgorithmException", GeneralSecurityException, Exception, Throwable
);
