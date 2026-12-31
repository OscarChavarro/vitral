use std::cell::Cell;
use std::rc::Rc;

use vitral_base::jackson::databind::{JsonNode, ObjectMapper, ObjectWriter};
use vitral_base::java::io::{
    _BlockDataInputStream, _BlockDataOutputStream, BufferedReader, ByteArrayInputStream, ByteArrayOutputStream,
    DataInput, DataInputStream, DataOutput, DataOutputStream, EOFException, IOException, InputStream,
    NotSerializableException, ObjectInput, ObjectInputStream, ObjectOutput, ObjectOutputStream, OptionalDataException,
    PushbackInputStream, Reader, StreamCorruptedException, StringReader, UTFDataFormatException, WriteAbortedException,
};
use vitral_base::java::lang::{
    AutoCloseable, ClassNotFoundException, IllegalArgumentException, Object, String, StringBuilder, ThrowableType,
};

// The expected values are the ones that JDK 17 gives

/// The class of the exception of a failed operation.
fn failsWith<T: ThrowableType>(result: Result<impl Sized, impl ThrowableType>) -> bool {
    result.err().is_some_and(|exception| exception.isInstanceOf::<T>())
}

#[test]
fn given_primitiveValues_when_writingAndReading_then_theyAreBigEndian() {
    // Arrange
    let mut bytes = ByteArrayOutputStream::new();
    let mut output = DataOutputStream::new(&mut bytes);
    let expected = [
        255, 255, 255, 254, 0, 0, 0, 0, 0, 0, 0, 3, 1, 44, 0x3f, 0xc0, 0, 0, 0x80, 1,
    ];

    // Act
    output.writeInt(-2).unwrap();
    output.writeLong(3).unwrap();
    output.writeBoolean(true).unwrap();
    output.writeByte(300).unwrap();
    output.writeInt(0x3fc00000).unwrap();
    output.write(0x80).unwrap();
    output.write(1).unwrap();

    // Assert
    assert_eq!(expected, bytes.toByteArray());
    let mut input = DataInputStream::new(ByteArrayInputStream::new(expected));
    assert_eq!(-2, input.readInt().unwrap());
    assert_eq!(3, input.readLong().unwrap());
    assert!(input.readBoolean().unwrap());
    assert_eq!(44, input.readByte().unwrap());
    assert_eq!(1.5, input.readFloat().unwrap());
    assert_eq!(-32767, input.readShort().unwrap());
    assert_eq!(-1, input.read().unwrap());
}

#[test]
fn given_aShortStream_when_readingAValue_then_eofException() {
    // Arrange
    let bytes = [1, 2, 3];
    let mut input = DataInputStream::new(ByteArrayInputStream::new(&bytes));
    let mut input2 = DataInputStream::new(ByteArrayInputStream::new(&bytes));
    let mut buffer = [0; 4];

    // Act / Assert
    assert!(failsWith::<EOFException>(input.readInt()));
    assert!(failsWith::<EOFException>(input2.readFully(&mut buffer, 0, 4)));
}

#[test]
fn given_bytesGivenBack_when_reading_then_theyComeFirst() {
    // Arrange
    let mut input = PushbackInputStream::new_int(ByteArrayInputStream::new([1, 2, 3]), 4).unwrap();

    // Act / Assert
    input.unread_bytes(&[7, 8], 0, 2).unwrap();
    assert_eq!(5, input.available().unwrap());
    assert_eq!(3, input.skip(3).unwrap());
    assert_eq!(2, input.read().unwrap());
    assert_eq!(0, input.skip(-1).unwrap());
    assert_eq!(1, input.skip(8).unwrap());
    assert_eq!(-1, input.read().unwrap());
    input.unread(9).unwrap();
    assert_eq!(9, input.read().unwrap());
    input.unread(8).unwrap();
    assert_eq!(1, input.skip(1).unwrap());
    assert_eq!(-1, input.read().unwrap());
}

#[test]
fn given_bytesGivenBack_when_readingABlock_then_theOthersFollow() {
    // Arrange
    let mut input = PushbackInputStream::new_int(ByteArrayInputStream::new([1, 2, 3]), 2).unwrap();
    let mut buffer = [0; 6];

    // Act / Assert
    input.unread_bytes(&[7, 8, 9], 1, 2).unwrap();
    assert_eq!(1, input.read_bytes(&mut buffer, 0, 1).unwrap());
    assert_eq!(4, input.read_bytes(&mut buffer, 1, 5).unwrap());
    assert_eq!([8, 9, 1, 2, 3, 0], buffer);
    assert_eq!(0, input.read_bytes(&mut buffer, 0, 0).unwrap());
    assert_eq!(-1, input.read_bytes(&mut buffer, 0, 1).unwrap());
}

