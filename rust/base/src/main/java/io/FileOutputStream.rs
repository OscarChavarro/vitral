use std::fs::OpenOptions;

use crate::java::io::{_CFile, _FileOpener, FileDescriptor, FileNotFoundException, IOException, OutputStream};
use crate::java::lang::String;
use crate::java::nio::channels::FileChannel;

/// Port of `java.io.FileOutputStream`. As in Java, the constructor gives
/// `FileNotFoundException`, and writing to a closed stream, or a write, flush or close
/// error, gives `IOException`. The file is closed when the stream is dropped, without
/// telling its errors.
///
/// As in C++, and unlike Java, the bytes are kept in a buffer until it is full, `flush`,
/// `close` or `System::exit`.
///
/// Rust port note: the methods take `&self`, as the open file is shared with the channel,
/// so `&stream` is also an `OutputStream`.
pub struct FileOutputStream {
    fd: FileDescriptor,
    /// It has the open file.
    channel: FileChannel,
}

fn streamClosed() -> IOException {
    IOException::new("Stream Closed")
}

fn writeError(_error: std::io::Error) -> IOException {
    IOException::new("Write error")
}

impl FileOutputStream {
    pub fn new(fileName: impl AsRef<[u8]>) -> Result<FileOutputStream, FileNotFoundException> {
        let name = String::from(fileName.as_ref());
        let stream = _FileOpener::open(&name, OpenOptions::new().write(true).create(true).truncate(true), None)?;
        Ok(FileOutputStream::withChannel(FileChannel::_newWriter(Some(stream))))
    }

    /// Writes to a file that is already open (as Java's `FileOutputStream` over the
    /// `FileDescriptor.out` or `err` of `System.out` and `System.err`), without a buffer.
    /// `None` makes a closed stream.
    pub fn new_FILE(openFile: Option<std::fs::File>) -> FileOutputStream {
        FileOutputStream::withChannel(FileChannel::_new(openFile.map(|file| _CFile::new(file, false))))
    }

    fn withChannel(channel: FileChannel) -> FileOutputStream {
        let fd = FileDescriptor::new();
        fd._setValid(channel.isOpen());
        FileOutputStream { fd, channel }
    }

    pub fn write(&self, value: i32) -> Result<(), IOException> {
        match &mut self.channel._lock().stream {
            Some(stream) => stream.putc(value as u8).map_err(writeError),
            None => Err(streamClosed()),
        }
    }

    pub fn write_bytes(&self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
        let bytes = &buffer[offset as usize..][..length as usize];
        if bytes.is_empty() {
            return Ok(());
        }
        match &mut self.channel._lock().stream {
            Some(stream) => stream.write(bytes).map_err(writeError),
            None => Err(streamClosed()),
        }
    }

    pub fn flush(&self) -> Result<(), IOException> {
        match &mut self.channel._lock().stream {
            Some(stream) => stream.flush().map_err(writeError),
            None => Ok(()),
        }
    }

    pub fn close(&self) -> Result<(), IOException> {
        self.fd._setValid(false);
        match self.channel._takeStream() {
            Some(mut stream) => stream.flush().map_err(writeError),
            None => Ok(()),
        }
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

impl Drop for FileOutputStream {
    fn drop(&mut self) {
        // Its errors can not be told
        let _ = self.close();
    }
}

macro_rules! fileOutput {
    ($($type:ty),*) => {
        $(
            impl OutputStream for $type {
                fn write(&mut self, value: i32) -> Result<(), IOException> {
                    FileOutputStream::write(self, value)
                }

                fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
                    FileOutputStream::write_bytes(self, buffer, offset, length)
                }

                fn flush(&mut self) -> Result<(), IOException> {
                    FileOutputStream::flush(self)
                }

                fn close(&mut self) -> Result<(), IOException> {
                    FileOutputStream::close(self)
                }
            }
        )*
    };
}

fileOutput!(FileOutputStream, &FileOutputStream);
