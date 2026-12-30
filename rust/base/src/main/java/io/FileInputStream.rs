use std::fs::OpenOptions;

use crate::java::io::{_CFile, _FileOpener, FileDescriptor, FileNotFoundException, IOException, InputStream};
use crate::java::lang::{Exception, IndexOutOfBoundsException, String};
use crate::java::nio::channels::FileChannel;

/// Port of `java.io.FileInputStream`. As in Java, the constructor gives
/// `FileNotFoundException`, and reading a closed stream or a read error gives
/// `IOException`. The file is closed when the stream is dropped.
///
/// Rust port note: the methods take `&self`, as the open file is shared with the channel,
/// so `&stream` is also an `InputStream`. `available` gives 0 in a terminal, a pipe or a
/// socket, because the standard library of Rust can not ask the system how many bytes
/// have arrived.
pub struct FileInputStream {
    fd: FileDescriptor,
    /// It has the open file.
    channel: FileChannel,
}

fn streamClosed() -> IOException {
    IOException::new("Stream Closed")
}

fn readError(_error: std::io::Error) -> IOException {
    IOException::new("Read error")
}

impl FileInputStream {
    pub fn new(fileName: impl AsRef<[u8]>) -> Result<FileInputStream, FileNotFoundException> {
        let name = String::from(fileName.as_ref());
        let stream = _FileOpener::open(&name, OpenOptions::new().read(true), None)?;
        Ok(FileInputStream::withStream(Some(stream)))
    }

    /// Reads a file that is already open (as Java's `FileInputStream` over the
    /// `FileDescriptor.in` of `System.in`), without a buffer, so the bytes that are not
    /// asked for remain for the others that use it. `None` makes a closed stream.
    pub fn new_FILE(openFile: Option<std::fs::File>) -> FileInputStream {
        FileInputStream::withStream(openFile.map(|file| _CFile::new(file, false)))
    }

    fn withStream(stream: Option<_CFile>) -> FileInputStream {
        let fd = FileDescriptor::new();
        fd._setValid(stream.is_some());
        FileInputStream {
            fd,
            channel: FileChannel::_new(stream),
        }
    }

    /// The next byte, or -1 at the end of the file. As in Java, the end is not
    /// remembered: a terminal may give more.
    pub fn read(&self) -> Result<i32, IOException> {
        match &mut self.channel._lock().stream {
            Some(stream) => Ok(stream.getc().map_err(readError)?.map_or(-1, i32::from)),
            None => Err(streamClosed()),
        }
    }

    /// Waits until it has read `length` bytes or the file ends. Gives an
    /// `IndexOutOfBoundsException` when the bytes are not in the buffer (as an
    /// `InputStream`, it panics), or an `IOException`.
    pub fn read_bytes(&self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, Exception> {
        let destination = usize::try_from(offset)
            .ok()
            .zip(usize::try_from(length).ok())
            .and_then(|(offset, length)| buffer.get_mut(offset..)?.get_mut(..length))
            .ok_or_else(IndexOutOfBoundsException::default)?;
        Ok(self.fill(destination)?)
    }

    fn fill(&self, destination: &mut [u8]) -> Result<i32, IOException> {
        if destination.is_empty() {
            return Ok(0);
        }
        match &mut self.channel._lock().stream {
            Some(stream) => match stream.read(destination).map_err(readError)? {
                0 => Ok(-1),
                count => Ok(count as i32),
            },
            None => Err(streamClosed()),
        }
    }

    pub fn close(&self) -> Result<(), IOException> {
        self.fd._setValid(false);
        self.channel._takeStream();
        Ok(())
    }

    /// As Java: moves `count` bytes forward (backward when negative) and returns
    /// `count`; the position may end past the end of the file. Gives an exception when
    /// the position would be negative.
    pub fn skip(&self, count: i64) -> Result<i64, IOException> {
        if !self.channel.isOpen() {
            return Err(streamClosed());
        }
        let target = self.channel.position()?.saturating_add(count);
        if target < 0 {
            return Err(IOException::new("Negative seek offset"));
        }
        self.channel._seek(target)?;
        Ok(count)
    }

    /// The bytes up to the end of the file, or 0 when it has no positions, as a pipe.
    /// Gives an exception when the stream is closed.
    pub fn available(&self) -> Result<i32, IOException> {
        if !self.channel.isOpen() {
            return Err(streamClosed());
        }
        let Ok(here) = self.channel.position() else {
            return Ok(0);
        };
        let left = self.channel.size()? - here;
        Ok(left.clamp(0, i64::from(i32::MAX)) as i32)
    }

    pub fn getFD(&self) -> &FileDescriptor {
        &self.fd
    }

    /// The channel of this stream (owned by it), to know or change the position and to
    /// know the size of the file.
    pub fn getChannel(&self) -> &FileChannel {
        &self.channel
    }
}

impl Drop for FileInputStream {
    fn drop(&mut self) {
        // The channel may live in a lock of the file
        self.channel._takeStream();
    }
}

macro_rules! fileInput {
    ($($type:ty),*) => {
        $(
            impl InputStream for $type {
                fn read(&mut self) -> Result<i32, IOException> {
                    FileInputStream::read(self)
                }

                fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
                    self.fill(&mut buffer[offset as usize..][..length as usize])
                }

                fn close(&mut self) -> Result<(), IOException> {
                    FileInputStream::close(self)
                }

                fn skip(&mut self, count: i64) -> Result<i64, IOException> {
                    FileInputStream::skip(self, count)
                }

                fn available(&mut self) -> Result<i32, IOException> {
                    FileInputStream::available(self)
                }
            }
        )*
    };
}

fileInput!(FileInputStream, &FileInputStream);
