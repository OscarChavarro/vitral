#include <cstring>
#include <gtest/gtest.h>
#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "jackson/databind/ObjectWriter.h"
#include "java/io/BufferedOutputStream.h"
#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/DataInputStream.h"
#include "java/io/DataOutputStream.h"
#include "java/io/EOFException.h"
#include "java/io/IOException.h"
#include "java/io/NotSerializableException.h"
#include "java/io/ObjectInputStream.h"
#include "java/io/ObjectOutputStream.h"
#include "java/io/OptionalDataException.h"
#include "java/io/PushbackInputStream.h"
#include "java/io/StreamCorruptedException.h"
#include "java/io/StringReader.h"
#include "java/io/UTFDataFormatException.h"
#include "java/lang/ClassNotFoundException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/StringBuilder.h"
#include <string>
#include "java/io/BufferedInputStream.h"
#include "java/io/Reader.h"
#include "java/lang/IndexOutOfBoundsException.h"

// The expected values are the ones that JDK 17 gives

TEST(DataStreamsTest, given_primitiveValues_when_writingAndReading_then_theyAreBigEndian)
{
    // Arrange
    java::ByteArrayOutputStream bytes;
    java::DataOutputStream output(&bytes);
    const unsigned char expected[] = {255, 255, 255, 254, 0, 0, 0, 0, 0, 0, 0, 3, 1, 44, 0x3f, 0xc0, 0, 0, 0x80, 1};

    // Action
    output.writeInt(-2);
    output.writeLong(3);
    output.writeBoolean(true);
    output.writeByte(300);
    output.writeInt(0x3fc00000);
    output.write(0x80);
    output.write(1);

    // Assert
    ASSERT_EQ(20, bytes.size());
    for ( int i = 0; i < 20; i++ ) {
        EXPECT_EQ(expected[i], bytes.toByteArray()[i]) << i;
    }
    java::ByteArrayInputStream source(expected, 20);
    java::DataInputStream input(&source);
    EXPECT_EQ(-2, input.readInt());
    EXPECT_EQ(3LL, input.readLong());
    EXPECT_TRUE(input.readBoolean());
    EXPECT_EQ(44, input.readByte());
    EXPECT_EQ(1.5F, input.readFloat());
    EXPECT_EQ(-32767, input.readShort());
    EXPECT_EQ(-1, input.read());
}

TEST(DataStreamsTest, given_aShortStream_when_readingAValue_then_eofException)
{
    // Arrange
    const unsigned char bytes[3] = {1, 2, 3};
    java::ByteArrayInputStream source(bytes, 3);
    java::ByteArrayInputStream source2(bytes, 3);
    java::DataInputStream input(&source);
    java::DataInputStream input2(&source2);
    unsigned char buffer[4];

    // Action, Assert
    EXPECT_THROW(input.readInt(), java::EOFException);
    EXPECT_THROW(input2.readFully(buffer, 0, 4), java::EOFException);
}

TEST(PushbackInputStreamTest, given_bytesGivenBack_when_reading_then_theyComeFirst)
{
    // Arrange
    const unsigned char bytes[3] = {1, 2, 3};
    const unsigned char back[2] = {7, 8};
    java::ByteArrayInputStream source(bytes, 3);
    java::PushbackInputStream input(&source, 4);

    // Action, Assert
    input.unread(back, 0, 2);
    EXPECT_EQ(5, input.available());
    EXPECT_EQ(3, input.skip(3));
    EXPECT_EQ(2, input.read());
    EXPECT_EQ(0, input.skip(-1));
    EXPECT_EQ(1, input.skip(8));
    EXPECT_EQ(-1, input.read());
    input.unread(9);
    EXPECT_EQ(9, input.read());
}

