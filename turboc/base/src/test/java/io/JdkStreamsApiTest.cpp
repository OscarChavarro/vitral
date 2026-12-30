#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "jackson/databind/JsonNode.h"
#include "java/io/BufferedOutputStream.h"
#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/DataInputStream.h"
#include "java/io/DataOutputStream.h"
#include "java/io/EOFException.h"
#include "java/io/IOException.h"
#include "java/io/ObjectInputStream.h"
#include "java/io/ObjectOutputStream.h"
#include "java/io/PushbackInputStream.h"
#include "java/io/StreamTokenizer.h"
#include "java/io/StringReader.h"
#include "java/lang/IllegalArgumentException.h"

// The expected values are the ones that JDK 17 gives

TEST(DataStreamsTest, given_primitiveValues_when_writingAndReading_then_theyAreBigEndian)
{
    // Arrange
    ByteArrayOutputStream bytes;
    DataOutputStream output(&bytes);
    const unsigned char expected[] = {255, 255, 255, 254, 0, 0, 0, 0, 0, 0, 0, 3, 1, 44, 0x3f, 0xc0, 0, 0, 0x80, 1};

    // Action
    output.writeInt(-2);
    output.writeLong(3);
    output.writeBoolean(TRUE);
    output.writeByte(300);
    output.writeInt(0x3fc00000);
    output.write(0x80);
    output.write(1);

    // Assert
    ASSERT_EQ(20, bytes.size());
    for ( int i = 0; i < 20; i++ ) {
        EXPECT_EQ(expected[i], bytes.toByteArray()[i]);
    }
    ByteArrayInputStream source(expected, 20);
    DataInputStream input(&source);
    EXPECT_EQ(-2, input.readInt());
    EXPECT_EQ(VSDK_LL(3), input.readLong());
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
    ByteArrayInputStream source(bytes, 3);
    ByteArrayInputStream source2(bytes, 3);
    DataInputStream input(&source);
    DataInputStream input2(&source2);
    unsigned char buffer[4];

    // Action, Assert
    EXPECT_THROW(input.readInt(), EOFException);
    EXPECT_THROW(input2.readFully(buffer, 0, 4), EOFException);
}

TEST(PushbackInputStreamTest, given_bytesGivenBack_when_reading_then_theyComeFirst)
{
    // Arrange
    const unsigned char bytes[3] = {1, 2, 3};
    const unsigned char back[2] = {7, 8};
    ByteArrayInputStream source(bytes, 3);
    PushbackInputStream input(&source, 4);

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
    ByteArrayInputStream source(bytes, 2);
    PushbackInputStream input(&source);

    // Action, Assert
    EXPECT_THROW(PushbackInputStream none(&source, 0), IllegalArgumentException);
    input.unread(5);
    EXPECT_THROW(input.unread(6), IOException);
    input.close();
    input.close();
    EXPECT_THROW(input.read(), IOException);
    EXPECT_THROW(input.available(), IOException);
    EXPECT_THROW(input.unread(1), IOException);
}

TEST(StringReaderTest, given_aText_when_skippingAndMarking_then_asInJava)
{
    // Arrange
    StringReader reader("abcd");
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
    EXPECT_THROW(reader.mark(-1), IllegalArgumentException);
    reader.close();
    EXPECT_THROW(reader.read(), IOException);
}

TEST(ObjectStreamsTest, given_twoObjects_when_writingAndReading_then_theyAreTheSame)
{
    // Arrange
        ByteArrayOutputStream bytes;
    ObjectOutputStream output(&bytes);
    JsonNode object = JsonNode::newObject();
    object.put("name", JsonNode::newString("line\nbreak"));

    // Action
    output.writeObject(object);
    output.writeObject(JsonNode::newIntegralNumber(7));
    ByteArrayInputStream source(bytes.toByteArray(), bytes.size());
    ObjectInputStream input(&source);

    // Assert
    EXPECT_STREQ("line\nbreak", input.readObject().path("name").asText().c_str());
    EXPECT_EQ(7, input.readObject().asInt());
    EXPECT_THROW(input.readObject(), EOFException);
}

TEST(ObjectStreamsTest, given_aLineThatIsNotJson_when_reading_then_ioException)
{
    // Arrange
    ByteArrayInputStream source(((const unsigned char *)("{x\n")), 3);
    ObjectInputStream input(&source);

    // Action, Assert
    EXPECT_THROW(input.readObject(), IOException);
}

/// The end comes just after a character that was read in advance
TEST(StreamTokenizerTest, given_aSignAtTheEnd_when_askingForMore_then_itIsTheEnd)
{
    StringReader reader("-");
    StreamTokenizer tokenizer(reader);

    EXPECT_EQ('-', tokenizer.nextToken());
    EXPECT_EQ((int)StreamTokenizer::TT_EOF, tokenizer.nextToken());
    EXPECT_EQ((int)StreamTokenizer::TT_EOF, tokenizer.nextToken());
}

/// Counts what a stream over it asks for, and fails when it is told to.
class ClosingOutputStream : public OutputStream {
  public:
    int flushes;
    int closes;
    BOOLEAN isFailing;

    ClosingOutputStream() : flushes(0), closes(0), isFailing(FALSE) {}
    void write(int) {}
    void write(const unsigned char *, int, int) {}
    void
    flush()
    {
        flushes++;
        if ( isFailing ) {
            throw IOException("Flush error");
        }
    }
    void
    close()
    {
        closes++;
        if ( isFailing ) {
            throw IOException("Write error");
        }
    }
};

TEST(BufferedOutputStreamTest, given_aStream_when_closing_then_theInnerOneIsClosedOnce)
{
    ClosingOutputStream inner;
    BufferedOutputStream output(&inner);

    output.close();
    output.close();

    EXPECT_EQ(1, inner.flushes);
    EXPECT_EQ(1, inner.closes);
}

TEST(BufferedOutputStreamTest, given_anInnerStreamThatFails_when_closing_then_itsExceptionIsThrown)
{
    ClosingOutputStream inner;
    inner.isFailing = TRUE;
    BufferedOutputStream output(&inner);

    EXPECT_THROW(output.close(), IOException);
    output.close();
    EXPECT_EQ(1, inner.closes);
}

TEST(DataOutputStreamTest, given_aStream_when_closing_then_theInnerOneIsClosedOnce)
{
    ClosingOutputStream inner;
    DataOutputStream output(&inner);

    output.close();
    output.close();

    EXPECT_EQ(1, inner.flushes);
    EXPECT_EQ(1, inner.closes);
}

TEST(DataOutputStreamTest, given_anInnerStreamThatCanNotBeFlushed_when_closing_then_itIsClosed)
{
    ClosingOutputStream inner;
    inner.isFailing = TRUE;
    DataOutputStream output(&inner);

    EXPECT_THROW(output.close(), IOException);
    output.close();
    EXPECT_EQ(1, inner.closes);
}

VITRAL_TEST_MAIN()
