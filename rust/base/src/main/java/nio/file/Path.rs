use crate::java::lang::{String, StringBuilder};

/// Port of `java.nio.file.Path`: the name of a file, without repeated or trailing
/// separators. It is obtained with `of` or with `File::toPath`.
#[derive(Clone)]
pub struct Path {
    path: String,
}

impl Path {
    pub fn of(first: impl AsRef<[u8]>) -> Path {
        let first = String::from(first.as_ref());
        let mut normalized = StringBuilder::new();
        for i in 0..first.length() {
            let c = first.charAt(i);
            let repeated = i > 0 && first.charAt(i - 1) == b'/';
            if c != b'/' || !repeated {
                normalized.append(c);
            }
        }
        let path = normalized.toString();
        let size = path.length();
        if size > 1 && path.charAt(size - 1) == b'/' {
            return Path {
                path: path.substring_int(0, size - 1),
            };
        }
        Path { path }
    }

    pub fn toString(&self) -> String {
        self.path.clone()
    }
}
