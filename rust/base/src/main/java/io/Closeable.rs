use crate::java::lang::AutoCloseable;

/// Port of `java.io.Closeable`: an `AutoCloseable` of the package `java.io`.
pub trait Closeable: AutoCloseable {}
