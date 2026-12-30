use crate::java::io::IOException;
use crate::java::lang::String;

/// Emulation of `java.io.DataInput`: what reads the primitive values of Java, big
/// endian. The methods that read a value give `EOFException` when the stream ends
/// before it.
///
/// A `String` has UTF-8 bytes, that are converted from and to the UTF-16 units of Java.
pub trait DataInput {
    /// Reads `length` bytes to `buffer`, from `offset`, waiting for them. Gives
    /// `EOFException` when the stream ends before.
    fn readFully(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<(), IOException>;

    /// The bytes skipped, fewer than `count` at the end of the stream.
    fn skipBytes(&mut self, count: i32) -> Result<i32, IOException>;

    fn readBoolean(&mut self) -> Result<bool, IOException>;

    fn readByte(&mut self) -> Result<i8, IOException>;

    /// The byte without sign, from 0 to 255.
    fn readUnsignedByte(&mut self) -> Result<i32, IOException>;

    fn readShort(&mut self) -> Result<i16, IOException>;

    fn readUnsignedShort(&mut self) -> Result<i32, IOException>;

    /// A UTF-16 unit.
    fn readChar(&mut self) -> Result<u16, IOException>;

    fn readInt(&mut self) -> Result<i32, IOException>;

    fn readLong(&mut self) -> Result<i64, IOException>;

    fn readFloat(&mut self) -> Result<f32, IOException>;

    fn readDouble(&mut self) -> Result<f64, IOException>;

    /// Reads the bytes up to a line end, each one as a character (ISO 8859-1). At the
    /// end of the stream the text is empty, where Java gives null.
    fn readLine(&mut self) -> Result<String, IOException>;

    /// Reads what `writeUTF` writes. Gives `UTFDataFormatException` when it is not
    /// modified UTF-8.
    fn readUTF(&mut self) -> Result<String, IOException>;
}

/// Internal to the classes that are a `DataInput`: the methods of the trait, that call
/// the ones of the class.
macro_rules! _dataInputMethods {
    ($($name:ident -> $type:ty),+) => {
        fn readFully(
            &mut self,
            buffer: &mut [u8],
            offset: i32,
            length: i32,
        ) -> Result<(), $crate::java::io::IOException> {
            Self::readFully(self, buffer, offset, length)
        }

        fn skipBytes(&mut self, count: i32) -> Result<i32, $crate::java::io::IOException> {
            Self::skipBytes(self, count)
        }

        $(
            fn $name(&mut self) -> Result<$type, $crate::java::io::IOException> {
                Self::$name(self)
            }
        )+
    };
    () => {
        _dataInputMethods!(
            readBoolean -> bool,
            readByte -> i8,
            readUnsignedByte -> i32,
            readShort -> i16,
            readUnsignedShort -> i32,
            readChar -> u16,
            readInt -> i32,
            readLong -> i64,
            readFloat -> f32,
            readDouble -> f64,
            readLine -> $crate::java::lang::String,
            readUTF -> $crate::java::lang::String
        );
    };
}

pub(crate) use _dataInputMethods;
