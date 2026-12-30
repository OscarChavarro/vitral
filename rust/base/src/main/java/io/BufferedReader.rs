use crate::java::io::{_readerMethods, IOException, Reader};
use crate::java::lang::{String, StringBuilder};

const BUFFER_SIZE: usize = 4096;

/// Port of `java.io.BufferedReader`.
///
/// Rust port note: `readLine` gives `None` at the end of the stream, where C++ has an
/// output parameter and a `bool`.
pub struct BufferedReader<R: Reader> {
    reader: R,
    buffer: [u8; BUFFER_SIZE],
    position: i32,
    count: i32,
    /// A line ended by "\r": a "\n" following it is not a new line.
    skipLF: bool,
}

impl<R: Reader> BufferedReader<R> {
    pub fn new(reader: R) -> BufferedReader<R> {
        BufferedReader {
            reader,
            buffer: [0; BUFFER_SIZE],
            position: 0,
            count: 0,
            skipLF: false,
        }
    }

    /// Leaves at least one character in the buffer, without the "\n" of a "\r\n"
    /// whose "\r" ended the last line. False at the end of the stream.
    fn fill(&mut self) -> Result<bool, IOException> {
        loop {
            if self.position >= self.count {
                self.count = self.reader.read_chars(&mut self.buffer, 0, BUFFER_SIZE as i32)?;
                self.position = 0;
                if self.count <= 0 {
                    self.count = 0;
                    return Ok(false);
                }
            }
            if !self.skipLF {
                return Ok(true);
            }
            self.skipLF = false;
            if self.buffer[self.position as usize] != b'\n' {
                return Ok(true);
            }
            self.position += 1;
        }
    }

    pub fn read(&mut self) -> Result<i32, IOException> {
        if !self.fill()? {
            return Ok(-1);
        }
        let c = self.buffer[self.position as usize];
        self.position += 1;
        Ok(i32::from(c))
    }

    pub fn read_chars(&mut self, outBuffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        if length == 0 {
            return Ok(0);
        }
        if !self.fill()? {
            return Ok(-1);
        }
        let copied = length.min(self.count - self.position);
        outBuffer[offset as usize..][..copied as usize]
            .copy_from_slice(&self.buffer[self.position as usize..][..copied as usize]);
        self.position += copied;
        Ok(copied)
    }

    /// Reads a line, ended by "\n", "\r" or "\r\n" (not included in it), or `None` at
    /// the end of the stream.
    pub fn readLine(&mut self) -> Result<Option<String>, IOException> {
        let mut line = StringBuilder::new();
        let mut c = self.read()?;
        if c < 0 {
            return Ok(None);
        }
        while c >= 0 && c != i32::from(b'\n') && c != i32::from(b'\r') {
            line.append(c as u8);
            c = self.read()?;
        }
        // As Java, the "\n" of a "\r\n" is skipped in the next read, so this one does
        // not block waiting for it
        self.skipLF = c == i32::from(b'\r');
        Ok(Some(line.toString()))
    }

    /// Closes the wrapped reader.
    pub fn close(&mut self) -> Result<(), IOException> {
        self.reader.close()
    }
}

impl<R: Reader> Reader for BufferedReader<R> {
    _readerMethods!();
}
