use crate::java::io::{_readerMethods, File, FileInputStream, FileNotFoundException, IOException, InputStream, Reader};

/// Reads a file as ISO-8859-1 characters.
pub struct FileReader {
    stream: FileInputStream,
}

impl FileReader {
    pub fn new(path: impl AsRef<[u8]>) -> Result<FileReader, FileNotFoundException> {
        Ok(FileReader {
            stream: FileInputStream::new(path)?,
        })
    }

    pub fn new_File(file: &File) -> Result<FileReader, FileNotFoundException> {
        FileReader::new(file.getPath())
    }

    pub fn read(&mut self) -> Result<i32, IOException> {
        self.stream.read()
    }

    pub fn read_chars(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        InputStream::read_bytes(&mut self.stream, buffer, offset, length)
    }

    pub fn close(&mut self) -> Result<(), IOException> {
        self.stream.close()
    }
}

impl Reader for FileReader {
    _readerMethods!();
}
