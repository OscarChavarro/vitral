use crate::java::io::IOException;

/// Port of `java.io.OutputStream`: a destination of bytes.
///
/// Rust port note: a stream that writes to another one takes it by value. For one
/// that remains of the caller, give `&mut stream`, which is also an
/// `OutputStream`. `close` and `flush` are here, and not in supertraits, so that a
/// caller needs only this name.
pub trait OutputStream {
    /// Writes the low byte of `value`.
    fn write(&mut self, value: i32) -> Result<(), IOException>;

    /// Writes `length` bytes of `buffer`, from `offset`.
    fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException>;

    fn flush(&mut self) -> Result<(), IOException>;

    fn close(&mut self) -> Result<(), IOException>;
}

macro_rules! forwardedStream {
    ($($type:ty),*) => {
        $(
            impl<T: OutputStream + ?Sized> OutputStream for $type {
                fn write(&mut self, value: i32) -> Result<(), IOException> {
                    (**self).write(value)
                }

                fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
                    (**self).write_bytes(buffer, offset, length)
                }

                fn flush(&mut self) -> Result<(), IOException> {
                    (**self).flush()
                }

                fn close(&mut self) -> Result<(), IOException> {
                    (**self).close()
                }
            }
        )*
    };
}

forwardedStream!(&mut T, Box<T>);

/// Internal to the classes that are an `OutputStream`: the methods of the trait, that
/// call the ones of the class.
macro_rules! _outputStreamMethods {
    () => {
        fn write(&mut self, value: i32) -> Result<(), $crate::java::io::IOException> {
            Self::write(self, value)
        }

        fn write_bytes(
            &mut self,
            buffer: &[u8],
            offset: i32,
            length: i32,
        ) -> Result<(), $crate::java::io::IOException> {
            Self::write_bytes(self, buffer, offset, length)
        }

        fn flush(&mut self) -> Result<(), $crate::java::io::IOException> {
            Self::flush(self)
        }

        fn close(&mut self) -> Result<(), $crate::java::io::IOException> {
            Self::close(self)
        }
    };
}

pub(crate) use _outputStreamMethods;