#[test]
fn given_noRoomOrAClosedStream_when_using_then_exceptions() {
    // Arrange
    let bytes = [1, 2];
    let mut input = PushbackInputStream::new(ByteArrayInputStream::new(&bytes));

    // Act / Assert
    assert!(failsWith::<IllegalArgumentException>(PushbackInputStream::new_int(
        ByteArrayInputStream::new(&bytes),
        0
    )));
    input.unread(5).unwrap();
    assert!(failsWith::<IOException>(input.unread(6)));
    input.close().unwrap();
    input.close().unwrap();
    assert!(failsWith::<IOException>(input.read()));
    assert!(failsWith::<IOException>(input.available()));
    assert!(failsWith::<IOException>(input.unread(1)));
}

#[test]
fn given_aText_when_skippingAndMarking_then_asInJava() {
    // Arrange
    let mut reader = StringReader::new("abcd");
    let mut buffer = [0; 4];

    // Act / Assert
    assert_eq!(2, reader.skip(2).unwrap());
    assert_eq!(-2, reader.skip(-5).unwrap());
    reader.mark(0).unwrap();
    assert_eq!(i32::from(b'a'), reader.read().unwrap());
    assert_eq!(3, reader.read_chars(&mut buffer, 0, 4).unwrap());
    assert_eq!(b'd', buffer[2]);
    assert_eq!(0, reader.skip(-1).unwrap());
    assert_eq!(-1, reader.read().unwrap());
    reader.reset().unwrap();
    assert_eq!(i32::from(b'a'), reader.read().unwrap());
    assert!(failsWith::<IllegalArgumentException>(reader.mark(-1)));
    reader.close().unwrap();
    assert!(failsWith::<IOException>(reader.read()));
}

#[test]
fn given_everyPrimitive_when_writingAndReading_then_theBytesAreTheOnesOfJava() {
    // Arrange
    let mut bytes = ByteArrayOutputStream::new();
    let mut output = DataOutputStream::new(&mut bytes);
    let expected = [
        0xff, 0xfe, 0x20, 0xac, 0x3f, 0xc0, 0x00, 0x00, 0xbf, 0xb9, 0x99, 0x99, 0x99, 0x99, 0x99, 0x9a, 0x61, 0xac,
        0xd8, 0x3d, 0xde, 0x00, 0x00, 0x05, 0xe2, 0x82, 0xac, 0xc0, 0x80,
    ];

    // Act
    output.writeShort(-2).unwrap();
    output.writeChar(0x20AC).unwrap();
    output.writeFloat(1.5).unwrap();
    output.writeDouble(-0.1).unwrap();
    output.writeBytes("a\u{20AC}").unwrap();
    output.writeChars("\u{1F600}").unwrap();
    output.writeUTF(b"\xE2\x82\xAC\xC0\x80").unwrap();

    // Assert
    assert_eq!(29, output.size());
    assert_eq!(expected, bytes.toByteArray());
    let mut input = DataInputStream::new(ByteArrayInputStream::new(bytes.toByteArray()));
    assert_eq!(-2, input.readShort().unwrap());
    assert_eq!(0x20AC, input.readChar().unwrap());
    assert_eq!(1.5, input.readFloat().unwrap());
    assert_eq!(-0.1, input.readDouble().unwrap());
    assert_eq!(2, input.skipBytes(2).unwrap());
    assert_eq!(0xD83D, input.readUnsignedShort().unwrap());
    assert_eq!(0xDE00, input.readUnsignedShort().unwrap());
    assert_eq!(b"\xE2\x82\xAC\xC0\x80", input.readUTF().unwrap().c_str());
    assert_eq!(0, input.skipBytes(1).unwrap());
    assert!(failsWith::<EOFException>(input.readUTF()));
}

#[test]
fn given_aTextThatDoesNotFitInUtf_when_writing_then_nothingIsWritten() {
    // Arrange
    let mut bytes = ByteArrayOutputStream::new();
    let mut output = DataOutputStream::new(&mut bytes);

    // Act / Assert
    assert!(failsWith::<UTFDataFormatException>(output.writeUTF("a".repeat(65536))));
    assert_eq!(0, bytes.size());
}

#[test]
fn given_linesWithEachEnd_when_readingThem_then_asInJava() {
    // Arrange
    let mut input = DataInputStream::new(ByteArrayInputStream::new("one\r\ntwo\rthree\n\nlast"));

    // Act / Assert
    assert_eq!("one", input.readLine().unwrap());
    assert_eq!("two", input.readLine().unwrap());
    assert_eq!("three", input.readLine().unwrap());
    assert_eq!("", input.readLine().unwrap());
    assert_eq!("last", input.readLine().unwrap());
}

