#include <string>

#include <gtest/gtest.h>

#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/EOFException.h"
#include "java/io/ObjectInputStream.h"
#include "java/io/ObjectOutputStream.h"
#include "java/io/OptionalDataException.h"
#include "java/io/StreamCorruptedException.h"
#include "java/io/UTFDataFormatException.h"
#include "java/io/WriteAbortedException.h"
#include "java/io/_BlockDataInputStream.h"
#include "java/lang/ClassNotFoundException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/IndexOutOfBoundsException.h"

// The bytes of the object streams, right and wrong. The expected values are
// the ones that JDK 17 gives.

namespace {

std::string
bytesOf(const std::string &hexadecimal)
{
    std::string bytes;
    for ( size_t i = 0; i < hexadecimal.size(); i += 2 ) {
        bytes += static_cast<char>(std::stoi(hexadecimal.substr(i, 2), nullptr, 16));
    }
    return bytes;
}

/// An object stream with these bytes after its header
class Source {
  private:
    std::string bytes;
    java::ByteArrayInputStream source;

  public:
    java::ObjectInputStream input;

    explicit Source(const std::string &hexadecimal) :
        bytes(bytesOf("aced0005" + hexadecimal)),
        source(reinterpret_cast<const unsigned char *>(bytes.data()), static_cast<int>(bytes.size())),
        input(&source)
    {
    }
};

/// @return the text that is read, or the exception
std::string
readObject(java::ObjectInputStream &input)
{
    try {
        const java::String *text = input.readObject();
        const std::string copy = text == nullptr ? "(null)" : text->c_str();
        delete text;
        return copy;
    }
    catch ( const java::OptionalDataException &e ) {
        return "optional " + std::to_string(e.getLength()) + (e.isEof() ? " end" : "");
    }
    catch ( const java::WriteAbortedException & ) {
        return "aborted";
    }
    catch ( const java::StreamCorruptedException &e ) {
        return std::string("corrupted ") + e.getMessage().c_str();
    }
    catch ( const java::UTFDataFormatException & ) {
        return "utf";
    }
    catch ( const java::EOFException & ) {
        return "eof";
    }
    catch ( const java::ClassNotFoundException &e ) {
        return std::string("class ") + e.getMessage().c_str();
    }
}

}

TEST(ObjectStreamsBytesTest, given_wrongObjects_when_reading_then_theExceptionsOfJava)
{
    const char *cases[][2] = {
        {"", "eof"},
        {"71007e0005", "corrupted invalid handle value: 007E0005"},
        {"71007dffff", "corrupted invalid handle value: 007DFFFF"},
        {"78", "optional 0 end"},
        {"00", "corrupted invalid type code: 00"},
        {"7f", "corrupted invalid type code: 7F"},
        {"77", "corrupted unexpected EOF while reading block data header"},
        {"7701", "corrupted unexpected EOF in middle of data block"},
        {"7702aa", "optional 2"},
        {"7a00000001", "corrupted unexpected EOF in middle of data block"},
        {"7a80000000", "corrupted illegal block data header length: -2147483648"},
        {"7a0000000455", "optional 4"},
        {"74", "eof"},
        {"740005", "eof"},
        {"75", "eof"},
        {"7e", "eof"},
        // The class of the object: its name, a proxy, one read before and none
        {"7374", "corrupted invalid type code: 74"},
        {"7578", "corrupted invalid type code: 78"},
        {"7371007e0000", "corrupted invalid handle value: 007E0000"},
        {"737d000000010003612e62787078", "class a.b"},
        {"73720003612e62000000000000000002000078", "class a.b"},
        // A text of `writeObject` that is longer than 65535 bytes says its length in 8
        {"7c0000000000000002616263", "ab"},
        {"7c000000000000000561", "eof"},
        {"7c8000000000000000", ""},
        {"79797400026162", "ab"}};

    for ( const auto &example : cases ) {
        Source source(example[0]);
        EXPECT_EQ(example[1], readObject(source.input)) << example[0];
    }
}

/// Java reads the exception that stopped the other program, and gives it as the cause
TEST(ObjectStreamsBytesTest, given_theExceptionOfTheWriter_when_reading_then_writeAborted)
{
    Source source("7b");
    EXPECT_EQ("aborted", readObject(source.input));
}

