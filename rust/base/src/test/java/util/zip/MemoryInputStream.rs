use vitral_base::java::io::{IOException, InputStream};

/// The bytes of an array, for the tests of this package.
pub struct MemoryInputStream {
    bytes: Vec<u8>,
    position: usize,
}

impl MemoryInputStream {
    pub fn new(bytes: &[u8]) -> MemoryInputStream {
        MemoryInputStream {
            bytes: bytes.to_vec(),
            position: 0,
        }
    }
}

impl InputStream for MemoryInputStream {
    fn read(&mut self) -> Result<i32, IOException> {
        let mut value = [0];
        Ok(if self.read_bytes(&mut value, 0, 1)? < 0 {
            -1
        } else {
            i32::from(value[0])
        })
    }

    fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        let count = self.available()?.min(length);
        if count == 0 && length > 0 {
            return Ok(-1);
        }
        let next = &self.bytes[self.position..self.position + count as usize];
        buffer[offset as usize..(offset + count) as usize].copy_from_slice(next);
        self.position += count as usize;
        Ok(count)
    }

    fn close(&mut self) -> Result<(), IOException> {
        Ok(())
    }

    fn available(&mut self) -> Result<i32, IOException> {
        Ok((self.bytes.len() - self.position) as i32)
    }
}

/// All the text of a stream, by blocks of 5 bytes.
pub fn textOf(input: &mut impl InputStream) -> Result<String, IOException> {
    let mut text = Vec::new();
    let mut block = [0; 5];
    loop {
        let count = input.read_bytes(&mut block, 0, 5)?;
        if count < 0 {
            break;
        }
        text.extend_from_slice(&block[..count as usize]);
    }
    assert_eq!(0, input.available()?);
    Ok(String::from_utf8(text).unwrap())
}