/// The byte that `readLine` read after a carriage return is not lost.
#[test]
fn given_aCarriageReturn_when_usingTheOtherMethods_then_theNextByteIsThere() {
    // Arrange
    let newInput = || {
        let mut input = DataInputStream::new(ByteArrayInputStream::new("a\rbcd"));
        assert_eq!("a", input.readLine().unwrap());
        input
    };
    let mut buffer = [0; 3];

    // Act / Assert
    assert_eq!(3, newInput().available().unwrap());
    assert_eq!(2, newInput().skip(2).unwrap());
    assert_eq!(2, newInput().read_bytes(&mut buffer, 1, 2).unwrap());
    assert_eq!(b"\0bc", &buffer);
    assert_eq!(1, newInput().read_bytes(&mut buffer, 2, 1).unwrap());
    assert_eq!(b"\0bb", &buffer);
    let mut last = DataInputStream::new(ByteArrayInputStream::new("a\rb"));
    last.readLine().unwrap();
    assert_eq!(1, last.read_bytes(&mut buffer, 0, 3).unwrap());
    assert_eq!(-1, last.read_bytes(&mut buffer, 0, 3).unwrap());
    newInput().readFully(&mut buffer, 0, 3).unwrap();
    assert_eq!(b"bcd", &buffer);
}

/// Reads a text.
fn textOf(input: &mut dyn ObjectInput) -> String {
    input.readObject().unwrap().unwrap_or(String::from("(null)"))
}

const TEXT: &[u8] = b"a\xC3\xB1\xF0\x9F\x98\x80\xC0\x80b";

/// `writeInt(7)`, a text, null, `writeBoolean(true)`, `writeUTF("x")`, `reset()` and a
/// text.
const STREAM_OF_JAVA: [u8; 39] = [
    0xac, 0xed, 0x00, 0x05, 0x77, 0x04, 0x00, 0x00, 0x00, 0x07, 0x74, 0x00, 0x0c, 0x61, 0xc3, 0xb1, 0xed, 0xa0, 0xbd,
    0xed, 0xb8, 0x80, 0xc0, 0x80, 0x62, 0x70, 0x77, 0x04, 0x01, 0x00, 0x01, 0x78, 0x79, 0x74, 0x00, 0x03, 0x65, 0x6e,
    0x64,
];

#[test]
fn given_primitivesAndTexts_when_writing_then_theBytesAreTheOnesOfJava() {
    // Arrange
    let mut bytes = ByteArrayOutputStream::new();
    let mut output = ObjectOutputStream::new(&mut bytes).unwrap();

    // Act
    output.writeInt(7).unwrap();
    output.writeObject(TEXT).unwrap();
    output.writeObject_Object(None).unwrap();
    output.writeBoolean(true).unwrap();
    output.writeUTF("x").unwrap();
    output.reset().unwrap();
    output.writeObject("end").unwrap();
    output.close().unwrap();

    // Assert
    assert_eq!(STREAM_OF_JAVA, bytes.toByteArray());
}

/// The same, with the interfaces.
#[test]
fn given_theInterfaces_when_writingAndReading_then_theyAreTheOnesOfTheClasses() {
    // Arrange
    fn write(output: &mut dyn ObjectOutput) -> Result<(), IOException> {
        output.writeInt(7)?;
        output.writeObject(&String::from(TEXT))?;
        output.writeObject_Object(None)?;
        output.writeBoolean(true)?;
        output.writeUTF(&String::from("x"))?;
        output.flush()
    }
    fn read(input: &mut dyn DataInput) -> i32 {
        input.readInt().unwrap()
    }
    let mut bytes = ByteArrayOutputStream::new();

    // Act
    write(&mut ObjectOutputStream::new(&mut bytes).unwrap()).unwrap();
    let mut input = ObjectInputStream::new(ByteArrayInputStream::new(bytes.toByteArray())).unwrap();

    // Assert
    assert_eq!(STREAM_OF_JAVA[..32], *bytes.toByteArray());
    assert_eq!(7, read(&mut input));
    assert_eq!(TEXT, textOf(&mut input).c_str());
}

#[test]
fn given_aStreamOfJava_when_reading_then_theValuesAreTheWrittenOnes() {
    // Arrange
    let mut input = ObjectInputStream::new(ByteArrayInputStream::new(STREAM_OF_JAVA)).unwrap();

    // Act / Assert
    let pending = input
        .readObject()
        .err()
        .unwrap()
        .cast::<OptionalDataException>()
        .unwrap();
    assert_eq!(4, pending.getLength());
    assert!(!pending.isEof());
    assert_eq!(4, input.available().unwrap());
    assert_eq!(7, input.readInt().unwrap());
    assert_eq!(-1, input.read().unwrap());
    assert_eq!(TEXT, textOf(&mut input).c_str());
    assert!(input.readObject().unwrap().is_none());
    assert!(input.readBoolean().unwrap());
    assert_eq!("x", input.readUTF().unwrap());
    assert_eq!("end", textOf(&mut input));
    assert!(failsWith::<EOFException>(input.readObject()));
}

