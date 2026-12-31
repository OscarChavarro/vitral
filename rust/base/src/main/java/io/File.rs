use std::fs::{DirBuilder, Metadata, OpenOptions};
use std::os::unix::ffi::OsStrExt;
use std::os::unix::fs::{DirBuilderExt, MetadataExt};
use std::time::UNIX_EPOCH;

use crate::java::io::_FileOpener;
use crate::java::lang::String;
use crate::java::nio::file::Path;
use crate::java::util::ArrayList;

/// Port of `java.io.File`: the path of a file or a directory.
///
/// Rust port note: the standard library of Rust does not have `access`. `canRead` and
/// `canWrite` open the regular files and the directories to be read; for the others, and
/// to write in a directory, they look at the permissions of the user in the mode of the
/// file.
#[derive(Clone)]
pub struct File {
    path: String,
}

/// Bits of a permission in the last digit of a mode.
const READ: u32 = 4;
const WRITE: u32 = 2;

/// The effective numbers of a line of `/proc/self/status`, as `Gid`.
fn processNumbers(status: &str, name: &str) -> Vec<u32> {
    status
        .lines()
        .find_map(|line| line.strip_prefix(name)?.strip_prefix(':'))
        .map(|numbers| {
            numbers
                .split_whitespace()
                .filter_map(|text| text.parse().ok())
                .collect()
        })
        .unwrap_or_default()
}

/// Whether the mode of a file gives a permission to the user of this program; to
/// anybody, in a system that does not tell who the user is.
fn hasPermission(file: &Metadata, permission: u32) -> bool {
    let mode = file.mode();
    let Ok(status) = std::fs::read_to_string("/proc/self/status") else {
        return mode & (permission * 0o111) != 0;
    };
    // The first number is the real one, as in `access`
    let user = processNumbers(&status, "Uid").first().copied();
    let group = processNumbers(&status, "Gid").first().copied();
    if user == Some(0) {
        true
    } else if user == Some(file.uid()) {
        mode & (permission << 6) != 0
    } else if group == Some(file.gid()) || processNumbers(&status, "Groups").contains(&file.gid()) {
        mode & (permission << 3) != 0
    } else {
        mode & permission != 0
    }
}

impl File {
    /// As in Java, the path has no repeated separators nor one at its end.
    pub fn new(path: impl AsRef<[u8]>) -> File {
        File {
            path: Path::of(path).toString(),
        }
    }

    fn systemPath(&self) -> &std::path::Path {
        _FileOpener::_systemPath(&self.path)
    }

    /// What the system knows of the file, or `None` when it does not exist.
    fn status(&self) -> Option<Metadata> {
        std::fs::metadata(self.systemPath()).ok()
    }

    pub fn getPath(&self) -> String {
        self.path.clone()
    }

    /// Path resolved against the current working directory (not normalized, as in the
    /// JDK).
    pub fn getAbsolutePath(&self) -> String {
        if self.path.charAt(0) == b'/' {
            return self.path.clone();
        }
        let Ok(current) = std::env::current_dir() else {
            return self.path.clone();
        };
        let cwd = String::from(current.as_os_str().as_bytes());
        if self.path.isEmpty() {
            return cwd;
        }
        let separator = if cwd.endsWith("/") { "" } else { "/" };
        cwd + separator + &self.path
    }

    pub fn getName(&self) -> String {
        self.path.substring(self.path.lastIndexOf('/') + 1)
    }

    pub fn exists(&self) -> bool {
        self.status().is_some()
    }

    pub fn isDirectory(&self) -> bool {
        self.status().is_some_and(|status| status.is_dir())
    }

    pub fn isFile(&self) -> bool {
        self.status().is_some_and(|status| !status.is_dir())
    }

    /// As Java, the permission of the file or the directory, which must exist.
    pub fn canRead(&self) -> bool {
        match self.status() {
            Some(status) if status.is_file() => std::fs::File::open(self.systemPath()).is_ok(),
            Some(status) if status.is_dir() => std::fs::read_dir(self.systemPath()).is_ok(),
            Some(status) => hasPermission(&status, READ),
            None => false,
        }
    }

    /// As Java, the permission of the file or the directory, which must exist.
    pub fn canWrite(&self) -> bool {
        match self.status() {
            Some(status) if status.is_file() => OpenOptions::new().write(true).open(self.systemPath()).is_ok(),
            Some(status) => hasPermission(&status, WRITE),
            None => false,
        }
    }

    /// Time of the last change of the content of this file, in milliseconds since
    /// 1970-01-01 00:00 UTC, or 0 when it does not exist, as Java does.
    pub fn lastModified(&self) -> i64 {
        let Some(time) = self.status().and_then(|status| status.modified().ok()) else {
            return 0;
        };
        match time.duration_since(UNIX_EPOCH) {
            Ok(after) => after.as_millis() as i64,
            Err(before) => -(before.duration().as_nanos().div_ceil(1_000_000) as i64),
        }
    }

    /// Creates this directory and the ones that contain it. True if it exists at the
    /// end, also when nothing was created.
    pub fn mkdirs(&self) -> bool {
        if self.path.isEmpty() {
            return false;
        }
        if self.isDirectory() {
            return true;
        }
        let mut builder = DirBuilder::new();
        builder.mode(0o775);
        for i in 1..self.path.length() {
            if self.path.charAt(i) == b'/' {
                // The last one tells whether they could be created
                let _ = builder.create(_FileOpener::_systemPath(&self.path.substring_int(0, i)));
            }
        }
        builder.create(self.systemPath()).is_ok() || self.isDirectory()
    }

    /// Renames this file; an existing file `dest` is replaced, as Java does in Unix.
    /// True if the file was renamed.
    pub fn renameTo(&self, dest: &File) -> bool {
        std::fs::rename(self.systemPath(), dest.systemPath()).is_ok()
    }

    pub fn toPath(&self) -> Path {
        Path::of(&self.path)
    }

    /// Names of the entries of this directory (no "." / ".."), in unspecified order as
    /// in the JDK. Empty list if this is not a readable directory.
    pub fn list(&self) -> ArrayList<String> {
        let mut names = ArrayList::new();
        if let Ok(entries) = std::fs::read_dir(self.systemPath()) {
            for entry in entries.map_while(Result::ok) {
                names.add(String::from(entry.file_name().as_bytes()));
            }
        }
        names
    }

    /// Same as `list`, but as `File` objects.
    pub fn listFiles(&self) -> ArrayList<File> {
        let needsSlash = !self.path.isEmpty() && !self.path.endsWith("/");
        let mut files = ArrayList::new();
        for name in &self.list() {
            files.add(File {
                path: self.path.concat(if needsSlash { "/" } else { "" }) + name,
            });
        }
        files
    }
}
