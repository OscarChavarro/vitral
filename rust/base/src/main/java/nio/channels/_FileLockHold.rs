use std::fs::Metadata;
use std::os::unix::fs::MetadataExt;
use std::sync::{Mutex, MutexGuard, PoisonError};

/// The place of a `FileChannel` in the locks of this program, while it has the lock of
/// its file (internal to `FileChannel` and `FileLock`, as the `FileLockTable` of the
/// JDK). Dropping it frees the place.
pub struct _FileLockHold {
    device: u64,
    node: u64,
}

/// The device and the node of the files that this program has locked.
static LOCKED: Mutex<Vec<(u64, u64)>> = Mutex::new(Vec::new());

fn locked() -> MutexGuard<'static, Vec<(u64, u64)>> {
    LOCKED.lock().unwrap_or_else(PoisonError::into_inner)
}

impl _FileLockHold {
    /// The place of the file, or `None` when it is already in the table.
    pub fn add(file: &Metadata) -> Option<_FileLockHold> {
        let hold = (file.dev(), file.ino());
        let mut table = locked();
        if table.contains(&hold) {
            return None;
        }
        table.push(hold);
        Some(_FileLockHold {
            device: hold.0,
            node: hold.1,
        })
    }
}

impl Drop for _FileLockHold {
    fn drop(&mut self) {
        locked().retain(|&hold| hold != (self.device, self.node));
    }
}
