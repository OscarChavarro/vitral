use crate::java::io::IOException;

/// Port of `java.io.Flushable`.
pub trait Flushable {
    fn flush(&mut self) -> Result<(), IOException>;
}