TEST(PushbackInputStreamTest, given_noRoomOrAClosedStream_when_using_then_exceptions)
{
    // Arrange
    const unsigned char bytes[2] = {1, 2};
    java::ByteArrayInputStream source(bytes, 2);
    java::PushbackInputStream input(&source);

    // Action, Assert
    EXPECT_THROW(java::PushbackInputStream(&source, 0), java::IllegalArgumentException);
    input.unread(5);
    EXPECT_THROW(input.unread(6), java::IOException);
    input.close();
    input.close();
    EXPECT_THROW(input.read(), java::IOException);
    EXPECT_THROW(input.available(), java::IOException);
    EXPECT_THROW(input.unread(1), java::IOException);
}

TEST(StringReaderTest, given_aText_when_skippingAndMarking_then_asInJava)
{
    // Arrange
    java::StringReader reader("abcd");
    char buffer[4];

    // Action, Assert
    EXPECT_EQ(2, reader.skip(2));
    EXPECT_EQ(-2, reader.skip(-5));
    reader.mark(0);
    EXPECT_EQ('a', reader.read());
    EXPECT_EQ(3, reader.read(buffer, 0, 4));
    EXPECT_EQ('d', buffer[2]);
    EXPECT_EQ(0, reader.skip(-1));
    EXPECT_EQ(-1, reader.read());
    reader.reset();
    EXPECT_EQ('a', reader.read());
    EXPECT_THROW(reader.mark(-1), java::IllegalArgumentException);
    reader.close();
    EXPECT_THROW(reader.read(), java::IOException);
}

TEST(DataStreamsTest, given_everyPrimitive_when_writingAndReading_then_theBytesAreTheOnesOfJava)
{
    // Arrange
    java::ByteArrayOutputStream bytes;
    java::DataOutputStream output(&bytes);
    const unsigned char expected[] = {
        0xff, 0xfe, 0x20, 0xac, 0x3f, 0xc0, 0x00, 0x00, 0xbf, 0xb9, 0x99, 0x99, 0x99, 0x99, 0x99, 0x9a,
        0x61, 0xac, 0xd8, 0x3d, 0xde, 0x00, 0x00, 0x05, 0xe2, 0x82, 0xac, 0xc0, 0x80};

    // Action
    output.writeShort(-2);
    output.writeChar(0x20AC);
    output.writeFloat(1.5f);
    output.writeDouble(-0.1);
    output.writeBytes("a\xE2\x82\xAC");
    output.writeChars("\xF0\x9F\x98\x80");
    output.writeUTF("\xE2\x82\xAC\xC0\x80");
    java::ByteArrayInputStream source(bytes.toByteArray(), bytes.size());
    java::DataInputStream input(&source);

    // Assert
    EXPECT_EQ(29, output.size());
    ASSERT_EQ(static_cast<int>(sizeof(expected)), bytes.size());
    EXPECT_EQ(0, std::memcmp(expected, bytes.toByteArray(), sizeof(expected)));
    EXPECT_EQ(-2, input.readShort());
    EXPECT_EQ(0x20AC, input.readChar());
    EXPECT_EQ(1.5f, input.readFloat());
    EXPECT_EQ(-0.1, input.readDouble());
    EXPECT_EQ(2, input.skipBytes(2));
    EXPECT_EQ(0xD83D, input.readUnsignedShort());
    EXPECT_EQ(0xDE00, input.readUnsignedShort());
    EXPECT_STREQ("\xE2\x82\xAC\xC0\x80", input.readUTF().c_str());
    EXPECT_EQ(0, input.skipBytes(1));
    EXPECT_THROW(input.readUTF(), java::EOFException);
}

TEST(DataStreamsTest, given_aTextThatDoesNotFitInUtf_when_writing_then_nothingIsWritten)
{
    // Arrange
    java::ByteArrayOutputStream bytes;
    java::DataOutputStream output(&bytes);
    java::StringBuilder text;
    for ( int i = 0; i < 65536; i++ ) {
        text.append('a');
    }

    // Action, Assert
    EXPECT_THROW(output.writeUTF(text.toString()), java::UTFDataFormatException);
    EXPECT_EQ(0, bytes.size());
}

