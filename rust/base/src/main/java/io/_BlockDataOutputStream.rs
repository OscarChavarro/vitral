use crate::java::io::{_outputStreamMethods, IOException, ObjectStreamConstants, OutputStream};

const MAX_BLOCK_SIZE: usize = 1024;

/// The output of an `ObjectOutputStream` (internal to it, as its private
/// `BlockDataOutputStream` of the JDK): in block data mode, the bytes go in blocks of at
/// most 1024, each one with a header.
pub struct _BlockDataOutputStream<O: OutputStream> {
    output: O,
    buffer: [u8; MAX_BLOCK_SIZE],
    position: usize,
    blockDataMode: bool,
}

impl<O: OutputStream> _BlockDataOutputStream<O> {
    pub fn new(output: O) -> _BlockDataOutputStream<O> {
        _BlockDataOutputStream {
            output,
            buffer: [0; MAX_BLOCK_SIZE],
            position: 0,
            blockDataMode: false,
        }
    }

    /// Gives the mode before the call.
    pub fn setBlockDataMode(&mut self, newMode: bool) -> Result<bool, IOException> {
        let oldMode = self.blockDataMode;
        if newMode != oldMode {
            self.drain()?;
            self.blockDataMode = newMode;
        }
        Ok(oldMode)
    }

    pub fn write(&mut self, value: i32) -> Result<(), IOException> {
        if self.position >= MAX_BLOCK_SIZE {
            self.drain()?;
        }
        self.buffer[self.position] = value as u8;
        self.position += 1;
        Ok(())
    }

    pub fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
        let mut rest = &buffer[offset as usize..][..length as usize];
        while !rest.is_empty() {
            if self.position >= MAX_BLOCK_SIZE {
                self.drain()?;
            }
            let size = rest.len().min(MAX_BLOCK_SIZE - self.position);
            self.buffer[self.position..][..size].copy_from_slice(&rest[..size]);
            self.position += size;
            rest = &rest[size..];
        }
        Ok(())
    }

    /// Gives the kept bytes to the other stream, without flushing it.
    pub fn drain(&mut self) -> Result<(), IOException> {
        if self.position == 0 {
            return Ok(());
        }
        let length = self.position as i32;
        if self.blockDataMode && length <= 0xFF {
            self.output.write(ObjectStreamConstants::TC_BLOCKDATA)?;
            self.output.write(length)?;
        } else if self.blockDataMode {
            self.output.write(ObjectStreamConstants::TC_BLOCKDATALONG)?;
            for shift in [24, 16, 8, 0] {
                self.output.write((length >> shift) & 0xFF)?;
            }
        }
        self.output.write_bytes(&self.buffer, 0, length)?;
        self.position = 0;
        Ok(())
    }

    pub fn flush(&mut self) -> Result<(), IOException> {
        self.drain()?;
        self.output.flush()
    }

    pub fn close(&mut self) -> Result<(), IOException> {
        self.flush()?;
        self.output.close()
    }
}

impl<O: OutputStream> OutputStream for _BlockDataOutputStream<O> {
    _outputStreamMethods!();
}
