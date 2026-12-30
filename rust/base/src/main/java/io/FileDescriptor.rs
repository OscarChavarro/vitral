use std::sync::atomic::{AtomicBool, Ordering};

/// Port of `java.io.FileDescriptor`: the handle of a file, owned by the stream that
/// opened it. `valid` is true while the file is open.
///
/// Rust port note: `_setValid` is the method of `_FileDescriptorImpl` of C++.
pub struct FileDescriptor {
    open: AtomicBool,
}

impl FileDescriptor {
    pub const fn new() -> FileDescriptor {
        FileDescriptor {
            open: AtomicBool::new(false),
        }
    }

    pub fn valid(&self) -> bool {
        self.open.load(Ordering::Relaxed)
    }

    /// Internal to the file streams: marks it valid while the file is open.
    pub fn _setValid(&self, isOpen: bool) {
        self.open.store(isOpen, Ordering::Relaxed);
    }
}