TEST(DataStreamsTest, given_linesWithEachEnd_when_readingThem_then_asInJava)
{
    // Arrange
    const char *text = "one\r\ntwo\rthree\n\nlast";
    java::ByteArrayInputStream source(reinterpret_cast<const unsigned char *>(text), 20);
    java::DataInputStream input(&source);

    // Action, Assert
    EXPECT_STREQ("one", input.readLine().c_str());
    EXPECT_STREQ("two", input.readLine().c_str());
    EXPECT_STREQ("three", input.readLine().c_str());
    EXPECT_STREQ("", input.readLine().c_str());
    EXPECT_STREQ("last", input.readLine().c_str());
}

namespace {

/** Reads a text and deletes it */
java::String
textOf(java::ObjectInput *input)
{
    java::String *text = input->readObject();
    const java::String copy = text == nullptr ? java::String("(null)") : *text;
    delete text;
    return copy;
}

} // namespace

TEST(ObjectStreamsTest, given_primitivesAndTexts_when_writing_then_theBytesAreTheOnesOfJava)
{
    // Arrange
    java::ByteArrayOutputStream bytes;
    java::ObjectOutputStream output(&bytes);
    const unsigned char expected[] = {
        0xac, 0xed, 0x00, 0x05, 0x77, 0x04, 0x00, 0x00, 0x00, 0x07, 0x74, 0x00, 0x0c, 0x61, 0xc3, 0xb1,
        0xed, 0xa0, 0xbd, 0xed, 0xb8, 0x80, 0xc0, 0x80, 0x62, 0x70, 0x77, 0x04, 0x01, 0x00, 0x01, 0x78,
        0x79, 0x74, 0x00, 0x03, 0x65, 0x6e, 0x64};

    // Action
    output.writeInt(7);
    output.writeObject("a\xC3\xB1\xF0\x9F\x98\x80\xC0\x80" "b");
    output.writeObject(nullptr);
    output.writeBoolean(true);
    output.writeUTF("x");
    output.reset();
    output.writeObject("end");
    output.close();

    // Assert
    ASSERT_EQ(static_cast<int>(sizeof(expected)), bytes.size());
    EXPECT_EQ(0, std::memcmp(expected, bytes.toByteArray(), sizeof(expected)));
}

TEST(ObjectStreamsTest, given_aStreamOfJava_when_reading_then_theValuesAreTheWrittenOnes)
{
    // Arrange: writeInt(7), a text, null, writeBoolean(true), writeUTF("x"), reset() and a text
    const unsigned char bytes[] = {
        0xac, 0xed, 0x00, 0x05, 0x77, 0x04, 0x00, 0x00, 0x00, 0x07, 0x74, 0x00, 0x0c, 0x61, 0xc3, 0xb1,
        0xed, 0xa0, 0xbd, 0xed, 0xb8, 0x80, 0xc0, 0x80, 0x62, 0x70, 0x77, 0x04, 0x01, 0x00, 0x01, 0x78,
        0x79, 0x74, 0x00, 0x03, 0x65, 0x6e, 0x64};
    java::ByteArrayInputStream source(bytes, sizeof(bytes));
    java::ObjectInputStream input(&source);

    // Action, Assert
    EXPECT_THROW(input.readObject(), java::OptionalDataException);
    EXPECT_EQ(4, input.available());
    EXPECT_EQ(7, input.readInt());
    EXPECT_EQ(-1, input.read());
    EXPECT_STREQ("a\xC3\xB1\xF0\x9F\x98\x80\xC0\x80" "b", textOf(&input).c_str());
    EXPECT_TRUE(input.readObject() == nullptr);
    EXPECT_TRUE(input.readBoolean());
    EXPECT_STREQ("x", input.readUTF().c_str());
    EXPECT_STREQ("end", textOf(&input).c_str());
    EXPECT_THROW(input.readObject(), java::EOFException);
}

