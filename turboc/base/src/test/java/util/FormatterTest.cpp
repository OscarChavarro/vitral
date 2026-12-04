#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/IOException.h"
#include "java/io/OutputStream.h"
#include "java/io/PrintStream.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/StringBuilder.h"
#include "java/util/Formatter.h"
#include "java/util/FormatterClosedException.h"

// The expected values are the ones of the JDK 17.

class LogStream : public OutputStream {
  public:
    StringBuilder text;
    int flushes;
    int closes;

    LogStream() : text(), flushes(0), closes(0) {}
    void write(int value) { text.append((char)value); }
    void write(const unsigned char *buffer, int offset, int length) {
        text.append((const char *)buffer, offset, length);
    }
    void flush() { flushes++; }
    void close() { closes++; }
};

class FailingAppendable : public Appendable {
  protected:
    void appendText(const String &) { throw IOException("bad"); }
    void appendRange(const String &, int, int) { throw IOException("bad"); }
    void appendCharacter(char) { throw IOException("bad"); }
};

TEST(FormatterTest, ownStringBuilder)
{
    // 1. Arrange
    Formatter f;
    Formatter g((Appendable *)NULL);

    // Action
    Formatter &formatted = f.format("%d-%s", 1, "a").format("!");
    const StringBuilder *out = f.out()->asStringBuilder();
    f.flush();

    // Assert
    EXPECT_TRUE(&f == &formatted);
    ASSERT_TRUE(out != NULL);
    EXPECT_STREQ("1-a!", out->toString().c_str());
    EXPECT_STREQ("1-a!", f.toString().c_str());
    EXPECT_TRUE(f.ioException() == NULL);
    EXPECT_TRUE(g.out()->asStringBuilder() != NULL);
}

TEST(FormatterTest, closed)
{
    // 1. Arrange
    Formatter f;
    f.close();
    f.close();

    // Action / Assert
    EXPECT_THROW(f.out(), FormatterClosedException);
    EXPECT_THROW(f.toString(), FormatterClosedException);
    EXPECT_THROW(f.flush(), FormatterClosedException);
    EXPECT_THROW(f.format("x"), IllegalStateException);
    EXPECT_TRUE(f.ioException() == NULL);
}

TEST(FormatterTest, givenStringBuilder)
{
    // 1. Arrange
    StringBuilder sb("p");
    Formatter f(&sb);

    // Action
    f.format("%d", 5);

    // Assert
    EXPECT_TRUE(f.out() == (Appendable *)&sb);
    EXPECT_STREQ("p5", f.toString().c_str());

    // Action
    f.close();

    // Assert
    EXPECT_STREQ("p5", sb.toString().c_str());
}

TEST(FormatterTest, outputStreamIsBuffered)
{
    // 1. Arrange
    LogStream log;
    Formatter f(&log);

    // Action
    f.format("%s", "abc");
    f.out()->append("xyz", 1, 2).append('-');

    // Assert
    EXPECT_STREQ("", log.text.toString().c_str());

    // Action
    f.flush();

    // Assert
    EXPECT_STREQ("abcy-", log.text.toString().c_str());
    EXPECT_EQ(1, log.flushes);

    // Action
    f.format("d");
    f.close();

    // Assert
    EXPECT_STREQ("abcy-d", log.text.toString().c_str());
    EXPECT_EQ(2, log.flushes);
    EXPECT_EQ(1, log.closes);
}

TEST(FormatterTest, printStreamIsTheDestination)
{
    // 1. Arrange
    LogStream log;
    PrintStream ps(&log);
    Formatter f(&ps);

    // Action
    f.format("%s", "abc");

    // Assert
    EXPECT_TRUE(f.out() == (Appendable *)&ps);
    EXPECT_STREQ("abc", log.text.toString().c_str());

    // Action
    f.close();

    // Assert
    EXPECT_EQ(1, log.closes);
}

TEST(FormatterTest, exceptionsOfTheDestination)
{
#ifdef VSDK_WITHOUT_EXCEPTIONS
    GTEST_SKIP();
#else
    // 1. Arrange
    FailingAppendable failing;
    Formatter f(&failing);

    // Action
    f.format("x");

    // Assert
    ASSERT_TRUE(f.ioException() != NULL);
    EXPECT_STREQ("bad", f.ioException()->getMessage().c_str());

    // Action
    f.close();

    // Assert
    EXPECT_STREQ("bad", f.ioException()->getMessage().c_str());
#endif
}

TEST(FormatterTest, appendables)
{
    // 1. Arrange
    StringBuilder sb;

    // Action
    sb.append(String("abcdef"), 2, 4).append('z');

    // Assert
    EXPECT_STREQ("cdz", sb.toString().c_str());

    // Action / Assert
    EXPECT_THROW(sb.append(String("abc"), 2, 1), IndexOutOfBoundsException);
    EXPECT_THROW(sb.append(String("abc"), 0, 9), IndexOutOfBoundsException);
}

TEST(FormatterTest, printStreamAppendsRanges)
{
    // 1. Arrange
    LogStream log;
    PrintStream ps(&log);

    // Action
    ps.append("abcdef", 2, 4).append("Q").append('z');

    // Assert
    EXPECT_STREQ("cdQz", log.text.toString().c_str());

    // Action / Assert
    EXPECT_THROW(ps.append("abc", 2, 1), IndexOutOfBoundsException);
}

VITRAL_TEST_MAIN()
