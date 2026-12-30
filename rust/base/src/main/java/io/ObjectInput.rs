use crate::java::io::{DataInput, IOException};
use crate::java::lang::{AutoCloseable, Exception, String};

/// Emulation of `java.io.ObjectInput`: a `DataInput` that also reads objects. The only
/// objects are texts.
pub trait ObjectInput: DataInput + AutoCloseable {
    /// The text, or `None` when a null was written. Gives an `IOException` or a
    /// `ClassNotFoundException`.
    fn readObject(&mut self) -> Result<Option<String>, Exception>;

    fn read(&mut self) -> Result<i32, IOException>;

    fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException>;

    fn skip(&mut self, count: i64) -> Result<i64, IOException>;

    fn available(&mut self) -> Result<i32, IOException>;
}