TEST(ObjectStreamsBytesTest, given_modifiedUtf8_when_readingATextObject_then_asInJava)
{
    const char *cases[][2] = {
        {"740003e282ac", "\xE2\x82\xAC"},
        {"74000361c380", "a\xC3\x80"},
        {"7400028061", "utf"},
        {"740001c3", "utf"},
        {"740002c341", "utf"},
        {"740003e241ac", "utf"},
        {"740003e28241", "utf"},
        {"740001f0", "utf"},
        // The stream ends inside of a character, or after a right one
        {"740002f0", "utf"},
        {"7400048061", "utf"},
        {"740004e282", "eof"},
        {"74000461e2", "eof"},
        {"74000461c3", "eof"},
        // Halves of a surrogate pair without the other one
        {"740003eda0bd", "\xED\xA0\xBD"},
        {"740006eda0bdeda0bd", "\xED\xA0\xBD\xED\xA0\xBD"},
        {"740006edb880edb880", "\xED\xB8\x80\xED\xB8\x80"},
        {"740004eda0bd61", "\xED\xA0\xBD" "a"},
        {"740006eda0bdedb880", "\xF0\x9F\x98\x80"}};

    for ( const auto &example : cases ) {
        Source source(example[0]);
        EXPECT_EQ(example[1], readObject(source.input)) << example[0];
    }
}

TEST(ObjectStreamsBytesTest, given_blocks_when_askingWhatIsAvailable_then_theBytesOfTheBlock)
{
    // Arrange: a reset, a block of two bytes, a null and nothing else
    Source blocks("79770201027003");
    Source emptyOnes("77007700770109");
    Source text("740001617701ff");
    Source cut("770501");

    // Action, Assert
    EXPECT_EQ(2, blocks.input.available());
    EXPECT_EQ(1, blocks.input.read());
    EXPECT_EQ(1, blocks.input.available());
    EXPECT_EQ(2, blocks.input.read());
    EXPECT_EQ(0, blocks.input.available());
    EXPECT_EQ(-1, blocks.input.read());

    EXPECT_EQ(1, emptyOnes.input.available());
    EXPECT_EQ(9, emptyOnes.input.read());
    EXPECT_EQ(0, emptyOnes.input.available());

    EXPECT_EQ(0, text.input.available());
    EXPECT_EQ("a", readObject(text.input));
    EXPECT_EQ(1, text.input.available());

    EXPECT_EQ(1, cut.input.available());
    EXPECT_EQ(1, cut.input.read());
    EXPECT_EQ(0, cut.input.available());
    EXPECT_THROW(cut.input.read(), java::StreamCorruptedException);
}

TEST(ObjectStreamsBytesTest, given_aHeaderThatDidNotArrive_when_askingWhatIsAvailable_then_nothing)
{
    for ( const char *bytes : {"", "77", "7a", "7a000000"} ) {
        Source source(bytes);
        EXPECT_EQ(0, source.input.available()) << bytes;
    }
    Source wrong("0001020304");
    EXPECT_THROW(wrong.input.available(), java::StreamCorruptedException);
}

TEST(ObjectStreamsBytesTest, given_blocks_when_skipping_then_theValuesEndAtTheObject)
{
    // Arrange
    Source source("7705010203040577010674000161");

    // Action, Assert
    EXPECT_EQ(2, source.input.skip(2));
    EXPECT_EQ(3, source.input.read());
    EXPECT_EQ("optional 2", readObject(source.input));
    EXPECT_EQ(3, source.input.skipBytes(9));
    EXPECT_EQ(-1, source.input.read());
    EXPECT_EQ("a", readObject(source.input));
}

TEST(ObjectStreamsBytesTest, given_aClosedStream_when_using_then_itsBlockAndHandlesAreForgotten)
{
    // Arrange
    Source block("77020102");
    Source reference("7400016171007e0000");
    EXPECT_EQ(1, block.input.read());
    EXPECT_EQ("a", readObject(reference.input));

    // Action
    block.input.close();
    reference.input.close();
    reference.input.dispose();

    // Assert
    EXPECT_EQ(0, block.input.available());
    EXPECT_EQ(-1, block.input.read());
    EXPECT_EQ("corrupted invalid handle value: 007E0000", readObject(reference.input));
}

