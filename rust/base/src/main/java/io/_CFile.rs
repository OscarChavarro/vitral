use std::fs::{File, Metadata, TryLockError};
use std::io::{ErrorKind, Read, Result, Seek, SeekFrom, Write};

const BUFFER_SIZE: usize = 4096;

/// The `FILE` of the C library that the file streams of C++ use (internal to them): a
/// file with a buffer, which has either bytes that were read and not given yet or bytes
/// that were not written yet. As `fread`, a read waits for all its bytes, unless the
/// file ends.
///
/// A file without buffer gives every byte to the system at once, and never reads more
/// bytes than the ones that it was asked for.
///
/// The bytes that could not be written are lost, and the errors of the `close` of the
/// system are not known.
pub struct _CFile {
    file: File,
    isBuffered: bool,
    buffer: Vec<u8>,
    /// The next byte of `buffer` to give; its length when it has nothing to give or has
    /// bytes to write.
    position: usize,
    isWriting: bool,
    isLocked: bool,
}

impl _CFile {
    pub fn new(file: File, isBuffered: bool) -> _CFile {
        _CFile {
            file,
            isBuffered,
            buffer: Vec::new(),
            position: 0,
            isWriting: false,
            isLocked: false,
        }
    }

    fn readSystem(&mut self, bytes: &mut [u8]) -> Result<usize> {
        loop {
            match self.file.read(bytes) {
                Err(error) if error.kind() == ErrorKind::Interrupted => {}
                result => return result,
            }
        }
    }

    /// Fills the empty buffer with what the system gives. False at the end of the file.
    fn fill(&mut self) -> Result<bool> {
        let mut buffer = std::mem::take(&mut self.buffer);
        buffer.resize(BUFFER_SIZE, 0);
        let result = self.readSystem(&mut buffer);
        buffer.truncate(*result.as_ref().unwrap_or(&0));
        self.buffer = buffer;
        self.position = 0;
        Ok(result? > 0)
    }

    /// Writes the pending bytes before a read.
    fn startReading(&mut self) -> Result<()> {
        if self.isWriting { self.flush() } else { Ok(()) }
    }

    /// The next byte, or `None` at the end of the file.
    pub fn getc(&mut self) -> Result<Option<u8>> {
        if !self.isBuffered {
            let mut byte = [0];
            return Ok((self.readSystem(&mut byte)? > 0).then_some(byte[0]));
        }
        self.startReading()?;
        if self.position == self.buffer.len() && !self.fill()? {
            return Ok(None);
        }
        let byte = self.buffer[self.position];
        self.position += 1;
        Ok(Some(byte))
    }

    /// Fills `bytes`. Gives the bytes read, fewer only at the end of the file.
    pub fn read(&mut self, bytes: &mut [u8]) -> Result<usize> {
        self.startReading()?;
        let mut count = 0;
        while count < bytes.len() {
            let rest = &mut bytes[count..];
            let ready = &self.buffer[self.position..];
            if !ready.is_empty() {
                let part = rest.len().min(ready.len());
                rest[..part].copy_from_slice(&ready[..part]);
                self.position += part;
                count += part;
            } else if !self.isBuffered || rest.len() >= BUFFER_SIZE {
                match self.readSystem(rest)? {
                    0 => break,
                    part => count += part,
                }
            } else if !self.fill()? {
                break;
            }
        }
        Ok(count)
    }

    pub fn putc(&mut self, byte: u8) -> Result<()> {
        self.write(&[byte])
    }

    pub fn write(&mut self, bytes: &[u8]) -> Result<()> {
        if !self.isBuffered {
            return self.file.write_all(bytes);
        }
        if !self.isWriting {
            self.synchronize()?;
            self.isWriting = true;
        }
        if self.buffer.len() + bytes.len() > BUFFER_SIZE {
            self.writePending()?;
        }
        if bytes.len() >= BUFFER_SIZE {
            return self.file.write_all(bytes);
        }
        self.buffer.extend_from_slice(bytes);
        self.position = self.buffer.len();
        Ok(())
    }

    fn writePending(&mut self) -> Result<()> {
        let result = self.file.write_all(&self.buffer);
        self.buffer.clear();
        self.position = 0;
        result
    }

    /// Gives to the system the bytes to write, if any.
    pub fn flush(&mut self) -> Result<()> {
        if self.isWriting {
            self.isWriting = false;
            self.writePending()?;
        }
        Ok(())
    }

    /// Leaves the buffer empty and the position of the system in the one of this file.
    fn synchronize(&mut self) -> Result<()> {
        self.flush()?;
        let unread = self.buffer.len() - self.position;
        self.buffer.clear();
        self.position = 0;
        if unread > 0 {
            self.file.seek(SeekFrom::Current(-(unread as i64)))?;
        }
        Ok(())
    }

    /// The position, or an error when the file has none, as a pipe.
    pub fn tell(&mut self) -> Result<i64> {
        let here = self.file.stream_position()? as i64;
        Ok(if self.isWriting {
            here + self.buffer.len() as i64
        } else {
            here - (self.buffer.len() - self.position) as i64
        })
    }

    pub fn seek(&mut self, position: SeekFrom) -> Result<()> {
        self.synchronize()?;
        self.file.seek(position)?;
        Ok(())
    }

    /// Changes the size of the file. The position is the same.
    pub fn truncate(&mut self, length: u64) -> Result<()> {
        self.synchronize()?;
        self.file.set_len(length)
    }

    pub fn getMetadata(&self) -> Result<Metadata> {
        self.file.metadata()
    }

    /// Asks for the lock of the whole file, without waiting. False when another program
    /// has it.
    pub fn tryLock(&mut self) -> Result<bool> {
        loop {
            match self.file.try_lock() {
                Ok(()) => {
                    self.isLocked = true;
                    return Ok(true);
                }
                Err(TryLockError::WouldBlock) => return Ok(false),
                Err(TryLockError::Error(error)) if error.kind() == ErrorKind::Interrupted => {}
                Err(TryLockError::Error(error)) => return Err(error),
            }
        }
    }

    pub fn unlock(&mut self) -> Result<()> {
        self.isLocked = false;
        self.file.unlock()
    }
}

/// The lock is released here and not left to the `close` of the system: a program that is
/// being started by another thread has a copy of the file for a moment, which would keep it.
impl Drop for _CFile {
    fn drop(&mut self) {
        if self.isLocked {
            // There is nobody to tell the error to
            let _ = self.file.unlock();
        }
    }
}
