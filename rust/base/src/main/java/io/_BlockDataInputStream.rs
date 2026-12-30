use crate::java::io::{_inputStreamMethods, IOException, InputStream, ObjectStreamConstants, StreamCorruptedException};

const MAX_BLOCK_SIZE: usize = 1024;
const HEADER_BLOCKED: i32 = -2;

/// The input of an `ObjectInputStream` (internal to it, as its private
/// `BlockDataInputStream` of the JDK): in block data mode, gives the bytes of the blocks
/// and ends where an object starts; else, gives every byte.
pub struct _BlockDataInputStream<I: InputStream> {
    input: I,
    /// The next byte of `input`, or -1 when it was not read yet.
    peeked: i32,
    buffer: Vec<u8>,
    position: i32,
    /// Bytes in the buffer, or -1 at the end of the block data.
    end: i32,
    /// Bytes of the block that are not in the buffer yet.
    unread: i32,
    blockDataMode: bool,
    resetFound: bool,
}

impl<I: InputStream> _BlockDataInputStream<I> {
    pub fn new(input: I) -> _BlockDataInputStream<I> {
        _BlockDataInputStream {
            input,
            peeked: -1,
            buffer: vec![0; MAX_BLOCK_SIZE],
            position: 0,
            end: -1,
            unread: 0,
            blockDataMode: false,
            resetFound: false,
        }
    }

    fn peekRaw(&mut self) -> Result<i32, IOException> {
        if self.peeked < 0 {
            self.peeked = self.input.read()?;
        }
        Ok(self.peeked)
    }

    fn readRaw(&mut self) -> Result<i32, IOException> {
        if self.peeked >= 0 {
            let value = self.peeked;
            self.peeked = -1;
            return Ok(value);
        }
        self.input.read()
    }

