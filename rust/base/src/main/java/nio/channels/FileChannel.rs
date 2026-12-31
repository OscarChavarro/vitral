use std::io::SeekFrom;
use std::sync::{Arc, Mutex, MutexGuard, PoisonError, Weak};

use crate::java::io::{_CFile, IOException};
use crate::java::lang::{Exception, IllegalArgumentException};
use crate::java::nio::channels::{_FileLockHold, ClosedChannelException, FileLock, OverlappingFileLockException};

/// What a file stream, its channel and the lock of its file share.
pub struct _FileChannelContent {
    /// `None` once the file stream is closed.
    pub stream: Option<_CFile>,
    /// Place in the locks of this program, `None` without the lock of the file.
    pub lockHold: Option<_FileLockHold>,
}

/// Port of the positioning part and the exclusive lock of
/// `java.nio.channels.FileChannel`: the channel of a `FileInputStream`,
/// `FileOutputStream` or `RandomAccessFile` (`getChannel`), which owns it. Changing the
/// channel position changes the position of its stream, as in Java. The operations give
/// `IOException` when they fail, and its subclass `ClosedChannelException` when the
/// channel is closed.
///
/// Rust port note: the open file is here, shared by the file stream and the lock, where
/// C++ has pointers to it. The methods that start with `_` are the ones of
/// `_FileChannelImpl` of C++.
pub struct FileChannel {
    content: Arc<Mutex<_FileChannelContent>>,
}

/// The files with bytes that may not be written yet.
static WRITERS: Mutex<Vec<Weak<Mutex<_FileChannelContent>>>> = Mutex::new(Vec::new());

fn illegalSeek<E>(_error: E) -> IOException {
    IOException::new("Illegal seek")
}

impl FileChannel {
    /// `stream`: the open file, or `None` for a closed channel.
    pub fn _new(stream: Option<_CFile>) -> FileChannel {
        FileChannel {
            content: Arc::new(Mutex::new(_FileChannelContent { stream, lockHold: None })),
        }
    }

    /// As `_new`, for a file that `_flushAll` has to write.
    pub fn _newWriter(stream: Option<_CFile>) -> FileChannel {
        let channel = FileChannel::_new(stream);
        let mut writers = WRITERS.lock().unwrap_or_else(PoisonError::into_inner);
        writers.retain(|writer| writer.strong_count() > 0);
        writers.push(Arc::downgrade(&channel.content));
        channel
    }

    /// Writes the pending bytes of all the open files, as `exit` of C does. A file that
    /// is in use by another thread is left as it is.
    pub fn _flushAll() {
        let writers = WRITERS.lock().unwrap_or_else(PoisonError::into_inner).clone();
        for writer in writers.iter().filter_map(Weak::upgrade) {
            if let Ok(mut content) = writer.try_lock()
                && let Some(stream) = &mut content.stream
            {
                // There is nobody to tell the error to
                let _ = stream.flush();
            }
        }
    }

    pub fn _lock(&self) -> MutexGuard<'_, _FileChannelContent> {
        self.content.lock().unwrap_or_else(PoisonError::into_inner)
    }

    /// Closes the channel and gives the file, that the caller closes.
    pub fn _takeStream(&self) -> Option<_CFile> {
        let mut content = self._lock();
        content.lockHold = None;
        content.stream.take()
    }

    /// The channel of the same file, for its lock.
    fn share(&self) -> FileChannel {
        FileChannel {
            content: Arc::clone(&self.content),
        }
    }

    pub fn isOpen(&self) -> bool {
        self._lock().stream.is_some()
    }

    /// Current byte position.
    pub fn position(&self) -> Result<i64, IOException> {
        match &mut self._lock().stream {
            Some(stream) => stream.tell().map_err(illegalSeek),
            None => Err(ClosedChannelException::default().into()),
        }
    }

    /// Moves to the byte `newPosition` (past the end is allowed, as in Java). Gives
    /// `IllegalArgumentException` when it is negative, or an `IOException`.
    pub fn position_long(&self, newPosition: i64) -> Result<&FileChannel, Exception> {
        if newPosition < 0 && self.isOpen() {
            return Err(IllegalArgumentException::new("Negative position").into());
        }
        self._seek(newPosition)?;
        Ok(self)
    }

    /// As `position_long`, for a position that is not negative.
    pub fn _seek(&self, newPosition: i64) -> Result<(), IOException> {
        match &mut self._lock().stream {
            Some(stream) => stream.seek(SeekFrom::Start(newPosition as u64)).map_err(illegalSeek),
            None => Err(ClosedChannelException::default().into()),
        }
    }

    /// Current size of the file in bytes.
    pub fn size(&self) -> Result<i64, IOException> {
        let mut content = self._lock();
        let Some(stream) = &mut content.stream else {
            return Err(ClosedChannelException::default().into());
        };
        let here = stream.tell().map_err(illegalSeek)?;
        stream.flush().map_err(illegalSeek)?;
        // The files that the system makes when they are read, as the ones of `/proc`,
        // have no end: for Java too, their size is 0
        let end = stream.seek(SeekFrom::End(0)).and_then(|()| stream.tell()).unwrap_or(0);
        stream.seek(SeekFrom::Start(here as u64)).map_err(illegalSeek)?;
        Ok(end)
    }

    /// Asks for the exclusive lock of the whole file, without waiting. Gives the lock,
    /// or `None` when another program has it. The errors are:
    /// - `ClosedChannelException` when the channel is closed.
    /// - `OverlappingFileLockException` when this program already has the lock of the
    ///   file, with this channel or another one.
    /// - `IOException` when the system can not lock the file.
    pub fn tryLock(&self) -> Result<Option<FileLock>, Exception> {
        let mut content = self._lock();
        let Some(stream) = &mut content.stream else {
            return Err(ClosedChannelException::default().into());
        };
        let cannotLock = |_| IOException::new("The file can not be locked");
        let file = stream.getMetadata().map_err(cannotLock)?;
        let Some(hold) = _FileLockHold::add(&file) else {
            return Err(OverlappingFileLockException::default().into());
        };
        if !stream.tryLock().map_err(cannotLock)? {
            return Ok(None);
        }
        content.lockHold = Some(hold);
        Ok(Some(FileLock::_new(self.share())))
    }
}
