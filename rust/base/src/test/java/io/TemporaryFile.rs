use std::sync::atomic::{AtomicU32, Ordering};

/// A new empty file in the temporary folder, removed when the object is dropped.
pub struct TemporaryFile {
    path: String,
}

impl TemporaryFile {
    pub fn new() -> TemporaryFile {
        static COUNT: AtomicU32 = AtomicU32::new(0);
        let count = COUNT.fetch_add(1, Ordering::Relaxed);
        let path = std::env::temp_dir().join(format!("vitralTest{}_{count}", std::process::id()));
        std::fs::write(&path, []).unwrap();
        TemporaryFile {
            path: path.to_str().unwrap().to_string(),
        }
    }

    pub fn name(&self) -> &str {
        &self.path
    }

    /// Replaces the content of the file.
    pub fn write(&self, bytes: &[u8]) {
        std::fs::write(&self.path, bytes).unwrap();
    }
}

impl Drop for TemporaryFile {
    fn drop(&mut self) {
        // The test may have removed it, or made a directory of it
        if std::fs::remove_file(&self.path).is_err() {
            let _ = std::fs::remove_dir(&self.path);
        }
    }
}
