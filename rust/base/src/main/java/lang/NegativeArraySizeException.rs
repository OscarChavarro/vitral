use crate::java::lang::{Exception, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.NegativeArraySizeException`: an array was made with a
    /// negative size, which is the message.
    ///
    /// C++ port note: `new T[n]` does not throw it.
    NegativeArraySizeException, "java.lang.NegativeArraySizeException", RuntimeException, Exception, Throwable
);