    fn readRaw_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        if length == 0 {
            return Ok(0);
        }
        if self.peeked < 0 {
            return self.input.read_bytes(buffer, offset, length);
        }
        buffer[offset as usize] = self.readRaw()? as u8;
        let count = if length > 1 {
            self.input.read_bytes(buffer, offset + 1, length - 1)?
        } else {
            0
        };
        Ok(if count >= 0 { count + 1 } else { 1 })
    }

    fn availableRaw(&mut self) -> Result<i32, IOException> {
        Ok(self.input.available()? + i32::from(self.peeked >= 0))
    }

    /// Gives the mode before the call. The bytes of the current block have to be read
    /// before leaving the block data mode.
    pub fn setBlockDataMode(&mut self, newMode: bool) -> bool {
        let oldMode = self.blockDataMode;
        if newMode == oldMode {
            return oldMode;
        }
        if newMode {
            self.position = 0;
            self.end = 0;
            self.unread = 0;
        } else {
            assert!(self.position >= self.end, "unread block data");
        }
        self.blockDataMode = newMode;
        oldMode
    }

    pub fn getBlockDataMode(&self) -> bool {
        self.blockDataMode
    }

    /// The bytes of the current block that were not read.
    pub fn currentBlockRemaining(&self) -> i32 {
        if self.blockDataMode && self.end >= 0 {
            self.end - self.position + self.unread
        } else {
            0
        }
    }

    /// Whether the handles were reset since the last call.
    pub fn takeReset(&mut self) -> bool {
        std::mem::take(&mut self.resetFound)
    }

    /// The size of the next block, -1 when there is no block, or `HEADER_BLOCKED` when
    /// its header can not be read without waiting and `canBlock` is false.
    fn readBlockHeader(&mut self, canBlock: bool) -> Result<i32, IOException> {
        loop {
            let available = if canBlock { 5 } else { self.availableRaw()? };
            if available == 0 {
                return Ok(HEADER_BLOCKED);
            }
            let code = self.peekRaw()?;
            if code == ObjectStreamConstants::TC_RESET {
                self.readRaw()?;
                self.resetFound = true;
                continue;
            }
            if code != ObjectStreamConstants::TC_BLOCKDATA && code != ObjectStreamConstants::TC_BLOCKDATALONG {
                if code >= 0 && !(ObjectStreamConstants::TC_BASE..=ObjectStreamConstants::TC_MAX).contains(&code) {
                    return Err(StreamCorruptedException::new(format!("invalid type code: {code:02X}")).into());
                }
                return Ok(-1);
            }
            let size = if code == ObjectStreamConstants::TC_BLOCKDATA {
                1
            } else {
                4
            };
            if available < 1 + size {
                return Ok(HEADER_BLOCKED);
            }
            self.readRaw()?;
            let mut length = 0;
            for _ in 0..size {
                let value = self.readRaw()?;
                if value < 0 {
                    return Err(StreamCorruptedException::new("unexpected EOF while reading block data header").into());
                }
                length = (length << 8) | value;
            }
            if length < 0 {
                return Err(
                    StreamCorruptedException::new(format!("illegal block data header length: {length}")).into(),
                );
            }
            return Ok(length);
        }
    }

    fn refill(&mut self) -> Result<(), IOException> {
        let result = self.readBlockPart();
        if result.is_err() {
            self.position = 0;
            self.end = -1;
            self.unread = 0;
        }
        result
    }

    /// Leaves at least one byte of a block in the buffer, or `end` in -1.
    fn readBlockPart(&mut self) -> Result<(), IOException> {
        loop {
            self.position = 0;
            if self.unread > 0 {
                let mut buffer = std::mem::take(&mut self.buffer);
                let result = self.readRaw_bytes(&mut buffer, 0, self.unread.min(MAX_BLOCK_SIZE as i32));
                self.buffer = buffer;
                let count = result?;
                if count < 0 {
                    return Err(StreamCorruptedException::new("unexpected EOF in middle of data block").into());
                }
                self.end = count;
                self.unread -= count;
            } else {
                let length = self.readBlockHeader(true)?;
                self.end = if length >= 0 { 0 } else { -1 };
                self.unread = length.max(0);
            }
            if self.position != self.end {
                return Ok(());
            }
        }
    }

    /// The next byte, that stays to be read, or -1.
    pub fn peek(&mut self) -> Result<i32, IOException> {
        if !self.blockDataMode {
            return self.peekRaw();
        }
        if self.position == self.end {
            self.refill()?;
        }
        Ok(if self.end >= 0 {
            i32::from(self.buffer[self.position as usize])
        } else {
            -1
        })
    }

    pub fn read(&mut self) -> Result<i32, IOException> {
        if !self.blockDataMode {
            return self.readRaw();
        }
        let value = self.peek()?;
        if value >= 0 {
            self.position += 1;
        }
        Ok(value)
    }

    pub fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        if length == 0 {
            return Ok(0);
        }
        if !self.blockDataMode {
            return self.readRaw_bytes(buffer, offset, length);
        }
        if self.peek()? < 0 {
            return Ok(-1);
        }
        let count = length.min(self.end - self.position);
        buffer[offset as usize..][..count as usize]
            .copy_from_slice(&self.buffer[self.position as usize..][..count as usize]);
        self.position += count;
        Ok(count)
    }

    pub fn available(&mut self) -> Result<i32, IOException> {
        if !self.blockDataMode {
            return self.availableRaw();
        }
        if self.position == self.end && self.unread == 0 {
            let mut length = self.readBlockHeader(false)?;
            while length == 0 {
                length = self.readBlockHeader(false)?;
            }
            if length == -1 {
                self.position = 0;
                self.end = -1;
            } else if length > 0 {
                self.position = 0;
                self.end = 0;
                self.unread = length;
            }
        }
        let waiting = if self.unread > 0 {
            self.availableRaw()?.min(self.unread)
        } else {
            0
        };
        Ok(if self.end >= 0 {
            self.end - self.position + waiting
        } else {
            0
        })
    }

    pub fn close(&mut self) -> Result<(), IOException> {
        if self.blockDataMode {
            self.position = 0;
            self.end = -1;
            self.unread = 0;
        }
        self.input.close()
    }
}

impl<I: InputStream> InputStream for _BlockDataInputStream<I> {
    _inputStreamMethods!(available);
}
