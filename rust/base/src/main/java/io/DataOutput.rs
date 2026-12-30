use crate::java::io::IOException;
use crate::java::lang::String;

/// Emulation of `java.io.DataOutput`: what writes the primitive values of Java, big
/// endian. Each method gives an `IOException` when it fails.
///
/// A `String` has UTF-8 bytes, that are converted from and to the UTF-16 units of Java.
pub trait DataOutput {
    fn write(&mut self, value: i32) -> Result<(), IOException>;

    fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException>;

    fn writeBoolean(&mut self, value: bool) -> Result<(), IOException>;

    /// Writes the 8 lowest bits of the value.
    fn writeByte(&mut self, value: i32) -> Result<(), IOException>;

    /// Writes the 16 lowest bits of the value.
    fn writeShort(&mut self, value: i32) -> Result<(), IOException>;

    /// Writes a UTF-16 unit, the 16 lowest bits of the value.
    fn writeChar(&mut self, value: i32) -> Result<(), IOException>;

    fn writeInt(&mut self, value: i32) -> Result<(), IOException>;

    fn writeLong(&mut self, value: i64) -> Result<(), IOException>;

    fn writeFloat(&mut self, value: f32) -> Result<(), IOException>;

    fn writeDouble(&mut self, value: f64) -> Result<(), IOException>;

    /// Writes the 8 lowest bits of each UTF-16 unit of the text.
    fn writeBytes(&mut self, text: &String) -> Result<(), IOException>;

    /// Writes the UTF-16 units of the text.
    fn writeChars(&mut self, text: &String) -> Result<(), IOException>;

    /// Writes the length in bytes, in two, and the text in modified UTF-8. Gives
    /// `UTFDataFormatException` when it needs more than 65535 bytes.
    fn writeUTF(&mut self, text: &String) -> Result<(), IOException>;
}

/// Internal to the classes that are a `DataOutput`: the methods of the trait, that call
/// the ones of the class.
macro_rules! _dataOutputMethods {
    ($($name:ident($type:ty)),+) => {
        fn write_bytes(
            &mut self,
            buffer: &[u8],
            offset: i32,
            length: i32,
        ) -> Result<(), $crate::java::io::IOException> {
            Self::write_bytes(self, buffer, offset, length)
        }

        $(
            fn $name(&mut self, value: $type) -> Result<(), $crate::java::io::IOException> {
                Self::$name(self, value)
            }
        )+
    };
    () => {
        _dataOutputMethods!(
            write(i32),
            writeBoolean(bool),
            writeByte(i32),
            writeShort(i32),
            writeChar(i32),
            writeInt(i32),
            writeLong(i64),
            writeFloat(f32),
            writeDouble(f64),
            writeBytes(&$crate::java::lang::String),
            writeChars(&$crate::java::lang::String),
            writeUTF(&$crate::java::lang::String)
        );
    };
}

pub(crate) use _dataOutputMethods;