#[test]
fn given_aTextWrittenTwiceByJava_when_reading_then_theReferenceGivesIt() {
    // Arrange: the same String twice, reset() and the String again
    let bytes = [
        0xac, 0xed, 0x00, 0x05, 0x74, 0x00, 0x02, 0x61, 0x62, 0x71, 0x00, 0x7e, 0x00, 0x00, 0x79, 0x74, 0x00, 0x02,
        0x61, 0x62,
    ];
    let mut input = ObjectInputStream::new(ByteArrayInputStream::new(bytes)).unwrap();

    // Act / Assert
    assert_eq!("ab", textOf(&mut input));
    assert_eq!("ab", textOf(&mut input));
    assert_eq!("ab", textOf(&mut input));
}

#[test]
fn given_anotherObject_when_writingOrReading_then_theExceptionsOfJava() {
    // Arrange: writeObject(Integer.valueOf(3))
    struct Other;
    impl Object for Other {}
    let bytes = [
        0xac, 0xed, 0x00, 0x05, 0x73, 0x72, 0x00, 0x11, 0x6a, 0x61, 0x76, 0x61, 0x2e, 0x6c, 0x61, 0x6e, 0x67, 0x2e,
        0x49, 0x6e, 0x74, 0x65, 0x67, 0x65, 0x72, 0x12, 0xe2, 0xa0, 0xa4, 0xf7, 0x81, 0x87, 0x38, 0x02, 0x00, 0x01,
        0x49, 0x00, 0x05, 0x76, 0x61, 0x6c, 0x75, 0x65, 0x78, 0x72, 0x00, 0x10, 0x6a, 0x61, 0x76, 0x61, 0x2e, 0x6c,
        0x61, 0x6e, 0x67, 0x2e, 0x4e, 0x75, 0x6d, 0x62, 0x65, 0x72, 0x86, 0xac, 0x95, 0x1d, 0x0b, 0x94, 0xe0, 0x8b,
        0x02, 0x00, 0x00, 0x78, 0x70, 0x00, 0x00, 0x00, 0x03,
    ];
    let mut input = ObjectInputStream::new(ByteArrayInputStream::new(&bytes)).unwrap();
    let wrong = ByteArrayInputStream::new_int_int(&bytes, 4, 4);
    let mut output = ObjectOutputStream::new(ByteArrayOutputStream::new()).unwrap();

    // Act / Assert
    let notWritten = output.writeObject_Object(Some(&Other)).err().unwrap();
    assert!(notWritten.isInstanceOf::<NotSerializableException>());
    assert!(notWritten.getMessage().endsWith("Other"));
    let notRead = ObjectInputStream::new(wrong).err().unwrap();
    assert!(notRead.isInstanceOf::<StreamCorruptedException>());
    assert_eq!("invalid stream header: 73720011", *notRead.getMessage());
    let unknown = input.readObject().err().unwrap();
    assert!(unknown.isInstanceOf::<ClassNotFoundException>());
    assert_eq!("java.lang.Integer", *unknown.getMessage());
}

#[test]
fn given_moreThanABlockAndALongText_when_writingAndReading_then_theyAreTheSame() {
    // Arrange
    let mut bytes = ByteArrayOutputStream::new();
    let mut output = ObjectOutputStream::new(&mut bytes).unwrap();
    let mut text = StringBuilder::new();
    for i in 0..70000 {
        text.append(b'a' + (i % 26) as u8);
    }

    // Act
    for i in 0..1000 {
        output.writeInt(i).unwrap();
    }
    output.writeObject(text.toString()).unwrap();
    output.flush().unwrap();

    // Assert
    let mut input = ObjectInputStream::new(ByteArrayInputStream::new(bytes.toByteArray())).unwrap();
    for i in 0..1000 {
        assert_eq!(i, input.readInt().unwrap());
    }
    assert_eq!(text.toString(), textOf(&mut input));
}

#[test]
fn given_aJsonNode_when_theCallerConvertsIt_then_itIsRead() {
    // Arrange
    let mut bytes = ByteArrayOutputStream::new();
    let mut output = ObjectOutputStream::new(&mut bytes).unwrap();
    let mut object = JsonNode::newObject();
    object.put("name", JsonNode::newString("line\nbreak"));

    // Act
    output
        .writeObject(ObjectWriter::new().writeValueAsString(&object))
        .unwrap();
    output.flush().unwrap();
    let mut input = ObjectInputStream::new(ByteArrayInputStream::new(bytes.toByteArray())).unwrap();
    let copy = ObjectMapper::new().readTree(textOf(&mut input));

    // Assert
    assert_eq!("line\nbreak", copy.path("name").asText());
}

/// An `ObjectInputStream` with the header and these bytes.
fn objectStreamOf(bytes: &[u8]) -> ObjectInputStream<ByteArrayInputStream<Vec<u8>>> {
    let content = [&[0xac, 0xed, 0x00, 0x05], bytes].concat();
    ObjectInputStream::new(ByteArrayInputStream::new(content)).unwrap()
}

/// The exception of a failed operation, as `toString` of Java.
fn problemOf<T>(result: Result<T, impl ThrowableType + std::fmt::Display>) -> std::string::String {
    result.err().map_or("none".to_string(), |problem| problem.to_string())
}