TEST(ObjectStreamsBytesTest, given_everyPrimitive_when_writingAndReading_then_theBytesAreTheOnesOfJava)
{
    // Arrange
    java::ByteArrayOutputStream bytes;
    java::ObjectOutputStream output(&bytes);
    const unsigned char three[] = {1, 2, 3};
    const std::string expected = "77202c0203fffffe0078fffffffffffffffd3fc00000400400000000000061620063";
    unsigned char buffer[3] = {};

    // Action
    output.write(300);
    output.write(three, 1, 2);
    output.writeByte(-1);
    output.writeShort(-2);
    output.writeChar('x');
    output.writeLong(-3);
    output.writeFloat(1.5f);
    output.writeDouble(2.5);
    output.writeBytes("ab");
    output.writeChars("c");
    EXPECT_EQ(4, bytes.size());
    output.flush();

    // Assert
    EXPECT_EQ(bytesOf("aced0005" + expected),
        std::string(reinterpret_cast<const char *>(bytes.toByteArray()), static_cast<size_t>(bytes.size())));
    EXPECT_THROW(output.write(three, -1, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(output.write(three, 0, -1), java::IndexOutOfBoundsException);

    // Action, Assert
    Source source(expected);
    EXPECT_EQ(44, source.input.readByte());
    EXPECT_EQ(0, source.input.read(buffer, 0, 0));
    EXPECT_EQ(2, source.input.read(buffer, 1, 2));
    EXPECT_EQ(3, buffer[2]);
    EXPECT_EQ(255, source.input.readUnsignedByte());
    EXPECT_EQ(-2, source.input.readShort());
    EXPECT_EQ('x', source.input.readChar());
    EXPECT_EQ(-3, source.input.readLong());
    EXPECT_EQ(1.5f, source.input.readFloat());
    EXPECT_EQ(2.5, source.input.readDouble());
    source.input.readFully(buffer, 0, 2);
    EXPECT_EQ('b', buffer[1]);
    EXPECT_EQ('c', source.input.readUnsignedShort());
    EXPECT_THROW(source.input.read(buffer, -1, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(source.input.read(buffer, 0, -1), java::IndexOutOfBoundsException);
    EXPECT_THROW(source.input.readInt(), java::EOFException);
}

TEST(ObjectStreamsBytesTest, given_textsInABlock_when_reading_then_asInJava)
{
    // Arrange
    Source lines("7706610d0a620ac3");
    Source euro("77050003e282ac");
    Source wrong("77040002c341");
    Source cut("77040005e241");

    // Action, Assert
    EXPECT_STREQ("a", lines.input.readLine().c_str());
    EXPECT_STREQ("b", lines.input.readLine().c_str());
    EXPECT_STREQ("\xC3\x83", lines.input.readLine().c_str());
    EXPECT_STREQ("\xE2\x82\xAC", euro.input.readUTF().c_str());
    EXPECT_THROW(wrong.input.readUTF(), java::UTFDataFormatException);
    EXPECT_THROW(cut.input.readUTF(), java::IOException);
}

TEST(ObjectStreamsBytesTest, given_aBlockThatWasNotRead_when_leavingItsMode_then_exception)
{
    // Arrange
    const unsigned char bytes[] = {0x77, 2, 5, 6, 9};
    java::ByteArrayInputStream source(bytes, 5);
    java::_BlockDataInputStream input(&source);
    unsigned char buffer[4] = {};

    // Action, Assert
    EXPECT_FALSE(input.setBlockDataMode(true));
    EXPECT_EQ(5, input.peek());
    EXPECT_THROW(input.setBlockDataMode(false), java::IllegalStateException);
    EXPECT_EQ(2, input.read(buffer, 0, 4));
    EXPECT_TRUE(input.setBlockDataMode(false));

    // Action, Assert: out of the blocks, the byte that was seen stays to be read
    EXPECT_EQ(9, input.peek());
    EXPECT_EQ(1, input.available());
    EXPECT_EQ(1, input.read(buffer, 0, 4));
    EXPECT_EQ(9, buffer[0]);
    EXPECT_EQ(0, input.available());
    input.close();
    input.dispose();
    EXPECT_EQ(-1, input.read());
}

TEST(ObjectStreamsBytesTest, given_aResetBeforeABlock_when_readingTheBlock_then_theHandlesAreForgotten)
{
    Source source("740001617977010571007e0000");
    EXPECT_EQ("a", readObject(source.input));
    EXPECT_EQ(5, source.input.read());
    EXPECT_EQ("corrupted invalid handle value: 007E0000", readObject(source.input));
}

/// Java gives an `ObjectStreamClass`; C++ has no classes to describe
TEST(ObjectStreamsBytesTest, given_theDescriptionOfAClass_when_reading_then_thereIsNoClass)
{
    Source source("720003612e62000000000000000002000078");
    EXPECT_EQ("class a.b", readObject(source.input));
}

/// `drain` is for the classes that extend the stream
TEST(ObjectStreamsBytesTest, given_aClassThatExtendsTheOutput_when_draining_then_theStreamHasTheBytes)
{
    class Draining : public java::ObjectOutputStream {
      public:
        explicit Draining(java::OutputStream *outputRef) : java::ObjectOutputStream(outputRef) {}
        void writeAll() { drain(); }
    };
    java::ByteArrayOutputStream bytes;
    Draining output(&bytes);
    output.write(9);
    const int before = bytes.size();
    output.writeAll();
    EXPECT_EQ(4, before);
    EXPECT_EQ(7, bytes.size());
}
