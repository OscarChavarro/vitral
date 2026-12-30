use crate::java::io::IOException;

/// Port of `java.io.InputStream`: a source of bytes.
///
/// Rust port note: a stream that reads from another one takes it by value. For
/// one that remains of the caller, give `&mut stream`, which is also an
/// `InputStream`. There is no `dispose`: the file streams close when they are
/// dropped.
pub trait InputStream {
    /// The next byte (0..255), or -1 at the end of the stream.
    fn read(&mut self) -> Result<i32, IOException>;

    /// Reads up to `length` bytes to `buffer`, from `offset`. Gives the bytes
    /// read, or -1 at the end of the stream.
    fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException>;

    fn close(&mut self) -> Result<(), IOException>;

    /// As Java `InputStream.skip`: skips up to `count` bytes and returns the
    /// number of bytes skipped (0 at the end of the stream or when `count` is not
    /// positive). This default implementation reads and discards.
    fn skip(&mut self, count: i64) -> Result<i64, IOException> {
        let mut discarded = [0; 256];
        let mut skipped = 0;
        while skipped < count {
            let chunk = (count - skipped).min(discarded.len() as i64);
            let n = self.read_bytes(&mut discarded, 0, chunk as i32)?;
            if n <= 0 {
                break;
            }
            skipped += i64::from(n);
        }
        Ok(skipped)
    }

    /// As Java `InputStream.available`: an estimate of the bytes that can be read
    /// without blocking. 0 by default.
    fn available(&mut self) -> Result<i32, IOException> {
        Ok(0)
    }
}

macro_rules! forwardedStream {
    ($($type:ty),*) => {
        $(
            impl<T: InputStream + ?Sized> InputStream for $type {
                fn read(&mut self) -> Result<i32, IOException> {
                    (**self).read()
                }

                fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
                    (**self).read_bytes(buffer, offset, length)
                }

                fn close(&mut self) -> Result<(), IOException> {
                    (**self).close()
                }

                fn skip(&mut self, count: i64) -> Result<i64, IOException> {
                    (**self).skip(count)
                }

                fn available(&mut self) -> Result<i32, IOException> {
                    (**self).available()
                }
            }
        )*
    };
}

forwardedStream!(&mut T, Box<T>);

/// Internal to the classes that are an `InputStream`: the methods of the trait, that call
/// the ones of the class. `skip` and `available` are named only when the class has them.
macro_rules! _inputStreamMethods {
    ($($name:ident),*) => {
        fn read(&mut self) -> Result<i32, $crate::java::io::IOException> {
            Self::read(self)
        }

        fn read_bytes(
            &mut self,
            buffer: &mut [u8],
            offset: i32,
            length: i32,
        ) -> Result<i32, $crate::java::io::IOException> {
            Self::read_bytes(self, buffer, offset, length)
        }

        fn close(&mut self) -> Result<(), $crate::java::io::IOException> {
            Self::close(self)
        }

        $( _inputStreamMethods!(@ $name); )*
    };
    (@ skip) => {
        fn skip(&mut self, count: i64) -> Result<i64, $crate::java::io::IOException> {
            Self::skip(self, count)
        }
    };
    (@ available) => {
        fn available(&mut self) -> Result<i32, $crate::java::io::IOException> {
            Self::available(self)
        }
    };
}

pub(crate) use _inputStreamMethods;
