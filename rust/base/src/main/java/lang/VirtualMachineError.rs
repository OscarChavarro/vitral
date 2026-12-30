use crate::java::lang::{Error, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.VirtualMachineError`: there are no resources left to
    /// continue. As in Java, only its subclasses can be made.
    VirtualMachineError, "java.lang.VirtualMachineError", Error, Throwable
);