TEST(ObjectStreamsTest, given_aTextWrittenTwiceByJava_when_reading_then_theReferenceGivesIt)
{
    // Arrange: the same String twice, reset() and the String again
    const unsigned char bytes[] = {
        0xac, 0xed, 0x00, 0x05, 0x74, 0x00, 0x02, 0x61, 0x62, 0x71, 0x00, 0x7e, 0x00, 0x00, 0x79, 0x74,
        0x00, 0x02, 0x61, 0x62};
    java::ByteArrayInputStream source(bytes, sizeof(bytes));
    java::ObjectInputStream input(&source);

    // Action, Assert
    EXPECT_STREQ("ab", textOf(&input).c_str());
    EXPECT_STREQ("ab", textOf(&input).c_str());
    EXPECT_STREQ("ab", textOf(&input).c_str());
}

TEST(ObjectStreamsTest, given_anotherObject_when_writingOrReading_then_theExceptionsOfJava)
{
    // Arrange: writeObject(Integer.valueOf(3))
    const unsigned char bytes[] = {
        0xac, 0xed, 0x00, 0x05, 0x73, 0x72, 0x00, 0x11, 0x6a, 0x61, 0x76, 0x61, 0x2e, 0x6c, 0x61, 0x6e,
        0x67, 0x2e, 0x49, 0x6e, 0x74, 0x65, 0x67, 0x65, 0x72, 0x12, 0xe2, 0xa0, 0xa4, 0xf7, 0x81, 0x87,
        0x38, 0x02, 0x00, 0x01, 0x49, 0x00, 0x05, 0x76, 0x61, 0x6c, 0x75, 0x65, 0x78, 0x72, 0x00, 0x10,
        0x6a, 0x61, 0x76, 0x61, 0x2e, 0x6c, 0x61, 0x6e, 0x67, 0x2e, 0x4e, 0x75, 0x6d, 0x62, 0x65, 0x72,
        0x86, 0xac, 0x95, 0x1d, 0x0b, 0x94, 0xe0, 0x8b, 0x02, 0x00, 0x00, 0x78, 0x70, 0x00, 0x00, 0x00,
        0x03};
    java::ByteArrayInputStream source(bytes, sizeof(bytes));
    java::ObjectInputStream input(&source);
    java::ByteArrayInputStream wrong(bytes + 4, 4);
    java::ByteArrayOutputStream target;
    java::ObjectOutputStream output(&target);
    java::Object object;

    // Action, Assert
    EXPECT_THROW(output.writeObject(&object), java::NotSerializableException);
    EXPECT_THROW(java::ObjectInputStream reader(&wrong), java::StreamCorruptedException);
    try {
        input.readObject();
        ADD_FAILURE() << "an object of a class was read";
    }
    catch ( const java::ClassNotFoundException &e ) {
        EXPECT_STREQ("java.lang.Integer", e.getMessage().c_str());
    }
}

TEST(ObjectStreamsTest, given_moreThanABlockAndALongText_when_writingAndReading_then_theyAreTheSame)
{
    // Arrange
    java::ByteArrayOutputStream bytes;
    java::ObjectOutputStream output(&bytes);
    java::StringBuilder text;
    for ( int i = 0; i < 70000; i++ ) {
        text.append(static_cast<char>('a' + i % 26));
    }

    // Action
    for ( int i = 0; i < 1000; i++ ) {
        output.writeInt(i);
    }
    output.writeObject(text.toString());
    output.flush();
    java::ByteArrayInputStream source(bytes.toByteArray(), bytes.size());
    java::ObjectInputStream input(&source);

    // Assert
    int wrong = 0;
    for ( int i = 0; i < 1000; i++ ) {
        wrong += input.readInt() == i ? 0 : 1;
    }
    EXPECT_EQ(0, wrong);
    EXPECT_STREQ(text.toString().c_str(), textOf(&input).c_str());
}

