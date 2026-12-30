use crate::java::io::{_inputStreamMethods, IOException, InputStream};

/// Port of `java.io.BufferedInputStream`. The buffer is the one of the file streams,
/// so this class only gives the bytes of the other stream.
///
/// Rust port note: a stream given as `&mut stream` is closed by `close`, but not at the
/// end of this one.
pub struct BufferedInputStream<I: InputStream> {
    /// `None` once closed.
    inputStream: Option<I>,
}

impl<I: InputStream> BufferedInputStream<I> {
    pub fn new(inputStream: I) -> BufferedInputStream<I> {
        BufferedInputStream {
            inputStream: Some(inputStream),
        }
    }

    pub fn read(&mut self) -> Result<i32, IOException> {
        match &mut self.inputStream {
            Some(inputStream) => inputStream.read(),
            None => Ok(-1),
        }
    }

    pub fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        match &mut self.inputStream {
            Some(inputStream) => inputStream.read_bytes(buffer, offset, length),
            None => Ok(-1),
        }
    }

    /// Closes also the other stream. Later reads find the end of the stream.
    pub fn close(&mut self) -> Result<(), IOException> {
        if let Some(inputStream) = &mut self.inputStream {
            inputStream.close()?;
            self.inputStream = None;
        }
        Ok(())
    }
}

impl<I: InputStream> InputStream for BufferedInputStream<I> {
    _inputStreamMethods!();
}
