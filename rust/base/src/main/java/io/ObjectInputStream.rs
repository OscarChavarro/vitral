use crate::java::io::{
    _BlockDataInputStream, _ModifiedUtf8, _dataInputMethods, _inputStreamMethods, DataInput, DataInputStream,
    EOFException, IOException, InputStream, ObjectInput, ObjectStreamConstants, OptionalDataException,
    StreamCorruptedException, WriteAbortedException,
};
use crate::java::lang::{AutoCloseable, ClassNotFoundException, Exception, String};
use crate::java::util::ArrayList;

/// Emulation of `java.io.ObjectInputStream`: reads the primitive values and objects
/// written by `ObjectOutputStream`, of this port or of Java.
///
/// As a program can not list the fields of a class, the objects are texts and nulls.
/// Another object is a value that the caller converts to a text or writes with the
/// methods of `DataInput`. There are neither `defaultReadObject` nor the methods that
/// follow the fields and classes of an object.
pub struct ObjectInputStream<I: InputStream> {
    /// It owns the block stream from which it reads.
    dataInput: DataInputStream<_BlockDataInputStream<I>>,
    /// The texts read, in order.
    handles: ArrayList<String>,
}

fn invalidHandle(handle: i32) -> Exception {
    StreamCorruptedException::new(format!("invalid handle value: {handle:08X}")).into()
}

fn invalidTypeCode(code: i32) -> Exception {
    StreamCorruptedException::new(format!("invalid type code: {code:02X}")).into()
}

impl<I: InputStream> ObjectInputStream<I> {
    /// Reads the header of the stream, waiting for it. Gives
    /// `StreamCorruptedException` when it is not the one of an object stream.
    pub fn new(input: I) -> Result<ObjectInputStream<I>, IOException> {
        let mut stream = ObjectInputStream {
            dataInput: DataInputStream::new(_BlockDataInputStream::new(input)),
            handles: ArrayList::new(),
        };
        let magic = stream.dataInput.readUnsignedShort()?;
        let version = stream.dataInput.readUnsignedShort()?;
        if magic != ObjectStreamConstants::STREAM_MAGIC || version != ObjectStreamConstants::STREAM_VERSION {
            return Err(
                StreamCorruptedException::new(format!("invalid stream header: {magic:04X}{version:04X}")).into(),
            );
        }
        stream.blockInput().setBlockDataMode(true);
        Ok(stream)
    }

    fn blockInput(&mut self) -> &mut _BlockDataInputStream<I> {
        self.dataInput._getInput_mut()
    }

    fn peekByte(&mut self) -> Result<i32, IOException> {
        let value = self.blockInput().peek()?;
        if value < 0 {
            return Err(EOFException::default().into());
        }
        Ok(value)
    }

    fn forgetOnReset(&mut self) {
        if self.blockInput().takeReset() {
            self.handles.clear();
        }
    }

    /// The text, or `None` when a null was written. Gives:
    /// - `EOFException` when there are no more objects.
    /// - `OptionalDataException` when there is a primitive value.
    /// - `ClassNotFoundException` when it is another object; the stream can not be
    ///   read after it.
    pub fn readObject(&mut self) -> Result<Option<String>, Exception> {
        let oldMode = self.blockInput().getBlockDataMode();
        let remaining = self.blockInput().currentBlockRemaining();
        if remaining > 0 {
            return Err(OptionalDataException::new_int(remaining).into());
        }
        self.blockInput().setBlockDataMode(false);
        let text = self.readContent(oldMode);
        self.blockInput().setBlockDataMode(oldMode);
        text
    }

    fn readContent(&mut self, oldMode: bool) -> Result<Option<String>, Exception> {
        // Found by a read of primitive values
        self.forgetOnReset();
        let mut code = self.peekByte()?;
        while code == ObjectStreamConstants::TC_RESET {
            self.blockInput().read()?;
            self.handles.clear();
            code = self.peekByte()?;
        }
        match code {
            ObjectStreamConstants::TC_NULL => {
                self.blockInput().read()?;
                Ok(None)
            }
            ObjectStreamConstants::TC_REFERENCE => {
                self.blockInput().read()?;
                let handle = self.dataInput.readInt()?;
                let index = i64::from(handle) - i64::from(ObjectStreamConstants::baseWireHandle);
                match self.handles.get(index) {
                    Ok(text) => Ok(Some(text.clone())),
                    Err(_) => Err(invalidHandle(handle)),
                }
            }
            ObjectStreamConstants::TC_STRING => {
                self.blockInput().read()?;
                let length = self.dataInput.readUnsignedShort()?;
                Ok(Some(self.readText(i64::from(length))?))
            }
            ObjectStreamConstants::TC_LONGSTRING => {
                self.blockInput().read()?;
                let length = self.dataInput.readLong()?;
                Ok(Some(self.readText(length)?))
            }
            ObjectStreamConstants::TC_BLOCKDATA | ObjectStreamConstants::TC_BLOCKDATALONG => {
                if oldMode {
                    self.blockInput().setBlockDataMode(true);
                    self.blockInput().peek()?;
                    let remaining = self.blockInput().currentBlockRemaining();
                    return Err(OptionalDataException::new_int(remaining).into());
                }
                Err(StreamCorruptedException::new("unexpected block data").into())
            }
            ObjectStreamConstants::TC_ENDBLOCKDATA => {
                if oldMode {
                    return Err(OptionalDataException::new_boolean(true).into());
                }
                Err(StreamCorruptedException::new("unexpected end of block data").into())
            }
            ObjectStreamConstants::TC_EXCEPTION => Err(WriteAbortedException::new("writing aborted").into()),
            ObjectStreamConstants::TC_CLASSDESC
            | ObjectStreamConstants::TC_OBJECT
            | ObjectStreamConstants::TC_ARRAY
            | ObjectStreamConstants::TC_CLASS
            | ObjectStreamConstants::TC_PROXYCLASSDESC
            | ObjectStreamConstants::TC_ENUM => Err(self.readClassFailure()?),
            _ => Err(invalidTypeCode(code)),
        }
    }

