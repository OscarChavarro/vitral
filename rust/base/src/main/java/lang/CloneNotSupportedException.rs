use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.CloneNotSupportedException`: the class of the object
    /// is not `Cloneable`.
    CloneNotSupportedException, "java.lang.CloneNotSupportedException", Exception, Throwable
);
