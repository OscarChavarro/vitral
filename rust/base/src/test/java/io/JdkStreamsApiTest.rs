use vitral_base::jackson::databind::{JsonNode, ObjectMapper, ObjectWriter};
use vitral_base::java::io::{
    ByteArrayInputStream, ByteArrayOutputStream, DataInput, DataInputStream, DataOutputStream, EOFException,
    IOException, NotSerializableException, ObjectInput, ObjectInputStream, ObjectOutput, ObjectOutputStream,
    OptionalDataException, PushbackInputStream, StreamCorruptedException, StringReader, UTFDataFormatException,
};
use vitral_base::java::lang::{
    ClassNotFoundException, IllegalArgumentException, Object, String, StringBuilder, ThrowableType,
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
    assert_eq!(1, newInput().read_bytes(&mut buffer, 1, 2).unwrap());
    assert_eq!(b"\0b\0", &buffer);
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
