use crate::java::lang::{Exception, IndexOutOfBoundsException, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.ArrayIndexOutOfBoundsException`.
    ArrayIndexOutOfBoundsException, "java.lang.ArrayIndexOutOfBoundsException", IndexOutOfBoundsException, RuntimeException, Exception, Throwable
);
