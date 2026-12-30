use crate::java::io::IOException;

/// Port of `java.io.Reader`: a source of characters (0..255).
///
/// Rust port note: a reader that reads from another one takes it by value, or as
/// `&mut reader` when it remains of the caller.
pub trait Reader {
    /// The next character, or -1 at the end of the stream.
    fn read(&mut self) -> Result<i32, IOException> {
        let mut c = [0];
        Ok(if self.read_chars(&mut c, 0, 1)? == -1 {
            -1
        } else {
            i32::from(c[0])
        })
    }

    /// Reads up to `length` characters to `buffer`, from `offset`, waiting only
    /// for the first one. Gives the characters read, or -1 at the end of the
    /// stream.
    fn read_chars(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException>;

    fn close(&mut self) -> Result<(), IOException>;
}

macro_rules! forwardedReader {
    ($($type:ty),*) => {
        $(
            impl<T: Reader + ?Sized> Reader for $type {
                fn read(&mut self) -> Result<i32, IOException> {
                    (**self).read()
                }

                fn read_chars(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
                    (**self).read_chars(buffer, offset, length)
                }

                fn close(&mut self) -> Result<(), IOException> {
                    (**self).close()
                }
            }
        )*
    };
}

forwardedReader!(&mut T, Box<T>);

/// Internal to the classes that are a `Reader`: the methods of the trait, that call the
/// ones of the class.
macro_rules! _readerMethods {
    () => {
        fn read(&mut self) -> Result<i32, $crate::java::io::IOException> {
            Self::read(self)
        }

        fn read_chars(
            &mut self,
            buffer: &mut [u8],
            offset: i32,
            length: i32,
        ) -> Result<i32, $crate::java::io::IOException> {
            Self::read_chars(self, buffer, offset, length)
        }

        fn close(&mut self) -> Result<(), $crate::java::io::IOException> {
            Self::close(self)
        }
    };
}

pub(crate) use _readerMethods;