/**
The streams know nothing of JSON: who wants to keep a node converts it.
*/
TEST(ObjectStreamsTest, given_aJsonNode_when_theCallerConvertsIt_then_itIsRead)
{
    // Arrange
    using jackson::databind::JsonNode;
    java::ByteArrayOutputStream bytes;
    java::ObjectOutputStream output(&bytes);
    JsonNode object = JsonNode::newObject();
    object.put("name", JsonNode::newString("line\nbreak"));

    // Action
    output.writeObject(jackson::databind::ObjectWriter().writeValueAsString(object));
    output.flush();
    java::ByteArrayInputStream source(bytes.toByteArray(), bytes.size());
    java::ObjectInputStream input(&source);
    const JsonNode copy = jackson::databind::ObjectMapper().readTree(textOf(&input));

    // Assert
    EXPECT_STREQ("line\nbreak", copy.path("name").asText().c_str());
}

/// Counts what a stream over it asks for, and fails when it is told to.
class ClosingOutputStream : public java::OutputStream {
  public:
    int flushes;
    int closes;
    bool isFailing;

    ClosingOutputStream() : flushes(0), closes(0), isFailing(false) {}
    void write(int) override {}
    void write(const unsigned char *, int, int) override {}
    void
    flush() override
    {
        flushes++;
        if ( isFailing ) {
            throw java::IOException("Flush error");
        }
    }
    void
    close() override
    {
        closes++;
        if ( isFailing ) {
            throw java::IOException("Write error");
        }
    }
};

TEST(BufferedOutputStreamTest, given_aStream_when_closing_then_theInnerOneIsClosedOnce)
{
    ClosingOutputStream inner;
    java::BufferedOutputStream output(&inner);

    output.close();
    output.close();

    EXPECT_EQ(1, inner.flushes);
    EXPECT_EQ(1, inner.closes);
}

TEST(BufferedOutputStreamTest, given_anInnerStreamThatFails_when_closing_then_itsExceptionIsThrown)
{
    ClosingOutputStream inner;
    inner.isFailing = true;
    java::BufferedOutputStream output(&inner);

    EXPECT_THROW(output.close(), java::IOException);
    EXPECT_NO_THROW(output.close());
    EXPECT_EQ(1, inner.closes);
}

TEST(DataOutputStreamTest, given_aStream_when_closing_then_theInnerOneIsClosedOnce)
{
    ClosingOutputStream inner;
    java::DataOutputStream output(&inner);

    output.close();
    output.close();

    EXPECT_EQ(1, inner.flushes);
    EXPECT_EQ(1, inner.closes);
}

TEST(DataOutputStreamTest, given_anInnerStreamThatCanNotBeFlushed_when_closing_then_itIsClosed)
{
    ClosingOutputStream inner;
    inner.isFailing = true;
    java::DataOutputStream output(&inner);

    EXPECT_THROW(output.close(), java::IOException);
    output.close();
    EXPECT_EQ(1, inner.closes);
}

