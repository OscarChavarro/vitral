#include <string>

#include <gtest/gtest.h>

#include "java/io/ByteArrayOutputStream.h"
#include "java/io/IOException.h"
#include "java/io/PrintStream.h"
#include "java/lang/IndexOutOfBoundsException.h"

namespace {

/// Keeps the bytes and counts the calls to `flush`; may refuse everything
class RecordingStream : public java::OutputStream {
  public:
    std::string text;
    int flushes;
    bool isClosed;
    bool isBroken;

    RecordingStream() : flushes(0), isClosed(false), isBroken(false) {}

    void write(int value) override
    {
        check();
        text += static_cast<char>(value);
    }

    void write(const unsigned char *buffer, int offset, int length) override
    {
        check();
        text.append(reinterpret_cast<const char *>(buffer) + offset, static_cast<size_t>(length));
    }

    void flush() override
    {
        check();
        flushes++;
    }

    void close() override
    {
        check();
        isClosed = true;
    }

  private:
    void check() const
    {
        if ( isBroken ) {
            throw java::IOException("broken");
        }
    }
};

}

TEST(PrintStreamTest, everyMethodWritesToTheStream)
{
    // 1. Arrange
    RecordingStream stream;
    java::PrintStream output(&stream);
    const unsigned char bytes[] = {'x', 'y', 'z'};

    // Action
    output.write('a');
    output.write(bytes, 1, 2);
    output.printf("[%d %s]", 5, "five");
    output.append(java::String("bcd")).append(java::String("012345"), 2, 4).append('!');
    output.print("p");
    output.print("");
    output.println("q");
    output.println();

    // Assert
    EXPECT_EQ("ayz[5 five]bcd23!pq\n\n", stream.text);
    EXPECT_EQ(0, stream.flushes);
    EXPECT_FALSE(output.checkError());
    EXPECT_EQ(1, stream.flushes);
}

/// As documented by Java: with arrays of bytes, `println` and the new line character
TEST(PrintStreamTest, automaticFlush)
{
    // 1. Arrange
    RecordingStream stream;
    java::PrintStream output(&stream, true);
    const unsigned char bytes[] = {'x'};

    // Action
    output.write('a');
    const int afterCharacter = stream.flushes;
    output.write('\n');
    const int afterNewLine = stream.flushes;
    output.write(bytes, 0, 1);
    const int afterBytes = stream.flushes;
    output.println();
    const int afterEmptyLine = stream.flushes;
    output.println("text");
    const int afterLine = stream.flushes;

    // Assert
    EXPECT_EQ(0, afterCharacter);
    EXPECT_EQ(1, afterNewLine);
    EXPECT_EQ(2, afterBytes);
    EXPECT_EQ(3, afterEmptyLine);
    EXPECT_EQ(4, afterLine);
}

TEST(PrintStreamTest, errorsAreRememberedAndNotThrown)
{
    // 1. Arrange
    const unsigned char bytes[] = {'x'};

    for ( int operation = 0; operation < 8; operation++ ) {
        RecordingStream stream;
        java::PrintStream output(&stream);
        const bool errorBefore = output.checkError();
        stream.isBroken = true;

        // Action
        switch ( operation ) {
          case 0:
            output.write('a');
            break;
          case 1:
            output.write(bytes, 0, 1);
            break;
          case 2:
            output.printf("%d", 1);
            break;
          case 3:
            output.print("a");
            break;
          case 4:
            output.println("a");
            break;
          case 5:
            output.println();
            break;
          case 6:
            output.flush();
            break;
          default:
            output.close();
            break;
        }
        stream.isBroken = false;

        // Assert
        EXPECT_FALSE(errorBefore);
        EXPECT_TRUE(output.checkError()) << "operation " << operation;
    }
}

TEST(PrintStreamTest, closedStreamDoesNotWrite)
{
    // 1. Arrange
    RecordingStream stream;
    java::PrintStream output(&stream);
    const unsigned char bytes[] = {'x'};
    output.print("before");

    // Action
    output.close();
    output.write('a');
    output.write(bytes, 0, 1);
    output.printf("%d", 1);
    output.print("a");
    output.println("a");
    output.println();
    output.flush();
    output.close();

    // Assert
    EXPECT_TRUE(stream.isClosed);
    EXPECT_EQ("before", stream.text);
}

TEST(PrintStreamTest, longFormattedText)
{
    // 1. Arrange
    RecordingStream stream;
    java::PrintStream output(&stream);
    const std::string word(20000, 'w');

    // Action
    output.printf("<%s>", word.c_str());

    // Assert
    EXPECT_EQ("<" + word + ">", stream.text);
}

/// A text with a new line inside also flushes the stream
TEST(PrintStreamTest, given_theAutomaticFlush_when_printingTexts_then_theOnesWithANewLineFlush)
{
    // Arrange
    RecordingStream stream;
    java::PrintStream output(&stream, true);

    // Action
    output.print("a");
    const int afterText = stream.flushes;
    output.print("a\nb");
    const int afterLine = stream.flushes;
    output.append('\n');
    const int afterCharacter = stream.flushes;
    output.printf("%d", 1);
    const int afterFormat = stream.flushes;

    // Assert
    EXPECT_EQ(0, afterText);
    EXPECT_EQ(1, afterLine);
    EXPECT_EQ(2, afterCharacter);
    EXPECT_EQ(3, afterFormat);
}

/// Closing it twice is not an error
TEST(PrintStreamTest, given_aClosedStream_when_usingIt_then_checkErrorTellsIt)
{
    const unsigned char bytes[] = {'x'};
    for ( int operation = 0; operation < 7; operation++ ) {
        RecordingStream stream;
        java::PrintStream output(&stream);
        output.close();
        output.close();
        const bool errorBefore = output.checkError();

        switch ( operation ) {
          case 0:
            output.write('a');
            break;
          case 1:
            output.write(bytes, 0, 1);
            break;
          case 2:
            output.printf("%d", 1);
            break;
          case 3:
            output.print("a");
            break;
          case 4:
            output.println("a");
            break;
          case 5:
            output.println();
            break;
          default:
            output.flush();
            break;
        }

        EXPECT_FALSE(errorBefore);
        EXPECT_TRUE(output.checkError()) << "operation " << operation;
    }
}

TEST(PrintStreamTest, given_wrongRanges_when_appending_then_exception)
{
    RecordingStream stream;
    java::PrintStream output(&stream);
    EXPECT_THROW(output.append(java::String("ab"), -1, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(output.append(java::String("ab"), 2, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(output.append(java::String("ab"), 1, 3), java::IndexOutOfBoundsException);
    EXPECT_EQ("", stream.text);
}

TEST(PrintStreamTest, given_noFormat_when_printing_then_nothingIsWritten)
{
    RecordingStream stream;
    java::PrintStream output(&stream);
    const char *missing = nullptr;
    output.printf(missing);
    output.print(missing);
    EXPECT_EQ("", stream.text);
    EXPECT_FALSE(output.checkError());
}
