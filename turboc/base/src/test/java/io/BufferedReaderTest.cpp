#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <string.h>

#include "java/io/BufferedReader.h"
#include "java/io/InputStream.h"
#include "java/io/InputStreamReader.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

// C++ port note: the cases of the cpp port about the readers; the ones about
// writers are not here.

/** Gives its text in chunks of a fixed size, as a socket may do. */
class ChunkedInputStream : public InputStream {
  private:
    String text;
    int position;
    int chunk;

  public:
    ChunkedInputStream(const String &text, int chunk)
        : text(text), position(0), chunk(chunk) {}

    int read()
    {
        return position < text.length() ?
            (int)(unsigned char)text.charAt(position++) : -1;
    }

    int read(unsigned char *buffer, int offset, int length)
    {
        if ( position >= text.length() ) {
            return -1;
        }
        int n = text.length() - position;
        if ( n > length ) n = length;
        if ( n > chunk ) n = chunk;
        memcpy(buffer + offset, text.c_str() + position, n);
        position += n;
        return n;
    }

    void close() {}
};

TEST(BufferedReaderTest, BufferedReaderReadsLinesOverChunks)
{
    // 1. Arrange
    ChunkedInputStream in("first line\r\nsecond\n\nlast\rafter", 3);
    InputStreamReader characters(in);
    BufferedReader reader(&characters);
    String lines[5];
    String line;
    BOOLEAN read[5];

    // Action
    for ( int i = 0; i < 5; i++ ) {
        read[i] = reader.readLine(lines[i]);
    }
    const BOOLEAN readAfterTheEnd = reader.readLine(line);

    // Assert
    ASSERT_TRUE(read[0]);
    EXPECT_STREQ("first line", lines[0].c_str());
    ASSERT_TRUE(read[1]);
    EXPECT_STREQ("second", lines[1].c_str());
    ASSERT_TRUE(read[2]);
    EXPECT_STREQ("", lines[2].c_str());
    ASSERT_TRUE(read[3]);
    EXPECT_STREQ("last", lines[3].c_str());
    ASSERT_TRUE(read[4]);
    EXPECT_STREQ("after", lines[4].c_str());
    EXPECT_FALSE(readAfterTheEnd);
}

TEST(BufferedReaderTest, BufferedReaderReadsCharacters)
{
    // 1. Arrange
    ChunkedInputStream in("one\r\ntwo\r\nthree", 4);
    InputStreamReader characters(in);
    BufferedReader reader(&characters);
    String firstLine;
    String secondLine;
    char text[8];
    int count = 0;
    int n;

    // Action
    const BOOLEAN firstRead = reader.readLine(firstLine);
    const int character = reader.read();
    const BOOLEAN secondRead = reader.readLine(secondLine);
    const int emptyRead = reader.read(text, 0, 0);
    while ( (n = reader.read(text, count, (int)sizeof(text) - count)) > 0 ) {
        count += n;
    }
    text[count] = '\0';
    const int atEnd = reader.read();

    // Assert
    ASSERT_TRUE(firstRead);
    EXPECT_EQ('t', character);
    ASSERT_TRUE(secondRead);
    EXPECT_STREQ("wo", secondLine.c_str());
    EXPECT_EQ(0, emptyRead);
    EXPECT_STREQ("three", text);
    EXPECT_EQ(-1, atEnd);
}

VITRAL_TEST_MAIN()
