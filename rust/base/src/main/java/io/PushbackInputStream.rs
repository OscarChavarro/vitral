use crate::java::io::{_inputStreamMethods, IOException, InputStream};
use crate::java::lang::IllegalArgumentException;

/// Emulation of `java.io.PushbackInputStream`: a stream that can take back bytes that
/// were read, which the next reads give again.
///
/// All its methods but `close` give an `IOException` when the stream is closed.
pub struct PushbackInputStream<I: InputStream> {
    /// `None` once closed.
    input: Option<I>,
    pushed: Vec<u8>,
    /// First of the bytes given back; the size of `pushed` when there is none.
    position: usize,
}

fn openStream<I>(input: &mut Option<I>) -> Result<&mut I, IOException> {
    input.as_mut().ok_or_else(|| IOException::new("Stream closed"))
}

impl<I: InputStream> PushbackInputStream<I> {
    /// A stream to which one byte can be given back.
    pub fn new(input: I) -> PushbackInputStream<I> {
        PushbackInputStream {
            input: Some(input),
            pushed: vec![0],
            position: 1,
        }
    }

    /// `size`: bytes that can be given back. Gives an exception when it is not
    /// positive.
    pub fn new_int(input: I, size: i32) -> Result<PushbackInputStream<I>, IllegalArgumentException> {
        if size <= 0 {
            return Err(IllegalArgumentException::new("size <= 0"));
        }
        let size = size as usize;
        Ok(PushbackInputStream {
            input: Some(input),
            pushed: vec![0; size],
            position: size,
        })
    }

    pub fn read(&mut self) -> Result<i32, IOException> {
        let input = openStream(&mut self.input)?;
        if let Some(&value) = self.pushed.get(self.position) {
            self.position += 1;
            return Ok(i32::from(value));
        }
        input.read()
    }

    pub fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        let input = openStream(&mut self.input)?;
        let destination = &mut buffer[offset as usize..][..length as usize];
        if length == 0 {
            return Ok(0);
        }
        let count = destination.len().min(self.pushed.len() - self.position);
        destination[..count].copy_from_slice(&self.pushed[self.position..][..count]);
        self.position += count;
        let count = count as i32;
        if count == length {
            return Ok(count);
        }
        let part = input.read_bytes(buffer, offset + count, length - count)?;
        if part < 0 {
            return Ok(if count == 0 { -1 } else { count });
        }
        Ok(count + part)
    }

    /// Gives back a byte: the next read returns it. Gives an exception when there is no
    /// room for it.
    pub fn unread(&mut self, value: i32) -> Result<(), IOException> {
        self.unread_bytes(&[value as u8], 0, 1)
    }

    /// Gives back some bytes: the next read returns the one at `offset`. Gives an
    /// exception when there is no room for them.
    pub fn unread_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
        openStream(&mut self.input)?;
        let bytes = &buffer[offset as usize..][..length as usize];
        if bytes.len() > self.position {
            return Err(IOException::new("Push back buffer is full"));
        }
        self.position -= bytes.len();
        self.pushed[self.position..][..bytes.len()].copy_from_slice(bytes);
        Ok(())
    }

    pub fn skip(&mut self, count: i64) -> Result<i64, IOException> {
        let input = openStream(&mut self.input)?;
        if count <= 0 {
            return Ok(0);
        }
        let mut skipped = count.min((self.pushed.len() - self.position) as i64);
        self.position += skipped as usize;
        if skipped < count {
            skipped += input.skip(count - skipped)?;
        }
        Ok(skipped)
    }

    pub fn available(&mut self) -> Result<i32, IOException> {
        let input = openStream(&mut self.input)?;
        Ok((self.pushed.len() - self.position) as i32 + input.available()?)
    }

    /// Closes also the other stream.
    pub fn close(&mut self) -> Result<(), IOException> {
        if let Some(input) = &mut self.input {
            input.close()?;
            self.input = None;
        }
        Ok(())
    }
}

impl<I: InputStream> InputStream for PushbackInputStream<I> {
    _inputStreamMethods!(skip, available);
}
