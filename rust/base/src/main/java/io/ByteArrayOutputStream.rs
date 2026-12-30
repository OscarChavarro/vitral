use crate::java::io::{IOException, OutputStream};

/// Port of `java.io.ByteArrayOutputStream`: the written bytes are kept in a buffer that
/// grows as needed.
///
/// Deviation from Java: `toByteArray` gives the internal buffer instead of a copy.
#[derive(Clone)]
pub struct ByteArrayOutputStream {
    buf: Vec<u8>,
}

impl ByteArrayOutputStream {
    pub fn new() -> ByteArrayOutputStream {
        ByteArrayOutputStream::new_int(32)
    }

    pub fn new_int(initialSize: i32) -> ByteArrayOutputStream {
        ByteArrayOutputStream {
            buf: Vec::with_capacity(initialSize.max(1) as usize),
        }
    }

    pub fn write(&mut self, value: i32) {
        self.buf.push(value as u8);
    }

    pub fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) {
        if offset < 0 || length <= 0 {
            return;
        }
        self.buf
            .extend_from_slice(&buffer[offset as usize..][..length as usize]);
    }

    pub fn flush(&mut self) {}

    /// As in Java, closing has no effect: the bytes stay available.
    pub fn close(&mut self) {}

    pub fn size(&self) -> i32 {
        self.buf.len() as i32
    }

    /// The bytes written.
    pub fn toByteArray(&self) -> &[u8] {
        &self.buf
    }

    pub fn reset(&mut self) {
        self.buf.clear();
    }
}

impl Default for ByteArrayOutputStream {
    fn default() -> ByteArrayOutputStream {
        ByteArrayOutputStream::new()
    }
}

impl OutputStream for ByteArrayOutputStream {
    fn write(&mut self, value: i32) -> Result<(), IOException> {
        ByteArrayOutputStream::write(self, value);
        Ok(())
    }

    fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
        ByteArrayOutputStream::write_bytes(self, buffer, offset, length);
        Ok(())
    }

    fn flush(&mut self) -> Result<(), IOException> {
        Ok(())
    }

    fn close(&mut self) -> Result<(), IOException> {
        Ok(())
    }
}
