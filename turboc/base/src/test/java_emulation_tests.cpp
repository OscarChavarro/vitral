#include "vsdk/toolkit/common/VSDK.h"
#include "VitralTest.h"

#include <string.h>

#include "java/io/BufferedReader.h"
#include "java/io/InputStream.h"
#include "java/io/InputStreamReader.h"
#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/ConcurrentLinkedQueue.h"

// C++ port note: the cases of the cpp file about the readers and the returned
// values; the ones about strings, writers, patterns and threads are not here.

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

TEST(JavaEmulationTest, BufferedReaderReadsLinesOverChunks)
{
    ChunkedInputStream in("first line\r\nsecond\n\nlast\rafter", 3);
    InputStreamReader characters(in);
    BufferedReader reader(&characters);
    String line;

    ASSERT_TRUE(reader.readLine(line));
    EXPECT_STREQ("first line", line.c_str());
    ASSERT_TRUE(reader.readLine(line));
    EXPECT_STREQ("second", line.c_str());
    ASSERT_TRUE(reader.readLine(line));
    EXPECT_STREQ("", line.c_str());
    ASSERT_TRUE(reader.readLine(line));
    EXPECT_STREQ("last", line.c_str());
    ASSERT_TRUE(reader.readLine(line));
    EXPECT_STREQ("after", line.c_str());
    EXPECT_FALSE(reader.readLine(line));
}

TEST(JavaEmulationTest, BufferedReaderReadsCharacters)
{
    ChunkedInputStream in("one\r\ntwo\r\nthree", 4);
    InputStreamReader characters(in);
    BufferedReader reader(&characters);
    String line;
    char text[8];

    ASSERT_TRUE(reader.readLine(line));
    EXPECT_EQ('t', reader.read());
    ASSERT_TRUE(reader.readLine(line));
    EXPECT_STREQ("wo", line.c_str());
    EXPECT_EQ(0, reader.read(text, 0, 0));
    int count = 0;
    int n;
    while ( (n = reader.read(text, count, (int)sizeof(text) - count)) > 0 ) {
        count += n;
    }
    text[count] = '\0';
    EXPECT_STREQ("three", text);
    EXPECT_EQ(-1, reader.read());
}

TEST(JavaEmulationTest, MembersReturnTheValuesOfJava)
{
    ArrayList<int> list;
    ArrayList<int> other;
    EXPECT_FALSE(list.addAll(other));
    other.add(1);
    EXPECT_TRUE(list.addAll(other));
    EXPECT_TRUE(list.addAll(list));
    EXPECT_EQ(2, list.size());

    ConcurrentLinkedQueue<int> queue;
    EXPECT_TRUE(queue.add(1));

    EXPECT_STREQ("", System::setProperty("vitral.test.previous", "a").c_str());
    EXPECT_STREQ("a", System::setProperty("vitral.test.previous", "b").c_str());
    EXPECT_STREQ("b", System::getProperty("vitral.test.previous").c_str());

    StringBuilder sb;
    EXPECT_STREQ("cd", sb.append("abcdef", 2, 2).toString().c_str());
}

VITRAL_TEST_MAIN()
