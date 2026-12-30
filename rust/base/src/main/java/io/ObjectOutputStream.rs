use crate::java::io::{
    _BlockDataOutputStream, _ClassName, _ModifiedUtf8, _dataOutputMethods, _outputStreamMethods, DataOutput,
    DataOutputStream, IOException, NotSerializableException, ObjectOutput, ObjectStreamConstants, OutputStream,
};
use crate::java::lang::{AutoCloseable, String};

/// Emulation of `java.io.ObjectOutputStream`: writes primitive values and objects in the
/// binary protocol of Java, so that a Java program can read them.
///
/// As a program can not list the fields of a class, the objects are texts and nulls.
/// Another object is a value that the caller converts to a text or writes with the
/// methods of `DataOutput`. There are neither `defaultWriteObject` nor the methods that
/// follow the fields and classes of an object. A `String` is a value, without identity:
/// writing one twice writes its text twice, as two objects of Java that are equal, and
/// not a reference to the first.
pub struct ObjectOutputStream<O: OutputStream> {
    /// It owns the block stream to which it writes.
    dataOutput: DataOutputStream<_BlockDataOutputStream<O>>,
}

impl<O: OutputStream> ObjectOutputStream<O> {
    /// Writes the header of the stream, that `flush` gives to the other one.
    pub fn new(output: O) -> Result<ObjectOutputStream<O>, IOException> {
        let mut stream = ObjectOutputStream {
            dataOutput: DataOutputStream::new(_BlockDataOutputStream::new(output)),
        };
        stream.dataOutput.writeShort(ObjectStreamConstants::STREAM_MAGIC)?;
        stream.dataOutput.writeShort(ObjectStreamConstants::STREAM_VERSION)?;
        stream.blockOutput().setBlockDataMode(true)?;
        Ok(stream)
    }

    fn blockOutput(&mut self) -> &mut _BlockDataOutputStream<O> {
        self.dataOutput._getOutput_mut()
    }

    pub fn writeObject(&mut self, text: impl AsRef<[u8]>) -> Result<(), IOException> {
        let oldMode = self.blockOutput().setBlockDataMode(false)?;
        let length = _ModifiedUtf8::encodedLength(&text);
        if length <= 0xFFFF {
            self.dataOutput.writeByte(ObjectStreamConstants::TC_STRING)?;
            self.dataOutput.writeShort(length as i32)?;
        } else {
            self.dataOutput.writeByte(ObjectStreamConstants::TC_LONGSTRING)?;
            self.dataOutput.writeLong(length)?;
        }
        _ModifiedUtf8::encode(text, self.blockOutput())?;
        self.blockOutput().setBlockDataMode(oldMode)?;
        Ok(())
    }

    /// Writes a null. Gives `NotSerializableException` for an object.
    pub fn writeObject_Object(&mut self, object: Option<&dyn _ClassName>) -> Result<(), IOException> {
        if let Some(object) = object {
            return Err(NotSerializableException::new(object._className()).into());
        }
        let oldMode = self.blockOutput().setBlockDataMode(false)?;
        self.dataOutput.writeByte(ObjectStreamConstants::TC_NULL)?;
        self.blockOutput().setBlockDataMode(oldMode)?;
        Ok(())
    }

    /// Tells the reader to forget the objects read before.
    pub fn reset(&mut self) -> Result<(), IOException> {
        self.blockOutput().setBlockDataMode(false)?;
        self.dataOutput.writeByte(ObjectStreamConstants::TC_RESET)?;
        self.blockOutput().setBlockDataMode(true)?;
        Ok(())
    }

    pub fn write(&mut self, value: i32) -> Result<(), IOException> {
        self.blockOutput().write(value)
    }

    pub fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
        self.blockOutput().write_bytes(buffer, offset, length)
    }

    pub fn writeBoolean(&mut self, value: bool) -> Result<(), IOException> {
        self.dataOutput.writeBoolean(value)
    }

    /// Writes the 8 lowest bits of the value.
    pub fn writeByte(&mut self, value: i32) -> Result<(), IOException> {
        self.dataOutput.writeByte(value)
    }

    /// Writes the 16 lowest bits of the value.
    pub fn writeShort(&mut self, value: i32) -> Result<(), IOException> {
        self.dataOutput.writeShort(value)
    }

    /// Writes a UTF-16 unit, the 16 lowest bits of the value.
    pub fn writeChar(&mut self, value: i32) -> Result<(), IOException> {
        self.dataOutput.writeChar(value)
    }

    pub fn writeInt(&mut self, value: i32) -> Result<(), IOException> {
        self.dataOutput.writeInt(value)
    }

    pub fn writeLong(&mut self, value: i64) -> Result<(), IOException> {
        self.dataOutput.writeLong(value)
    }

    pub fn writeFloat(&mut self, value: f32) -> Result<(), IOException> {
        self.dataOutput.writeFloat(value)
    }

    pub fn writeDouble(&mut self, value: f64) -> Result<(), IOException> {
        self.dataOutput.writeDouble(value)
    }

    /// Writes the 8 lowest bits of each UTF-16 unit of the text.
    pub fn writeBytes(&mut self, text: impl AsRef<[u8]>) -> Result<(), IOException> {
        self.dataOutput.writeBytes(text)
    }

    /// Writes the UTF-16 units of the text.
    pub fn writeChars(&mut self, text: impl AsRef<[u8]>) -> Result<(), IOException> {
        self.dataOutput.writeChars(text)
    }

    /// Writes the length in bytes, in two, and the text in modified UTF-8. Gives
    /// `UTFDataFormatException` when it needs more than 65535 bytes.
    pub fn writeUTF(&mut self, text: impl AsRef<[u8]>) -> Result<(), IOException> {
        self.dataOutput.writeUTF(text)
    }

    /// Gives the kept bytes to the other stream, without flushing it.
    pub fn _drain(&mut self) -> Result<(), IOException> {
        self.blockOutput().drain()
    }

    pub fn flush(&mut self) -> Result<(), IOException> {
        self.blockOutput().flush()
    }

    /// Closes also the other stream.
    pub fn close(&mut self) -> Result<(), IOException> {
        self.blockOutput().close()
    }
}

impl<O: OutputStream> OutputStream for ObjectOutputStream<O> {
    _outputStreamMethods!();
}

impl<O: OutputStream> DataOutput for ObjectOutputStream<O> {
    _dataOutputMethods!();
}

impl<O: OutputStream> AutoCloseable for ObjectOutputStream<O> {
    fn close(&mut self) -> Result<(), IOException> {
        ObjectOutputStream::close(self)
    }
}

impl<O: OutputStream> ObjectOutput for ObjectOutputStream<O> {
    fn writeObject(&mut self, text: &String) -> Result<(), IOException> {
        ObjectOutputStream::writeObject(self, text)
    }

    fn writeObject_Object(&mut self, object: Option<&dyn _ClassName>) -> Result<(), IOException> {
        ObjectOutputStream::writeObject_Object(self, object)
    }

    fn flush(&mut self) -> Result<(), IOException> {
        ObjectOutputStream::flush(self)
    }
}
