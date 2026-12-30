use crate::java::io::IOException;

/// Port of `java.lang.AutoCloseable`.
pub trait AutoCloseable {
    fn close(&mut self) -> Result<(), IOException>;
}
