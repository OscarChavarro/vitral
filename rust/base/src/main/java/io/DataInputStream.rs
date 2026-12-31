use crate::java::io::{
    _ModifiedUtf8, _dataInputMethods, _inputStreamMethods, ByteArrayOutputStream, DataInput, EOFException, IOException,
    InputStream,
};
use crate::java::lang::{Double, Float, String, StringBuilder};

/// Emulation of `java.io.DataInputStream`: reads the primitive values of Java, big
/// endian, from another stream.
pub struct DataInputStream<I: InputStream> {
    input: I,
    /// Byte read after a carriage return that was not a line feed, or -1.
    peeked: i32,
}

impl<I: InputStream> DataInputStream<I> {
    pub fn new(input: I) -> DataInputStream<I> {
        DataInputStream { input, peeked: -1 }
    }

    /// Internal to `ObjectInputStream`: the other stream.
    pub fn _getInput_mut(&mut self) -> &mut I {
        &mut self.input
    }

    pub fn read(&mut self) -> Result<i32, IOException> {
        if self.peeked >= 0 {
            let value = self.peeked;
            self.peeked = -1;
            return Ok(value);
        }
        self.input.read()
    }

    pub fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        if self.peeked >= 0 && length > 0 {
            buffer[offset as usize] = self.read()? as u8;
            let count = if length > 1 {
                self.input.read_bytes(buffer, offset + 1, length - 1)?
            } else {
                0
            };
            return Ok(count.max(0) + 1);
        }
        self.input.read_bytes(buffer, offset, length)
    }

    /// The byte without sign, from 0 to 255.
    pub fn readUnsignedByte(&mut self) -> Result<i32, IOException> {
        let value = self.read()?;
        if value < 0 {
            return Err(EOFException::default().into());
        }
        Ok(value)
    }

    pub fn readByte(&mut self) -> Result<i8, IOException> {
        Ok(self.readUnsignedByte()? as i8)
    }

    pub fn readBoolean(&mut self) -> Result<bool, IOException> {
        Ok(self.readUnsignedByte()? != 0)
    }

    pub fn readUnsignedShort(&mut self) -> Result<i32, IOException> {
        let high = self.readUnsignedByte()?;
        let low = self.readUnsignedByte()?;
        Ok((high << 8) | low)
    }

    pub fn readShort(&mut self) -> Result<i16, IOException> {
        Ok(self.readUnsignedShort()? as i16)
    }

    /// A UTF-16 unit.
    pub fn readChar(&mut self) -> Result<u16, IOException> {
        Ok(self.readUnsignedShort()? as u16)
    }

    pub fn readInt(&mut self) -> Result<i32, IOException> {
        let mut value = 0;
        for _ in 0..4 {
            value = (value << 8) | self.readUnsignedByte()?;
        }
        Ok(value)
    }

    pub fn readLong(&mut self) -> Result<i64, IOException> {
        let mut value = 0;
        for _ in 0..8 {
            value = (value << 8) | i64::from(self.readUnsignedByte()?);
        }
        Ok(value)
    }

    pub fn readFloat(&mut self) -> Result<f32, IOException> {
        Ok(Float::intBitsToFloat(self.readInt()?))
    }

    pub fn readDouble(&mut self) -> Result<f64, IOException> {
        Ok(Double::longBitsToDouble(self.readLong()?))
    }

    /// Reads the bytes up to a line end, each one as a character (ISO 8859-1). At the
    /// end of the stream the text is empty, where Java gives null.
    pub fn readLine(&mut self) -> Result<String, IOException> {
        let mut line = StringBuilder::new();
        let mut value = self.read()?;
        while value >= 0 && value != i32::from(b'\n') && value != i32::from(b'\r') {
            if value >= 0x80 || value == 0 {
                line.append((0xC0 | (value >> 6)) as u8);
                line.append((0x80 | (value & 0x3F)) as u8);
            } else {
                line.append(value as u8);
            }
            value = self.read()?;
        }
        if value == i32::from(b'\r') {
            let next = self.read()?;
            if next != i32::from(b'\n') {
                self.peeked = next;
            }
        }
        Ok(line.toString())
    }

    /// Reads what `writeUTF` writes. Gives `UTFDataFormatException` when it is not
    /// modified UTF-8.
    pub fn readUTF(&mut self) -> Result<String, IOException> {
        let length = self.readUnsignedShort()?;
        let mut bytes = ByteArrayOutputStream::new();
        let mut part = [0; 256];
        while bytes.size() < length {
            let size = (length - bytes.size()).min(part.len() as i32);
            self.readFully(&mut part, 0, size)?;
            bytes.write_bytes(&part, 0, size);
        }
        Ok(_ModifiedUtf8::decode(bytes.toByteArray())?)
    }

    /// Reads all the bytes, waiting for them. Gives `EOFException` when the stream
    /// ends before.
    pub fn readFully(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<(), IOException> {
        let destination = &mut buffer[offset as usize..][..length as usize];
        let mut count = 0;
        while count < length {
            let part = self.read_bytes(destination, count, length - count)?;
            if part < 0 {
                return Err(EOFException::default().into());
            }
            count += part;
        }
        Ok(())
    }

    /// The bytes skipped, fewer than `count` at the end of the stream.
    pub fn skipBytes(&mut self, count: i32) -> Result<i32, IOException> {
        let mut total = 0;
        while total < count {
            let part = self.skip(i64::from(count - total))? as i32;
            if part <= 0 {
                break;
            }
            total += part;
        }
        Ok(total)
    }

    pub fn skip(&mut self, count: i64) -> Result<i64, IOException> {
        if self.peeked >= 0 && count > 0 {
            self.peeked = -1;
            return Ok(1 + self.input.skip(count - 1)?);
        }
        self.input.skip(count)
    }

    pub fn available(&mut self) -> Result<i32, IOException> {
        Ok(self.input.available()? + i32::from(self.peeked >= 0))
    }

    /// Closes also the other stream.
    pub fn close(&mut self) -> Result<(), IOException> {
        self.input.close()
    }
}

impl<I: InputStream> InputStream for DataInputStream<I> {
    _inputStreamMethods!(skip, available);
}

impl<I: InputStream> DataInput for DataInputStream<I> {
    _dataInputMethods!();
}
