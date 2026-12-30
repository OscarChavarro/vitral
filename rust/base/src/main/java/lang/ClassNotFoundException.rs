use crate::java::lang::{Exception, ReflectiveOperationException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.ClassNotFoundException`: `ClassLoader.loadClass` does
    /// not know the class. The message is its name.
    ClassNotFoundException, "java.lang.ClassNotFoundException", ReflectiveOperationException, Exception, Throwable
);