/// What `OptionalDataException` tells.
fn optionalDataOf(bytes: &[u8]) -> (i32, bool) {
    let problem = objectStreamOf(bytes).readObject().err().unwrap();
    let optional = problem.cast::<OptionalDataException>().unwrap();
    (optional.getLength(), optional.isEof())
}

#[test]
fn given_everyPrimitive_when_writingAndReadingAnObjectStream_then_theBytesAreTheOnesOfJava() {
    // Arrange
    let mut bytes = ByteArrayOutputStream::new();
    let mut output = ObjectOutputStream::new(&mut bytes).unwrap();
    let expected = [
        0xac, 0xed, 0x00, 0x05, 0x77, 0x22, 0x2c, 0x02, 0x03, 0xff, 0xff, 0xfe, 0x20, 0xac, 0xff, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xfd, 0x3f, 0xc0, 0x00, 0x00, 0xbf, 0xb9, 0x99, 0x99, 0x99, 0x99, 0x99, 0x9a, 0x61, 0xac,
        0x00, 0x62, 0x20, 0xac,
    ];

    // Act
    output.write(300).unwrap();
    output.write_bytes(&[1, 2, 3], 1, 2).unwrap();
    output.writeByte(-1).unwrap();
    output.writeShort(-2).unwrap();
    output.writeChar(0x20AC).unwrap();
    output.writeLong(-3).unwrap();
    output.writeFloat(1.5).unwrap();
    output.writeDouble(-0.1).unwrap();
    output.writeBytes("a\u{20AC}").unwrap();
    output.writeChars("b\u{20AC}").unwrap();
    output._drain().unwrap();
    AutoCloseable::close(&mut output).unwrap();

    // Assert
    assert_eq!(expected, bytes.toByteArray());
    let mut input = ObjectInputStream::new(ByteArrayInputStream::new(bytes.toByteArray())).unwrap();
    assert_eq!(44, input.readUnsignedByte().unwrap());
    assert_eq!(1, input.skip(1).unwrap());
    assert_eq!(3, input.readByte().unwrap());
    assert_eq!(-1, input.readByte().unwrap());
    assert_eq!(-2, input.readShort().unwrap());
    assert_eq!(0x20AC, input.readChar().unwrap());
    assert_eq!(-3, input.readLong().unwrap());
    assert_eq!(1.5, input.readFloat().unwrap());
    assert_eq!(-0.1, input.readDouble().unwrap());
    assert_eq!(2, input.skipBytes(2).unwrap());
    assert_eq!(0x62, input.readUnsignedShort().unwrap());
    assert_eq!(0x20AC, input.readUnsignedShort().unwrap());
    assert_eq!(-1, input.read().unwrap());
}

#[test]
fn given_severalBlocks_when_readingParts_then_theyGoOnUpToTheObject() {
    // Arrange
    let bytes = [0x77, 2, 1, 2, 0x77, 2, 3, 4, 0x70];
    let mut buffer = [0; 4];

    // Act / Assert
    let mut input = objectStreamOf(&bytes);
    input.readFully(&mut buffer, 1, 3).unwrap();
    assert_eq!([0, 1, 2, 3], buffer);
    assert_eq!(4, input.read().unwrap());
    assert_eq!(-1, input.read_bytes(&mut buffer, 0, 4).unwrap());
    assert_eq!(0, input.read_bytes(&mut buffer, 0, 0).unwrap());
    assert_eq!(0, input.skip(3).unwrap());
    assert_eq!(0, input.skipBytes(3).unwrap());
    assert!(input.readObject().unwrap().is_none());

    let mut input = objectStreamOf(&bytes);
    assert_eq!(2, input.read_bytes(&mut buffer, 0, 4).unwrap());
    assert_eq!([1, 2, 2, 3], buffer);

    let mut input = objectStreamOf(&bytes);
    assert_eq!(3, input.skip(3).unwrap());
    assert_eq!(4, input.read().unwrap());
    assert_eq!(4, objectStreamOf(&bytes).skipBytes(9).unwrap());

    let mut input = objectStreamOf(&[0x77, 5, 0x61, 0xe9, 13, 10, 0x62]);
    assert_eq!("a\u{e9}", input.readLine().unwrap());
    assert_eq!("b", input.readLine().unwrap());
}

