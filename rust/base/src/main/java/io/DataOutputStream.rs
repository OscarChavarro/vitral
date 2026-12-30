use crate::java::io::{
    _ModifiedUtf8, _dataOutputMethods, _outputStreamMethods, DataOutput, IOException, OutputStream,
    UTFDataFormatException,
};
use crate::java::lang::{Double, Float};

/// Emulation of `java.io.DataOutputStream`: writes the primitive values of Java, big
/// endian, to another stream.
pub struct DataOutputStream<O: OutputStream> {
    output: O,
    written: i32,
    closed: bool,
}

impl<O: OutputStream> DataOutputStream<O> {
    pub fn new(output: O) -> DataOutputStream<O> {
        DataOutputStream {
            output,
            written: 0,
            closed: false,
        }
    }

    /// Internal to `ObjectOutputStream`: the other stream.
    pub fn _getOutput_mut(&mut self) -> &mut O {
        &mut self.output
    }

    fn count(&mut self, bytes: i32) {
        self.written = self.written.saturating_add(bytes);
    }

    /// Writes the lowest bytes of the value, the highest of them first.
    fn writeBytesOf(&mut self, bits: u64, size: i32) -> Result<(), IOException> {
        self.write_bytes(&bits.to_be_bytes(), 8 - size, size)
    }

    pub fn write(&mut self, value: i32) -> Result<(), IOException> {
        self.output.write(value)?;
        self.count(1);
        Ok(())
    }

    pub fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
        self.output.write_bytes(buffer, offset, length)?;
        self.count(length);
        Ok(())
    }

    /// Writes the 8 lowest bits of the value.
    pub fn writeByte(&mut self, value: i32) -> Result<(), IOException> {
        self.write(value & 0xFF)
    }

    pub fn writeBoolean(&mut self, value: bool) -> Result<(), IOException> {
        self.write(i32::from(value))
    }

    /// Writes the 16 lowest bits of the value.
    pub fn writeShort(&mut self, value: i32) -> Result<(), IOException> {
        self.writeBytesOf(value as u64, 2)
    }

    /// Writes a UTF-16 unit, the 16 lowest bits of the value.
    pub fn writeChar(&mut self, value: i32) -> Result<(), IOException> {
        self.writeBytesOf(value as u64, 2)
    }

    pub fn writeInt(&mut self, value: i32) -> Result<(), IOException> {
        self.writeBytesOf(value as u64, 4)
    }

    pub fn writeLong(&mut self, value: i64) -> Result<(), IOException> {
        self.writeBytesOf(value as u64, 8)
    }

    pub fn writeFloat(&mut self, value: f32) -> Result<(), IOException> {
        self.writeInt(Float::floatToIntBits(value))
    }

    pub fn writeDouble(&mut self, value: f64) -> Result<(), IOException> {
        self.writeLong(Double::doubleToLongBits(value))
    }

    /// Writes the 8 lowest bits of each UTF-16 unit of the text.
    pub fn writeBytes(&mut self, text: impl AsRef<[u8]>) -> Result<(), IOException> {
        let mut next = text.as_ref();
        while let Some(code) = _ModifiedUtf8::nextCode(&mut next) {
            if code >= 0x10000 {
                self.writeByte(((code - 0x10000) >> 10) as i32)?;
            }
            self.writeByte(code as i32)?;
        }
        Ok(())
    }

    /// Writes the UTF-16 units of the text.
    pub fn writeChars(&mut self, text: impl AsRef<[u8]>) -> Result<(), IOException> {
        let mut next = text.as_ref();
        while let Some(code) = _ModifiedUtf8::nextCode(&mut next) {
            if code >= 0x10000 {
                self.writeChar((0xD800 + ((code - 0x10000) >> 10)) as i32)?;
                self.writeChar((0xDC00 + ((code - 0x10000) & 0x3FF)) as i32)?;
            } else {
                self.writeChar(code as i32)?;
            }
        }
        Ok(())
    }

    /// Writes the length in bytes, in two, and the text in modified UTF-8. Gives
    /// `UTFDataFormatException` when it needs more than 65535 bytes.
    pub fn writeUTF(&mut self, text: impl AsRef<[u8]>) -> Result<(), IOException> {
        let length = _ModifiedUtf8::encodedLength(&text);
        if length > 65535 {
            return Err(UTFDataFormatException::new(format!("encoded string too long: {length} bytes")).into());
        }
        self.writeShort(length as i32)?;
        _ModifiedUtf8::encode(text, self)
    }

    pub fn flush(&mut self) -> Result<(), IOException> {
        self.output.flush()
    }

    /// Closes also the other stream.
    pub fn close(&mut self) -> Result<(), IOException> {
        if self.closed {
            return Ok(());
        }
        self.closed = true;
        // The first error is the one that counts
        let flushed = self.output.flush();
        let closed = self.output.close();
        flushed.and(closed)
    }

    /// The bytes written, at most `Integer.MAX_VALUE`.
    pub fn size(&self) -> i32 {
        self.written
    }
}

impl<O: OutputStream> OutputStream for DataOutputStream<O> {
    _outputStreamMethods!();
}

impl<O: OutputStream> DataOutput for DataOutputStream<O> {
    _dataOutputMethods!();
}
