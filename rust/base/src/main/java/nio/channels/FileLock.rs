use crate::java::io::IOException;
use crate::java::lang::AutoCloseable;
use crate::java::nio::channels::{ClosedChannelException, FileChannel};

/// Port of the exclusive locks of `java.nio.channels.FileLock`: the lock of a whole
/// file, that `FileChannel::tryLock` gives. It is held for the program, and only stops
/// the programs that ask for it too. The system releases it when the file is closed or
/// the program ends, in any way. Dropping this object does not release it.
///
/// The lock is the one of `flock` of the system, the same of the command `flock` of the
/// shell. As in Java, asking for a second lock of a file in the same program gives
/// `OverlappingFileLockException`.
///
/// Rust port note: the lock is `std::fs::File::try_lock`, which uses `flock` too.
pub struct FileLock {
    /// The channel of the file stream that has the lock.
    channel: FileChannel,
    isReleased: bool,
}

impl FileLock {
    /// Internal to `FileChannel`.
    pub fn _new(lockedChannel: FileChannel) -> FileLock {
        FileLock {
            channel: lockedChannel,
            isReleased: false,
        }
    }

    /// False once the lock is released or its channel is closed.
    pub fn isValid(&self) -> bool {
        !self.isReleased && self.channel.isOpen()
    }

    /// Releases the lock, before its file stream is closed. The second time it does
    /// nothing. Gives `ClosedChannelException` when the channel is closed, and
    /// `IOException` when the system does not release it.
    pub fn release(&mut self) -> Result<(), IOException> {
        let mut content = self.channel._lock();
        let Some(stream) = &mut content.stream else {
            return Err(ClosedChannelException::default().into());
        };
        if self.isReleased {
            return Ok(());
        }
        let result = stream.unlock();
        self.isReleased = true;
        content.lockHold = None;
        result.map_err(|_| IOException::new("The file lock was not released"))
    }

    /// As `release`.
    pub fn close(&mut self) -> Result<(), IOException> {
        self.release()
    }
}

impl AutoCloseable for FileLock {
    fn close(&mut self) -> Result<(), IOException> {
        FileLock::close(self)
    }
}