#[test]
fn given_emptyAndCutBlocks_when_askingWhatIsAvailable_then_asInJava() {
    let mut empty = objectStreamOf(&[0x77, 0, 0x77, 0, 0x77, 2, 8, 9]);
    assert_eq!(2, empty.available().unwrap());
    assert_eq!(8, empty.read().unwrap());
    assert_eq!(1, empty.available().unwrap());
    assert_eq!(9, empty.read().unwrap());
    assert_eq!(0, empty.available().unwrap());
    assert_eq!(-1, empty.read().unwrap());

    let mut object = objectStreamOf(&[0x70]);
    assert_eq!(0, object.available().unwrap());
    assert_eq!(-1, object.read().unwrap());
    assert!(object.readObject().unwrap().is_none());

    assert_eq!(0, objectStreamOf(&[]).available().unwrap());
    // The header of the block, or its content, did not arrive whole
    assert_eq!(0, objectStreamOf(&[0x7a, 0, 0]).available().unwrap());
    assert_eq!(2, objectStreamOf(&[0x77, 9, 1, 2]).available().unwrap());
    assert_eq!(1, objectStreamOf(&[0x79, 0x77, 1, 5]).available().unwrap());
    assert_eq!(
        "java.io.StreamCorruptedException: invalid type code: 00",
        problemOf(objectStreamOf(&[0]).available())
    );
}

#[test]
fn given_aClosedObjectStream_when_reading_then_itHasNothing() {
    let mut input = objectStreamOf(&[0x77, 2, 1, 2]);
    assert_eq!(1, input.read().unwrap());

    AutoCloseable::close(&mut input).unwrap();

    assert_eq!(-1, input.read().unwrap());
    assert_eq!(0, input.available().unwrap());
}

#[test]
fn given_wrongBlocks_when_reading_then_streamCorruptedException() {
    let problems: [(&[u8], &str); 6] = [
        (&[0], "invalid type code: 00"),
        (&[0x7f], "invalid type code: 7F"),
        (&[0x77], "unexpected EOF while reading block data header"),
        (&[0x7a, 0, 0], "unexpected EOF while reading block data header"),
        (&[0x7a, 0xff, 0xff, 0xff, 0xff], "illegal block data header length: -1"),
        (&[0x77, 3], "unexpected EOF in middle of data block"),
    ];
    for (bytes, message) in problems {
        assert_eq!(
            format!("java.io.StreamCorruptedException: {message}"),
            problemOf(objectStreamOf(bytes).read())
        );
    }

    // After the error there is nothing more
    let mut input = objectStreamOf(&[0x77, 3, 9]);
    assert_eq!(9, input.read().unwrap());
    assert!(input.read().is_err());
    assert_eq!(-1, input.read().unwrap());
}

#[test]
fn given_primitiveValues_when_readingAnObject_then_optionalDataException() {
    assert_eq!((2, false), optionalDataOf(&[0x77, 2, 1, 2]));
    assert_eq!((258, false), optionalDataOf(&[0x7a, 0, 0, 1, 2, 5]));
    assert_eq!((0, false), optionalDataOf(&[0x77, 0, 0x74, 0, 1, 0x61]));
    // The end of the values of an object
    assert_eq!((0, true), optionalDataOf(&[0x78]));

    // The rest of a block
    let mut input = objectStreamOf(&[0x77, 3, 1, 2, 3, 0x70]);
    assert_eq!(1, input.read().unwrap());
    let problem = input.readObject().err().unwrap();
    assert_eq!(2, problem.cast::<OptionalDataException>().unwrap().getLength());
    assert_eq!(2, input.skip(5).unwrap());
    assert!(input.readObject().unwrap().is_none());
}

#[test]
fn given_wrongObjects_when_reading_then_theExceptionsOfJava() {
    let problems: [(&[u8], &str); 9] = [
        (&[0], "java.io.StreamCorruptedException: invalid type code: 00"),
        (&[0x7f], "java.io.StreamCorruptedException: invalid type code: 7F"),
        (
            &[0x71, 0, 0x7e, 0, 5],
            "java.io.StreamCorruptedException: invalid handle value: 007E0005",
        ),
        (
            &[0x71, 0, 0, 0, 5],
            "java.io.StreamCorruptedException: invalid handle value: 00000005",
        ),
        (
            &[0x75, 0x71, 0, 0x7e, 0, 3],
            "java.io.StreamCorruptedException: invalid handle value: 007E0003",
        ),
        (
            &[0x76, 0x74, 0, 1, 0x61],
            "java.io.StreamCorruptedException: invalid type code: 74",
        ),
        // A proxy with the interface "a.B"
        (
            &[0x73, 0x7d, 0, 0, 0, 1, 0, 3, 0x61, 0x2e, 0x42, 0x78, 0x70],
            "java.lang.ClassNotFoundException: a.B",
        ),
        (
            &[0x7a, 0, 0, 1, 2],
            "java.io.StreamCorruptedException: unexpected EOF in middle of data block",
        ),
        (&[], "java.io.EOFException"),
    ];
    for (bytes, problem) in problems {
        assert_eq!(problem, problemOf(objectStreamOf(bytes).readObject()));
    }
    // The description of the class "a.B", that Java gives as an object
    let description = [
        0x72, 0, 3, 0x61, 0x2e, 0x42, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0x78, 0x70,
    ];
    assert_eq!(
        "java.lang.ClassNotFoundException: a.B",
        problemOf(objectStreamOf(&description).readObject())
    );
    // What the writer could not write; Java also tells its exception
    let aborted = objectStreamOf(&[0x7b, 0x73]).readObject().err().unwrap();
    assert!(aborted.isInstanceOf::<WriteAbortedException>());
}

