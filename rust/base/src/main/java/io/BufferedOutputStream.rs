use crate::java::io::{_outputStreamMethods, IOException, OutputStream};

/// Port of `java.io.BufferedOutputStream`. The buffer is the one of the file streams,
/// so this class only gives the bytes to the other stream.
///
/// Rust port note: a stream given as `&mut stream` is closed by `close`, but not at the
/// end of this one. `close` closes a stream of any class, and gives its error.
pub struct BufferedOutputStream<O: OutputStream> {
    /// `None` once closed.
    outputStream: Option<O>,
}

impl<O: OutputStream> BufferedOutputStream<O> {
    pub fn new(outputStream: O) -> BufferedOutputStream<O> {
        BufferedOutputStream {
            outputStream: Some(outputStream),
        }
    }

    pub fn write(&mut self, value: i32) -> Result<(), IOException> {
        match &mut self.outputStream {
            Some(outputStream) => outputStream.write(value),
            None => Ok(()),
        }
    }

    pub fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
        match &mut self.outputStream {
            Some(outputStream) => outputStream.write_bytes(buffer, offset, length),
            None => Ok(()),
        }
    }

    pub fn flush(&mut self) -> Result<(), IOException> {
        match &mut self.outputStream {
            Some(outputStream) => outputStream.flush(),
            None => Ok(()),
        }
    }

    /// Closes also the other stream. Later writes do nothing.
    pub fn close(&mut self) -> Result<(), IOException> {
        let Some(mut outputStream) = self.outputStream.take() else {
            return Ok(());
        };
        // The first error is the one that counts
        let flushed = outputStream.flush();
        let closed = outputStream.close();
        flushed.and(closed)
    }
}

impl<O: OutputStream> OutputStream for BufferedOutputStream<O> {
    _outputStreamMethods!();
}
