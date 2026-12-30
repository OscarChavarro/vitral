use std::fs::OpenOptions;

use crate::java::io::{_CFile, _FileOpener, FileDescriptor, IOException};
use crate::java::lang::{Exception, IllegalArgumentException, IndexOutOfBoundsException, String};
use crate::java::nio::channels::FileChannel;

/// Port of `java.io.RandomAccessFile`: a file read and written at any byte position.
/// Mode `"r"` opens for reading, mode `"rw"` for reading and writing; as in Java, `"rw"`
/// creates the file when it does not exist and does not truncate it (use `setLength(0)`
/// for that). The constructor gives `FileNotFoundException`, or
/// `IllegalArgumentException` for an unknown mode; failed operations give `IOException`.
/// The file is closed when the object is dropped.
///
/// The `DataInput` and `DataOutput` methods are not ported.
///
/// Rust port note: the methods take `&self`, as the open file is shared with the channel.
/// The change between reading and writing is done by `_CFile`.
pub struct RandomAccessFile {
    writable: bool,
    fd: FileDescriptor,
    /// It has the open file.
    channel: FileChannel,
}

/// The place of the bytes in a buffer of `size` bytes.
fn rangeOf(size: usize, offset: i32, length: i32) -> Result<std::ops::Range<usize>, IndexOutOfBoundsException> {
    if offset < 0 || length < 0 || offset as usize + length as usize > size {
        return Err(IndexOutOfBoundsException::default());
    }
    Ok(offset as usize..offset as usize + length as usize)
}

impl RandomAccessFile {
    pub fn new(name: impl AsRef<[u8]>, mode: impl AsRef<[u8]>) -> Result<RandomAccessFile, Exception> {
        let name = String::from(name.as_ref());
        let mode = String::from(mode.as_ref());
        let writable = mode == "rw";
        let mut options = OpenOptions::new();
        options.read(true).write(writable);
        let stream = if mode == "r" {
            _FileOpener::open(&name, &options, None)?
        } else if writable {
            _FileOpener::open(&name, &options, Some(options.clone().create(true).truncate(true)))?
        } else {
            return Err(IllegalArgumentException::new(format!(
                "Illegal mode \"{mode}\" must be one of \"r\" or \"rw\""
            ))
            .into());
        };
        let fd = FileDescriptor::new();
        fd._setValid(true);
        Ok(RandomAccessFile {
            writable,
            fd,
            channel: FileChannel::_newWriter(Some(stream)),
        })
    }

    /// Does the action with the open file. Gives an exception when it is closed.
    fn withStream<R>(&self, action: impl FnOnce(&mut _CFile) -> R) -> Result<R, IOException> {
        match &mut self.channel._lock().stream {
            Some(stream) => Ok(action(stream)),
            None => Err(IOException::new("Stream Closed")),
        }
    }

    fn requireOpen(&self) -> Result<(), IOException> {
        self.withStream(|_| ())
    }

    fn requireWritable(&self) -> Result<(), IOException> {
        self.requireOpen()?;
        if !self.writable {
            return Err(IOException::new("Bad file descriptor"));
        }
        Ok(())
    }

    pub fn getFD(&self) -> &FileDescriptor {
        &self.fd
    }

    pub fn getChannel(&self) -> &FileChannel {
        &self.channel
    }

    /// The next byte, or -1 at the end of the file.
    pub fn read(&self) -> Result<i32, IOException> {
        let byte = self
            .withStream(_CFile::getc)?
            .map_err(|_| IOException::new("Read error"))?;
        Ok(byte.map_or(-1, i32::from))
    }

    /// Gives an `IOException`, or an `IndexOutOfBoundsException` when the bytes are not in
    /// the buffer.
    pub fn read_bytes(&self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, Exception> {
        self.requireOpen()?;
        let range = rangeOf(buffer.len(), offset, length)?;
        if length == 0 {
            return Ok(0);
        }
        let n = self
            .withStream(|stream| stream.read(&mut buffer[range]))?
            .map_err(|_| IOException::new("Read error"))?;
        Ok(if n == 0 { -1 } else { n as i32 })
    }

    pub fn skipBytes(&self, count: i32) -> Result<i32, IOException> {
        if count <= 0 {
            return Ok(0);
        }
        let start = self.getFilePointer()?;
        let target = (start + i64::from(count)).min(self.length()?);
        self.seek(target)?;
        Ok((target - start) as i32)
    }

    pub fn write(&self, value: i32) -> Result<(), IOException> {
        self.requireWritable()?;
        self.withStream(|stream| stream.putc(value as u8))?
            .map_err(|_| IOException::new("Write error"))
    }

    /// Gives an `IOException`, or an `IndexOutOfBoundsException` when the bytes are not in
    /// the buffer.
    pub fn write_bytes(&self, buffer: &[u8], offset: i32, length: i32) -> Result<(), Exception> {
        self.requireWritable()?;
        let range = rangeOf(buffer.len(), offset, length)?;
        if length == 0 {
            return Ok(());
        }
        self.withStream(|stream| stream.write(&buffer[range]))?
            .map_err(|_| IOException::new("Write error"))?;
        Ok(())
    }

    pub fn getFilePointer(&self) -> Result<i64, IOException> {
        self.requireOpen()?;
        self.channel.position()
    }

    pub fn seek(&self, newPosition: i64) -> Result<(), IOException> {
        self.requireOpen()?;
        if newPosition < 0 {
            return Err(IOException::new("Negative seek offset"));
        }
        self.channel._seek(newPosition)
    }

    pub fn length(&self) -> Result<i64, IOException> {
        self.requireOpen()?;
        self.channel.size()
    }

    pub fn setLength(&self, newLength: i64) -> Result<(), IOException> {
        self.requireWritable()?;
        if newLength < 0 {
            return Err(IOException::new("Negative length"));
        }
        self.withStream(|stream| stream.truncate(newLength as u64))?
            .map_err(|_| IOException::new("Truncation failed"))?;
        if self.getFilePointer()? > newLength {
            self.seek(newLength)?;
        }
        Ok(())
    }

    pub fn close(&self) -> Result<(), IOException> {
        self.fd._setValid(false);
        match self.channel._takeStream() {
            Some(mut stream) => stream.flush().map_err(|_| IOException::new("Close failed")),
            None => Ok(()),
        }
    }
}

impl Drop for RandomAccessFile {
    fn drop(&mut self) {
        // Its errors can not be told
        let _ = self.close();
    }
}
