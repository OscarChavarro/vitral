use crate::java::io::{IOException, InputStream};

/// Port of `java.io.ByteArrayInputStream`. As in Java, the stream reads the given
/// array without copying it.
///
/// Rust port note: the array is a reference (`&bytes`), which can not change while the
/// stream lives, or an array that the stream owns (`Vec<u8>`). The part to read ends at
/// the end of the array, as in Java.
pub struct ByteArrayInputStream<B: AsRef<[u8]>> {
    buf: B,
    /// Index of the next byte.
    pos: i32,
    /// One past the last byte that can be read.
    count: i32,
    /// The index marked by `mark`.
    markedPosition: i32,
}

impl<B: AsRef<[u8]>> ByteArrayInputStream<B> {
    pub fn new(buffer: B) -> ByteArrayInputStream<B> {
        let count = buffer.as_ref().len() as i32;
        ByteArrayInputStream {
            buf: buffer,
            pos: 0,
            count,
            markedPosition: 0,
        }
    }

    /// Reads `length` bytes of the array, from `offset`.
    pub fn new_int_int(buffer: B, offset: i32, length: i32) -> ByteArrayInputStream<B> {
        let mut stream = ByteArrayInputStream::new(buffer);
        if offset >= 0 && length > 0 {
            stream.count = stream.count.min(offset.saturating_add(length));
            stream.pos = offset;
            stream.markedPosition = offset;
        } else {
            stream.count = 0;
        }
        stream
    }

    /// The next byte (0..255), or -1 at the end of the array.
    pub fn read(&mut self) -> i32 {
        if self.pos >= self.count {
            return -1;
        }
        let value = self.buf.as_ref()[self.pos as usize];
        self.pos += 1;
        i32::from(value)
    }

    pub fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> i32 {
        if offset < 0 || length < 0 {
            return -1;
        }
        if self.pos >= self.count {
            return -1;
        }
        let n = length.min(self.count - self.pos);
        buffer[offset as usize..][..n as usize].copy_from_slice(&self.buf.as_ref()[self.pos as usize..][..n as usize]);
        self.pos += n;
        n
    }

    /// As in Java, closing has no effect: the bytes can still be read.
    pub fn close(&mut self) {}

    pub fn skip(&mut self, n: i64) -> i64 {
        let mut k = i64::from(self.count - self.pos);
        if n < k {
            k = n.max(0);
        }
        self.pos += k as i32;
        k
    }

    pub fn available(&self) -> i32 {
        self.count - self.pos
    }

    pub fn markSupported(&self) -> bool {
        true
    }

    pub fn mark(&mut self, _readAheadLimit: i32) {
        self.markedPosition = self.pos;
    }

    pub fn reset(&mut self) {
        self.pos = self.markedPosition;
    }
}

impl<B: AsRef<[u8]>> InputStream for ByteArrayInputStream<B> {
    fn read(&mut self) -> Result<i32, IOException> {
        Ok(ByteArrayInputStream::read(self))
    }

    fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        Ok(ByteArrayInputStream::read_bytes(self, buffer, offset, length))
    }

    fn close(&mut self) -> Result<(), IOException> {
        Ok(())
    }

    fn skip(&mut self, count: i64) -> Result<i64, IOException> {
        Ok(ByteArrayInputStream::skip(self, count))
    }

    fn available(&mut self) -> Result<i32, IOException> {
        Ok(ByteArrayInputStream::available(self))
    }
}
