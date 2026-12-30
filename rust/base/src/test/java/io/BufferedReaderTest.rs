use vitral_base::java::io::{BufferedReader, IOException, InputStream, InputStreamReader, Reader};

/// Gives its text in chunks of a fixed size, as a socket may do.
struct ChunkedInputStream {
    text: &'static [u8],
    position: usize,
    chunk: usize,
}

impl ChunkedInputStream {
    fn new(text: &'static str, chunk: usize) -> ChunkedInputStream {
        ChunkedInputStream {
            text: text.as_bytes(),
            position: 0,
            chunk,
        }
    }
}

impl InputStream for ChunkedInputStream {
    fn read(&mut self) -> Result<i32, IOException> {
        let value = self.text.get(self.position).map_or(-1, |&byte| i32::from(byte));
        self.position += 1;
        Ok(value)
    }

    fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        if self.position >= self.text.len() {
            return Ok(-1);
        }
        let n = (self.text.len() - self.position).min(length as usize).min(self.chunk);
        buffer[offset as usize..][..n].copy_from_slice(&self.text[self.position..][..n]);
        self.position += n;
        Ok(n as i32)
    }

    fn close(&mut self) -> Result<(), IOException> {
        Ok(())
    }
}

#[test]
fn BufferedReaderReadsLinesOverChunks() {
    // Arrange
    let input = ChunkedInputStream::new("first line\r\nsecond\n\nlast\rafter", 3);
    let mut reader = BufferedReader::new(InputStreamReader::new(input));

    // Act / Assert
    assert_eq!("first line", reader.readLine().unwrap().unwrap());
    assert_eq!("second", reader.readLine().unwrap().unwrap());
    assert_eq!("", reader.readLine().unwrap().unwrap());
    assert_eq!("last", reader.readLine().unwrap().unwrap());
    assert_eq!("after", reader.readLine().unwrap().unwrap());
    assert!(reader.readLine().unwrap().is_none());
}

#[test]
fn BufferedReaderReadsCharacters() {
    // Arrange
    let input = ChunkedInputStream::new("one\r\ntwo\r\nthree", 4);
    let mut reader = BufferedReader::new(InputStreamReader::new(input));
    let mut text = [0; 8];
    assert_eq!("one", reader.readLine().unwrap().unwrap());

    // Act / Assert
    assert_eq!(i32::from(b't'), reader.read().unwrap());
    assert_eq!("wo", reader.readLine().unwrap().unwrap());

    // Act
    let nothing = reader.read_chars(&mut text, 0, 0).unwrap();
    let mut count = 0;
    loop {
        let n = reader.read_chars(&mut text, count, 8 - count).unwrap();
        if n <= 0 {
            break;
        }
        count += n;
    }

    // Assert
    assert_eq!(0, nothing);
    assert_eq!(b"three", &text[..count as usize]);
    assert_eq!(-1, reader.read().unwrap());
}

/// A reader of the caller, given as a reference, can be used after the buffered one.
#[test]
fn ReadersCanBeBorrowedAndBoxed() {
    // Arrange
    let mut input = ChunkedInputStream::new("ab", 1);
    let mut boxed: Box<dyn Reader> = Box::new(InputStreamReader::new(&mut input));

    // Act
    let first = BufferedReader::new(&mut boxed).read().unwrap();
    let second = boxed.read().unwrap();

    // Assert
    assert_eq!(i32::from(b'a'), first);
    assert_eq!(i32::from(b'b'), second);
}
