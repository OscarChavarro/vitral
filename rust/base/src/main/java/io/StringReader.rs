use crate::java::io::{_readerMethods, IOException, Reader};
use crate::java::lang::{Exception, IllegalArgumentException, String};

/// Emulation of `java.io.StringReader`: gives the characters of a text. After `close`,
/// its other methods give an `IOException`.
pub struct StringReader {
    text: String,
    length: i32,
    next: i32,
    marked: i32,
    closed: bool,
}

impl StringReader {
    pub fn new(text: impl AsRef<[u8]>) -> StringReader {
        let text = String::from(text.as_ref());
        StringReader {
            length: text.length(),
            text,
            next: 0,
            marked: 0,
            closed: false,
        }
    }

    fn requireOpen(&self) -> Result<(), IOException> {
        if self.closed {
            return Err(IOException::new("Stream closed"));
        }
        Ok(())
    }

    pub fn read(&mut self) -> Result<i32, IOException> {
        self.requireOpen()?;
        if self.next >= self.length {
            return Ok(-1);
        }
        let c = self.text.charAt(self.next);
        self.next += 1;
        Ok(i32::from(c))
    }

    pub fn read_chars(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        self.requireOpen()?;
        let destination = &mut buffer[offset as usize..][..length as usize];
        if length == 0 {
            return Ok(0);
        }
        if self.next >= self.length {
            return Ok(-1);
        }
        let count = length.min(self.length - self.next);
        destination[..count as usize].copy_from_slice(&self.text.c_str()[self.next as usize..][..count as usize]);
        self.next += count;
        Ok(count)
    }

    /// As Java, a negative `count` goes back, and at the end of the text nothing is
    /// skipped. Gives the characters skipped, negative when it goes back.
    pub fn skip(&mut self, count: i64) -> Result<i64, IOException> {
        self.requireOpen()?;
        if self.next >= self.length {
            return Ok(0);
        }
        let skipped = count.min(i64::from(self.length - self.next)).max(-i64::from(self.next));
        self.next += skipped as i32;
        Ok(skipped)
    }

    /// Marks this place, where `reset` goes back. `readAheadLimit` is not used, but it
    /// gives an `IllegalArgumentException` when it is negative.
    pub fn mark(&mut self, readAheadLimit: i32) -> Result<(), Exception> {
        if readAheadLimit < 0 {
            return Err(IllegalArgumentException::new("Read-ahead limit < 0").into());
        }
        self.requireOpen()?;
        self.marked = self.next;
        Ok(())
    }

    /// Goes to the marked place, or to the start.
    pub fn reset(&mut self) -> Result<(), IOException> {
        self.requireOpen()?;
        self.next = self.marked;
        Ok(())
    }

    pub fn close(&mut self) -> Result<(), IOException> {
        self.closed = true;
        Ok(())
    }
}

impl Reader for StringReader {
    _readerMethods!();
}
