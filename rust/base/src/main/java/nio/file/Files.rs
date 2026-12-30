use std::io::ErrorKind;

use crate::java::io::{
    _FileOpener, ByteArrayOutputStream, File, FileInputStream, FileOutputStream, IOException, InputStream,
};
use crate::java::lang::String;
use crate::java::nio::file::{Path, StandardCopyOption};

/// Port of the part of `java.nio.file.Files` used by VITRAL. Its methods give an
/// `IOException` when the file can not be read, written or deleted.
pub struct Files;

/// As in Java, the empty path is the current directory.
fn systemName(path: &Path) -> String {
    let name = path.toString();
    if name.isEmpty() { String::from(".") } else { name }
}

/// Removes a file, a symbolic link or an empty directory, as `remove` of C.
fn remove(name: &String) -> std::io::Result<()> {
    let path = _FileOpener::_systemPath(name);
    if std::fs::symlink_metadata(path).is_ok_and(|status| status.is_dir()) {
        std::fs::remove_dir(path)
    } else {
        std::fs::remove_file(path)
    }
}

/// The rest of the bytes of a stream.
fn readAll(mut input: FileInputStream) -> Result<ByteArrayOutputStream, IOException> {
    let mut content = ByteArrayOutputStream::new();
    let mut buffer = [0; 4096];
    loop {
        let count = InputStream::read_bytes(&mut input, &mut buffer, 0, 4096)?;
        if count <= 0 {
            return Ok(content);
        }
        content.write_bytes(&buffer, 0, count);
    }
}

fn copyContent(input: &FileInputStream, output: &FileOutputStream) -> Result<(), IOException> {
    let mut input = input;
    let mut buffer = [0; 4096];
    loop {
        let count = InputStream::read_bytes(&mut input, &mut buffer, 0, 4096)?;
        if count <= 0 {
            return output.close();
        }
        output.write_bytes(&buffer, 0, count)?;
    }
}

impl Files {
    /// Reads a whole text file.
    pub fn readString(path: &Path) -> Result<String, IOException> {
        let input = FileInputStream::new(path.toString())?;
        Ok(String::from(readAll(input)?.toByteArray()))
    }

    /// Reads a whole file.
    pub fn readAllBytes(path: &Path) -> Result<Vec<u8>, IOException> {
        let input = FileInputStream::new(systemName(path))?;
        Ok(readAll(input)?.toByteArray().to_vec())
    }

    /// Writes the bytes as the whole content of a file, which is created if it did not
    /// exist. Gives `path`.
    pub fn write(path: &Path, bytes: &[u8]) -> Result<Path, IOException> {
        let output = FileOutputStream::new(systemName(path))?;
        output.write_bytes(bytes, 0, bytes.len() as i32)?;
        output.close()?;
        Ok(path.clone())
    }

    /// Copies a file to another one, which must not exist. Gives `target`.
    ///
    /// Deviation from Java: directories are not copied (Java creates an empty one), nor
    /// the permissions of the file.
    pub fn copy(source: &Path, target: &Path) -> Result<Path, IOException> {
        let sourceName = systemName(source);
        let targetName = systemName(target);
        let input = FileInputStream::new(&sourceName)?;
        if sourceName == targetName {
            // As in Java, a file copied over itself does not change
            return Ok(target.clone());
        }
        if File::new(&targetName).exists() {
            // Java's FileAlreadyExistsException
            return Err(IOException::new(targetName));
        }
        let output = FileOutputStream::new(&targetName)?;
        if let Err(exception) = copyContent(&input, &output) {
            drop(output);
            // The first problem is the one to tell
            let _ = remove(&targetName);
            return Err(exception);
        }
        Ok(target.clone())
    }

    /// As `copy`, with the options of Java (one, as VITRAL has only
    /// `REPLACE_EXISTING`).
    pub fn copy_StandardCopyOption(
        source: &Path,
        target: &Path,
        option: StandardCopyOption,
    ) -> Result<Path, IOException> {
        let sourceName = systemName(source);
        let sourceFile = File::new(&sourceName);
        if option == StandardCopyOption::REPLACE_EXISTING
            && sourceFile.isFile()
            && sourceFile.canRead()
            && sourceName != systemName(target)
        {
            Files::deleteIfExists(target)?;
        }
        Files::copy(source, target)
    }

    /// Deletes a file, a symbolic link (not its target) or an empty directory. False if
    /// the file did not exist.
    pub fn deleteIfExists(path: &Path) -> Result<bool, IOException> {
        let name = systemName(path);
        match remove(&name) {
            Ok(()) => Ok(true),
            Err(error) if error.kind() == ErrorKind::NotFound => Ok(false),
            Err(error) => Err(IOException::new(name + ": " + _FileOpener::_errorText(&error))),
        }
    }
}
