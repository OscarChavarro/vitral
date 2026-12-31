use std::process::Command;

use vitral_base::java::io::FileOutputStream;
use vitral_base::java::lang::{AutoCloseable, ThrowableType};
use vitral_base::java::nio::channels::{ClosedChannelException, OverlappingFileLockException};

// The exclusive lock of a file, between its streams and other programs.

/// A new file, removed when the object is dropped.
struct LockedFile {
    path: String,
}

impl LockedFile {
    fn new(name: &str) -> LockedFile {
        let path = std::env::temp_dir().join(format!("vitralFileLock{}_{name}", std::process::id()));
        std::fs::write(&path, []).unwrap();
        LockedFile {
            path: path.to_str().unwrap().to_string(),
        }
    }

    /// Whether the shell command `flock`, which asks for the same lock, gets it.
    fn lockFromShell(&self) -> bool {
        Command::new("flock")
            .args(["--nonblock", &self.path, "true"])
            .status()
            .unwrap()
            .success()
    }
}

impl Drop for LockedFile {
    fn drop(&mut self) {
        let _ = std::fs::remove_file(&self.path);
    }
}

fn isOverlapping(stream: &FileOutputStream) -> bool {
    let result = stream.getChannel().tryLock();
    result
        .err()
        .is_some_and(|exception| exception.isInstanceOf::<OverlappingFileLockException>())
}

#[test]
fn isRefusedWhileAnotherStreamHasIt() {
    let file = LockedFile::new("refused");
    let first = FileOutputStream::new(&file.path).unwrap();
    let mut lock = first.getChannel().tryLock().unwrap().unwrap();
    assert!(lock.isValid());

    let second = FileOutputStream::new(&file.path).unwrap();
    assert!(isOverlapping(&second));
    assert!(isOverlapping(&first));

    lock.release().unwrap();
    assert!(!lock.isValid());
    lock.release().unwrap();
    assert!(second.getChannel().tryLock().unwrap().is_some());
}

#[test]
fn isReleasedWhenTheStreamIsClosed() {
    let file = LockedFile::new("closed");
    let first = FileOutputStream::new(&file.path).unwrap();
    let mut lock = first.getChannel().tryLock().unwrap().unwrap();
    first.close().unwrap();
    assert!(!lock.isValid());
    let exception = lock.release().err().unwrap();
    assert!(exception.isInstanceOf::<ClosedChannelException>());

    let second = FileOutputStream::new(&file.path).unwrap();
    assert!(second.getChannel().tryLock().unwrap().is_some());
}

/// The lock object may live more than the stream.
#[test]
fn isReleasedWhenTheStreamIsDropped() {
    let file = LockedFile::new("dropped");
    let first = FileOutputStream::new(&file.path).unwrap();
    let lock = first.getChannel().tryLock().unwrap().unwrap();
    drop(first);
    assert!(!lock.isValid());

    let second = FileOutputStream::new(&file.path).unwrap();
    assert!(second.getChannel().tryLock().unwrap().is_some());
}

/// Dropping the lock object does not release the lock.
#[test]
fn isKeptWhenTheLockIsDropped() {
    let file = LockedFile::new("kept");
    let stream = FileOutputStream::new(&file.path).unwrap();
    drop(stream.getChannel().tryLock().unwrap().unwrap());
    assert!(isOverlapping(&stream));
}

#[test]
fn isTheOneOfTheShellCommand() {
    if Command::new("flock").arg("--version").output().is_err() {
        eprintln!("no flock command");
        return;
    }
    let file = LockedFile::new("shell");
    let stream = FileOutputStream::new(&file.path).unwrap();
    assert!(file.lockFromShell());
    let mut lock = stream.getChannel().tryLock().unwrap().unwrap();
    assert!(!file.lockFromShell());
    lock.release().unwrap();
    assert!(file.lockFromShell());
}

/// A lock of another program, here another open file that is not of the port.
#[test]
fn isNoneWhenAnotherProgramHasIt() {
    let file = LockedFile::new("other");
    let other = std::fs::File::open(&file.path).unwrap();
    other.lock().unwrap();
    let stream = FileOutputStream::new(&file.path).unwrap();

    assert!(stream.getChannel().tryLock().unwrap().is_none());
    other.unlock().unwrap();
    assert!(stream.getChannel().tryLock().unwrap().is_some());
}

#[test]
fn needsAnOpenChannel() {
    let file = LockedFile::new("open");
    let stream = FileOutputStream::new(&file.path).unwrap();
    stream.close().unwrap();
    let exception = stream.getChannel().tryLock().err().unwrap();
    assert!(exception.isInstanceOf::<ClosedChannelException>());
}

#[test]
fn isReleasedWhenItIsClosed() {
    // Arrange
    let file = LockedFile::new("close");
    let stream = FileOutputStream::new(&file.path).unwrap();
    let mut lock = stream.getChannel().tryLock().unwrap().unwrap();

    // Action
    AutoCloseable::close(&mut lock).unwrap();
    lock.close().unwrap();

    // Assert
    assert!(!lock.isValid());
    assert!(stream.getChannel().tryLock().unwrap().is_some());
}
