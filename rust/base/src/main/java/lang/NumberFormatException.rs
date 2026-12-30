use crate::java::lang::{Exception, IllegalArgumentException, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.NumberFormatException`, thrown by the parse methods
    /// of `Integer` and `Double`.
    NumberFormatException, "java.lang.NumberFormatException", IllegalArgumentException, RuntimeException, Exception, Throwable
);