/// A reset forgets the texts, also when it is found by a read of primitive values.
#[test]
fn given_aReset_when_readingAReference_then_itsTextIsNotKnown() {
    let mut input = objectStreamOf(&[0x74, 0, 1, 0x61, 0x79, 0x77, 1, 5, 0x71, 0, 0x7e, 0, 0]);
    assert_eq!("a", textOf(&mut input));
    assert_eq!(5, input.read().unwrap());
    assert_eq!(
        "java.io.StreamCorruptedException: invalid handle value: 007E0000",
        problemOf(input.readObject())
    );
}

#[test]
fn given_theInterfaceObjectInput_when_using_then_itIsTheOneOfTheClass() {
    fn read(input: &mut dyn ObjectInput) {
        let mut buffer = [0; 5];
        assert_eq!(9, input.available().unwrap());
        assert_eq!(1, input.read().unwrap());
        assert_eq!(2, ObjectInput::read_bytes(input, &mut buffer, 1, 2).unwrap());
        assert_eq!([0, 2, 3, 0, 0], buffer);
        assert_eq!(2, ObjectInput::skip(input, 2).unwrap());
        assert_eq!(1, input.skipBytes(1).unwrap());
        input.readFully(&mut buffer, 2, 3).unwrap();
        assert_eq!([0, 2, 7, 8, 9], buffer);
    }
    read(&mut objectStreamOf(&[0x77, 9, 1, 2, 3, 4, 5, 6, 7, 8, 9]));
}

#[test]
fn given_theInterfaceDataOutput_when_writingBytes_then_itIsTheOneOfTheClass() {
    fn write(output: &mut dyn DataOutput) {
        output.write_bytes(&[1, 2, 3, 4], 1, 2).unwrap();
    }
    let mut bytes = ByteArrayOutputStream::default();
    write(&mut DataOutputStream::new(&mut bytes));
    assert_eq!([2, 3], bytes.toByteArray());
}

/// `writeUTF` of a text of these bytes.
fn withLength(bytes: &[u8], length: usize) -> Vec<u8> {
    [&[0, length as u8], bytes].concat()
}

const HALF: &[u8] = b"\xed\xa0\xbd";

#[test]
fn given_halvesOfASurrogatePair_when_reading_then_theyAreKept() {
    let texts: [(&[u8], &[u8]); 5] = [
        (b"\xed\xa0\xbdA", b"\xed\xa0\xbdA"),
        (HALF, HALF),
        (b"\xed\xa0\xbd\xed\xa0\xbd\xed\xb8\x80", b"\xed\xa0\xbd\xf0\x9f\x98\x80"),
        (b"\xed\xb8\x80", b"\xed\xb8\x80"),
        (b"\xc1\x81", b"A"),
    ];
    for (bytes, text) in texts {
        let mut input = DataInputStream::new(ByteArrayInputStream::new(withLength(bytes, bytes.len())));
        assert_eq!(text, input.readUTF().unwrap().c_str());
    }
}

#[test]
fn given_wrongModifiedUtf8_when_reading_then_theProblemOfJava() {
    // The problem when all the bytes are there, and the one of an `ObjectInputStream` whose
    // bytes end before
    let around = |position| format!("java.io.UTFDataFormatException: malformed input around byte {position}");
    let partial = "java.io.UTFDataFormatException: malformed input: partial character at end".to_string();
    let texts: [(&[u8], std::string::String, bool); 8] = [
        (b"\x80", around(0), true),
        (b"\xf0\x9f\x98\x80", around(0), true),
        (b"a\xff", around(1), true),
        (b"\xc3A", around(2), true),
        (b"\xe2AB", around(2), true),
        (b"\xe2\x82A", around(2), true),
        (b"\xc3", partial.clone(), false),
        (b"\xe2\x82", partial, false),
    ];
    for (bytes, problem, isWrongBeforeTheEnd) in texts {
        let whole = withLength(bytes, bytes.len());
        let short = withLength(bytes, bytes.len() + 3);
        let blockOf = |content: &[u8]| [&[0x77, content.len() as u8], content].concat();

        let mut data = DataInputStream::new(ByteArrayInputStream::new(&whole));
        assert_eq!(problem, problemOf(data.readUTF()));
        assert!(failsWith::<UTFDataFormatException>(
            objectStreamOf(&blockOf(&whole)).readUTF()
        ));

        let mut data = DataInputStream::new(ByteArrayInputStream::new(&short));
        assert!(failsWith::<EOFException>(data.readUTF()));
        let shortProblem = objectStreamOf(&blockOf(&short)).readUTF().err().unwrap();
        assert_eq!(
            isWrongBeforeTheEnd,
            shortProblem.isInstanceOf::<UTFDataFormatException>(),
            "{bytes:?}"
        );
        assert_eq!(!isWrongBeforeTheEnd, shortProblem.isInstanceOf::<EOFException>());
    }
}

