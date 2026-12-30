use std::ffi::OsStr;
use std::fs::OpenOptions;
use std::os::unix::ffi::OsStrExt;
use std::path::Path;

use crate::java::io::{_CFile, File, FileNotFoundException};
use crate::java::lang::String;

/// Opens the files of `FileInputStream`, `FileOutputStream` and `RandomAccessFile`
/// (internal to them), with the errors of the native `open` of the JDK.
pub struct _FileOpener;

impl _FileOpener {
    /// `otherMode`: options to try when the first ones fail. Gives an exception when the
    /// file can not be opened, or is a directory.
    pub fn open(
        name: &String,
        mode: &OpenOptions,
        otherMode: Option<&OpenOptions>,
    ) -> Result<_CFile, FileNotFoundException> {
        // The system opens a directory for reading; the JDK refuses it
        if File::new(name).isDirectory() {
            return Err(FileNotFoundException::new(name.concat(" (Is a directory)")));
        }
        let path = _FileOpener::_systemPath(name);
        let mut result = mode.open(path);
        if let (Err(_), Some(otherMode)) = (&result, otherMode) {
            result = otherMode.open(path);
        }
        match result {
            Ok(file) => Ok(_CFile::new(file, true)),
            Err(error) => Err(FileNotFoundException::new(
                name.concat(" (") + _FileOpener::_errorText(&error) + ")",
            )),
        }
    }

    /// The name of a file as the system takes it: its bytes.
    pub fn _systemPath(name: &String) -> &Path {
        Path::new(OsStr::from_bytes(name.c_str()))
    }

    /// The text of `strerror`.
    pub fn _errorText(error: &std::io::Error) -> String {
        let text = error.to_string();
        String::from(text.split(" (os error").next().unwrap_or(&text))
    }
}