    /// The exception with the name of the class of the object, or the one of its first
    /// interface when it is a proxy. An object whose class is not after it is wrong, as
    /// there are no classes read before.
    fn readClassFailure(&mut self) -> Result<Exception, IOException> {
        let mut code = self.dataInput.readUnsignedByte()?;
        if code != ObjectStreamConstants::TC_CLASSDESC && code != ObjectStreamConstants::TC_PROXYCLASSDESC {
            code = self.dataInput.readUnsignedByte()?;
        }
        Ok(match code {
            ObjectStreamConstants::TC_CLASSDESC => ClassNotFoundException::new(self.dataInput.readUTF()?).into(),
            ObjectStreamConstants::TC_PROXYCLASSDESC => {
                self.dataInput.readInt()?;
                ClassNotFoundException::new(self.dataInput.readUTF()?).into()
            }
            ObjectStreamConstants::TC_REFERENCE => invalidHandle(self.dataInput.readInt()?),
            _ => invalidTypeCode(code),
        })
    }

    fn readText(&mut self, length: i64) -> Result<String, IOException> {
        let text = _ModifiedUtf8::read(self.blockInput(), length)?;
        self.handles.add(text.clone());
        Ok(text)
    }

    /// The byte, or -1 at the end of the primitive values.
    pub fn read(&mut self) -> Result<i32, IOException> {
        self.dataInput.read()
    }

    pub fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        let destination = &mut buffer[offset as usize..][..length as usize];
        self.dataInput.read_bytes(destination, 0, length)
    }

    /// Reads all the bytes, waiting for them. Gives `EOFException` when the stream
    /// ends before.
    pub fn readFully(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<(), IOException> {
        self.dataInput.readFully(buffer, offset, length)
    }

    /// The bytes skipped, fewer than `count` at the end of the stream.
    pub fn skipBytes(&mut self, count: i32) -> Result<i32, IOException> {
        self.dataInput.skipBytes(count)
    }

    pub fn readBoolean(&mut self) -> Result<bool, IOException> {
        self.dataInput.readBoolean()
    }

    pub fn readByte(&mut self) -> Result<i8, IOException> {
        self.dataInput.readByte()
    }

    /// The byte without sign, from 0 to 255.
    pub fn readUnsignedByte(&mut self) -> Result<i32, IOException> {
        self.dataInput.readUnsignedByte()
    }

    pub fn readShort(&mut self) -> Result<i16, IOException> {
        self.dataInput.readShort()
    }

    pub fn readUnsignedShort(&mut self) -> Result<i32, IOException> {
        self.dataInput.readUnsignedShort()
    }

    /// A UTF-16 unit.
    pub fn readChar(&mut self) -> Result<u16, IOException> {
        self.dataInput.readChar()
    }

    pub fn readInt(&mut self) -> Result<i32, IOException> {
        self.dataInput.readInt()
    }

    pub fn readLong(&mut self) -> Result<i64, IOException> {
        self.dataInput.readLong()
    }

    pub fn readFloat(&mut self) -> Result<f32, IOException> {
        self.dataInput.readFloat()
    }

    pub fn readDouble(&mut self) -> Result<f64, IOException> {
        self.dataInput.readDouble()
    }

    /// Reads the bytes up to a line end, each one as a character (ISO 8859-1). At the
    /// end of the stream the text is empty, where Java gives null.
    pub fn readLine(&mut self) -> Result<String, IOException> {
        self.dataInput.readLine()
    }

    /// Reads what `writeUTF` writes. Gives `UTFDataFormatException` when it is not
    /// modified UTF-8.
    pub fn readUTF(&mut self) -> Result<String, IOException> {
        let length = self.dataInput.readUnsignedShort()?;
        _ModifiedUtf8::read(&mut self.dataInput, i64::from(length))
    }

    pub fn skip(&mut self, count: i64) -> Result<i64, IOException> {
        self.dataInput.skip(count)
    }

    pub fn available(&mut self) -> Result<i32, IOException> {
        self.dataInput.available()
    }

    /// Closes also the other stream.
    pub fn close(&mut self) -> Result<(), IOException> {
        self.handles.clear();
        self.blockInput().close()
    }
}

impl<I: InputStream> InputStream for ObjectInputStream<I> {
    _inputStreamMethods!(skip, available);
}

impl<I: InputStream> DataInput for ObjectInputStream<I> {
    _dataInputMethods!();
}

impl<I: InputStream> AutoCloseable for ObjectInputStream<I> {
    fn close(&mut self) -> Result<(), IOException> {
        ObjectInputStream::close(self)
    }
}

impl<I: InputStream> ObjectInput for ObjectInputStream<I> {
    fn readObject(&mut self) -> Result<Option<String>, Exception> {
        ObjectInputStream::readObject(self)
    }

    fn read(&mut self) -> Result<i32, IOException> {
        ObjectInputStream::read(self)
    }

    fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        ObjectInputStream::read_bytes(self, buffer, offset, length)
    }

    fn skip(&mut self, count: i64) -> Result<i64, IOException> {
        ObjectInputStream::skip(self, count)
    }

    fn available(&mut self) -> Result<i32, IOException> {
        ObjectInputStream::available(self)
    }
}