#[test]
fn given_bytesThatAreNotAscii_when_readingALine_then_eachOneIsACharacter() {
    let mut input = DataInputStream::new(ByteArrayInputStream::new(b"a\xe9\x00\xff\nb"));

    assert_eq!(b"a\xc3\xa9\xc0\x80\xc3\xbf", input.readLine().unwrap().c_str());
}

#[test]
fn given_aCharacterOfFourBytes_when_writingBytes_then_theLowPartOfEachUnit() {
    let mut bytes = ByteArrayOutputStream::new();
    let mut output = DataOutputStream::new(&mut bytes);

    output.writeBytes("a\u{1F600}\u{20AC}").unwrap();
    output.writeChars("a\u{20AC}").unwrap();
    output.flush().unwrap();

    assert_eq!([97, 61, 0, 0xac, 0, 97, 0x20, 0xac], bytes.toByteArray());
}

/// A stream that tells if it was closed.
struct Watched {
    isClosed: Rc<Cell<bool>>,
}

impl InputStream for Watched {
    fn read(&mut self) -> Result<i32, IOException> {
        Ok(-1)
    }

    fn read_bytes(&mut self, _: &mut [u8], _: i32, _: i32) -> Result<i32, IOException> {
        Ok(-1)
    }

    fn close(&mut self) -> Result<(), IOException> {
        self.isClosed.set(true);
        Ok(())
    }
}

#[test]
fn given_aStreamOverAnotherOne_when_closing_then_bothAreClosed() {
    let isClosed = Rc::new(Cell::new(false));
    let watched = Watched {
        isClosed: Rc::clone(&isClosed),
    };
    let mut input: Box<dyn InputStream> = Box::new(DataInputStream::new(watched));

    // By default nothing can be read without waiting
    assert_eq!(0, input.available().unwrap());
    assert_eq!(0, input.skip(3).unwrap());
    assert!(!isClosed.get());
    input.close().unwrap();

    assert!(isClosed.get());
}

#[test]
fn given_noRoomOrTheEnd_when_readingAText_then_asInJava() {
    let mut reader = StringReader::new("a");
    let mut buffer = [0; 2];

    assert_eq!(0, reader.read_chars(&mut buffer, 0, 0).unwrap());
    assert_eq!(1, reader.read_chars(&mut buffer, 1, 1).unwrap());
    assert_eq!([0, b'a'], buffer);
    assert_eq!(0, reader.read_chars(&mut buffer, 0, 0).unwrap());
    assert_eq!(-1, reader.read_chars(&mut buffer, 0, 1).unwrap());
}

/// A reader with only what `Reader` asks for.
struct Letters {
    left: i32,
}

impl Reader for Letters {
    fn read_chars(&mut self, buffer: &mut [u8], offset: i32, _length: i32) -> Result<i32, IOException> {
        if self.left == 0 {
            return Ok(-1);
        }
        self.left -= 1;
        buffer[offset as usize] = b'z';
        Ok(1)
    }

    fn close(&mut self) -> Result<(), IOException> {
        self.left = 0;
        Ok(())
    }
}

#[test]
fn given_aReaderWithoutRead_when_reading_then_itIsOneOfItsCharacters() {
    let mut letters = Letters { left: 5 };

    assert_eq!(i32::from(b'z'), letters.read().unwrap());
    let mut buffered = BufferedReader::new(&mut letters);
    assert_eq!(i32::from(b'z'), buffered.read().unwrap());
    Reader::close(&mut buffered).unwrap();

    assert_eq!(-1, letters.read().unwrap());
}

/// Without blocks, all the bytes go as they are, also the one that was looked at before.
#[test]
fn given_aBlockStreamWithoutBlocks_when_using_then_everyByteGoes() {
    // Arrange
    let mut bytes = ByteArrayOutputStream::new();
    let mut output = _BlockDataOutputStream::new(&mut bytes);
    let mut buffer = [0; 4];

    // Act
    let oldMode = output.setBlockDataMode(false).unwrap();
    output.write_bytes(&[0x77, 1, 5], 0, 3).unwrap();
    output.flush().unwrap();
    let mut input = _BlockDataInputStream::new(ByteArrayInputStream::new(bytes.toByteArray()));

    // Assert
    assert!(!oldMode);
    assert_eq!(0x77, input.peek().unwrap());
    assert_eq!(3, input.available().unwrap());
    assert_eq!(1, input.read_bytes(&mut buffer, 0, 1).unwrap());
    assert_eq!(1, input.peek().unwrap());
    assert_eq!(2, input.read_bytes(&mut buffer, 1, 3).unwrap());
    assert_eq!([0x77, 1, 5, 0], buffer);
    assert_eq!(-1, input.peek().unwrap());
    assert_eq!(-1, input.read_bytes(&mut buffer, 0, 4).unwrap());
    input.close().unwrap();
}