TEST(PushbackInputStreamTest, given_bytesGivenBack_when_readingBlocks_then_theyComeBeforeTheOthers)
{
    // Arrange
    const unsigned char bytes[] = {1, 2};
    const unsigned char back[] = {7, 8, 9};
    java::ByteArrayInputStream source(bytes, 2);
    java::PushbackInputStream input(&source, 4);
    unsigned char buffer[8] = {};
    input.unread(back, 0, 3);

    // Action, Assert
    EXPECT_EQ(2, input.read(buffer, 0, 2));
    EXPECT_EQ(7, buffer[0]);
    EXPECT_EQ(8, buffer[1]);
    EXPECT_EQ(3, input.read(buffer, 1, 5));
    EXPECT_EQ(9, buffer[1]);
    EXPECT_EQ(2, buffer[3]);
    EXPECT_EQ(0, input.read(buffer, 0, 0));
    EXPECT_EQ(-1, input.read(buffer, 0, 1));
    input.unread(5);
    EXPECT_EQ(1, input.read(buffer, 0, 4));
    EXPECT_EQ(5, buffer[0]);
    input.unread(back, 0, 3);
    EXPECT_EQ(2, input.skip(2));
    EXPECT_EQ(9, input.read());
    EXPECT_THROW(input.read(buffer, -1, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(input.read(buffer, 0, -1), java::IndexOutOfBoundsException);
    EXPECT_THROW(input.unread(back, -1, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(input.unread(back, 0, -1), java::IndexOutOfBoundsException);
    input.dispose();
    EXPECT_EQ(0, input.available());
}

TEST(StringReaderTest, given_blocksOfEachSize_when_reading_then_asInJava)
{
    // Arrange
    java::StringReader reader("abc");
    char buffer[4] = {};

    // Action, Assert
    EXPECT_EQ(0, reader.read(buffer, 0, 0));
    EXPECT_EQ(2, reader.read(buffer, 1, 2));
    EXPECT_EQ('a', buffer[1]);
    EXPECT_EQ('b', buffer[2]);
    EXPECT_EQ(1, reader.read(buffer, 0, 4));
    EXPECT_EQ(-1, reader.read(buffer, 0, 1));
    EXPECT_EQ(0, reader.read(buffer, 0, 0));
    EXPECT_THROW(reader.read(buffer, -1, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(reader.read(buffer, 0, -1), java::IndexOutOfBoundsException);
}

TEST(DataStreamsTest, given_bytesThatAreNotAscii_when_readingALine_then_eachOneIsACharacter)
{
    // Arrange
    const unsigned char bytes[] = {0x61, 0xE9, 0x00, 0x62, '\r', 0x63, '\r', '\n', '\r'};
    java::ByteArrayInputStream source(bytes, 9);
    java::DataInputStream input(&source);

    // Action, Assert: as in modified UTF-8, the character 0 has two bytes
    EXPECT_STREQ("a\xC3\xA9\xC0\x80" "b", input.readLine().c_str());
    EXPECT_STREQ("c", input.readLine().c_str());
    EXPECT_STREQ("", input.readLine().c_str());
    EXPECT_EQ(-1, input.read());
}

/// The byte after a "\r" is read in advance
TEST(DataStreamsTest, given_aLineEndedByAReturn_when_usingTheStream_then_noByteIsLost)
{
    // Arrange
    const unsigned char bytes[] = {'a', '\r', 'b', 'c', 'd', '\r', 'e', 'f', 'g', '\r', 'h'};
    java::ByteArrayInputStream source(bytes, 11);
    java::DataInputStream input(&source);
    unsigned char buffer[4] = {};

    // Action, Assert
    EXPECT_STREQ("a", input.readLine().c_str());
    EXPECT_EQ(2, input.read(buffer, 0, 2));
    EXPECT_EQ('b', buffer[0]);
    EXPECT_EQ('c', buffer[1]);
    EXPECT_STREQ("d", input.readLine().c_str());
    EXPECT_EQ(5, input.available());
    EXPECT_EQ(2, input.skip(2));
    EXPECT_EQ('g', input.read());
    EXPECT_STREQ("", input.readLine().c_str());
    EXPECT_EQ(1, input.read(buffer, 0, 4));
    EXPECT_EQ('h', buffer[0]);
    EXPECT_THROW(input.readFully(buffer, -1, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(input.readFully(buffer, 0, -1), java::IndexOutOfBoundsException);
}

/// @return the message of the exception of `readUTF`
static java::String
readUtfMessage(const std::string &bytes)
{
    java::ByteArrayInputStream source(reinterpret_cast<const unsigned char *>(bytes.data()),
        static_cast<int>(bytes.size()));
    java::DataInputStream input(&source);
    try {
        input.readUTF();
    }
    catch ( const java::UTFDataFormatException &problem ) {
        return problem.getMessage();
    }
    return "no exception";
}

TEST(DataStreamsTest, given_bytesThatAreNotUtf8_when_readingAText_then_theMessagesOfJava)
{
    EXPECT_STREQ("malformed input around byte 1", readUtfMessage(std::string("\0\2" "a\x80", 4)).c_str());
    EXPECT_STREQ("malformed input around byte 2", readUtfMessage(std::string("\0\2\xC3" "A", 4)).c_str());
    EXPECT_STREQ("malformed input around byte 2", readUtfMessage(std::string("\0\3\xE2" "A\x82", 5)).c_str());
    EXPECT_STREQ("malformed input around byte 2", readUtfMessage(std::string("\0\3\xE2\x82" "A", 5)).c_str());
    EXPECT_STREQ("malformed input: partial character at end",
        readUtfMessage(std::string("\0\2" "a\xC3", 4)).c_str());
}

TEST(DataStreamsTest, given_charactersOfFourBytes_when_writingThem_then_theirTwoHalves)
{
    // Arrange
    java::ByteArrayOutputStream bytes;
    java::DataOutputStream output(&bytes);
    const unsigned char expected[] = {0x61, 0x3d, 0x00, 0x62, 0xac, 0x00, 0xe9};

    // Action
    output.writeBytes("a\xF0\x9F\x98\x80" "b\xE2\x82\xAC");
    output.writeChars("\xC3\xA9");

    // Assert
    ASSERT_EQ(7, bytes.size());
    EXPECT_EQ(0, std::memcmp(expected, bytes.toByteArray(), 7));
}

namespace {

/// Tells who closed it
class ClosingInputStream : public java::InputStream {
  public:
    int closes = 0;
    int read() override { return closes == 0 ? 5 : -1; }
    int read(unsigned char *buffer, int offset, int length) override
    {
        for ( int i = 0; i < length; i++ ) {
            buffer[offset + i] = 6;
        }
        return length;
    }
    void close() override { closes++; }
};

/// A reader that only defines what a reader has to
class LettersReader : public java::Reader {
  private:
    int next = 0;

  public:
    int read(char *buffer, int offset, int length) override
    {
        if ( next == 2 ) {
            return -1;
        }
        EXPECT_EQ(1, length);
        buffer[offset] = next++ == 0 ? 'a' : static_cast<char>(0xE9);
        return 1;
    }
    using java::Reader::read;
    void close() override { next = 2; }
};

}

TEST(DataStreamsTest, given_aStream_when_closingAndFlushing_then_theInnerOneToo)
{
    // Arrange
    ClosingInputStream source;
    ClosingOutputStream target;
    java::DataInputStream input(&source);
    java::DataOutputStream output(&target);

    // Action
    input.dispose();
    const int afterDispose = source.closes;
    input.close();
    output.flush();

    // Assert
    EXPECT_EQ(0, afterDispose);
    EXPECT_EQ(1, source.closes);
    EXPECT_EQ(1, target.flushes);
    EXPECT_EQ(0, target.closes);
}

TEST(BufferedInputStreamTest, given_aStream_when_readingAndClosing_then_itUsesTheInnerOne)
{
    // Arrange
    ClosingInputStream source;
    java::BufferedInputStream input(&source);
    unsigned char buffer[3] = {};

    // Action, Assert
    EXPECT_EQ(5, input.read());
    EXPECT_EQ(2, input.read(buffer, 1, 2));
    EXPECT_EQ(0, buffer[0]);
    EXPECT_EQ(6, buffer[2]);
    input.close();
    input.close();
    EXPECT_EQ(1, source.closes);
}

TEST(BufferedOutputStreamTest, given_aStream_when_disposing_then_theInnerOneIsNotUsedMore)
{
    java::ByteArrayOutputStream bytes;
    java::BufferedOutputStream output(&bytes);
    output.write(1);

    output.dispose();
    output.dispose();
    output.write(2);

    EXPECT_EQ(1, bytes.size());
}

/// The method that gives a character has a definition for every reader
TEST(ReaderTest, given_aReaderOfBlocks_when_readingACharacter_then_oneOfABlock)
{
    LettersReader reader;
    EXPECT_EQ('a', reader.read());
    EXPECT_EQ(0xE9, reader.read());
    EXPECT_EQ(-1, reader.read());
}
