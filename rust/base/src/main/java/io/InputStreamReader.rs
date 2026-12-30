use crate::java::io::{_readerMethods, IOException, InputStream, Reader};

/// Wraps an `InputStream` converting bytes to characters as ISO-8859-1 (enough for the
/// ASCII data of Vitral).
pub struct InputStreamReader<I: InputStream> {
    source: I,
}

impl<I: InputStream> InputStreamReader<I> {
    pub fn new(source: I) -> InputStreamReader<I> {
        InputStreamReader { source }
    }

    pub fn read(&mut self) -> Result<i32, IOException> {
        self.source.read()
    }

    pub fn read_chars(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        self.source.read_bytes(buffer, offset, length)
    }

    pub fn close(&mut self) -> Result<(), IOException> {
        self.source.close()
    }
}

impl<I: InputStream> Reader for InputStreamReader<I> {
    _readerMethods!();
}
