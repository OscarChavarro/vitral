#include "vsdk/toolkit/common/VSDK.h"
#include "VitralTest.h"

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

TEST(FormatterTests, ownStringBuilder)
{
    Formatter f;
    EXPECT_TRUE(&f == &f.format("%d-%s", 1, "a").format("!"));
    const StringBuilder *out = f.out()->asStringBuilder();
    ASSERT_TRUE(out != NULL);
    EXPECT_STREQ("1-a!", out->toString().c_str());
    EXPECT_STREQ("1-a!", f.toString().c_str());
    f.flush();
    EXPECT_TRUE(f.ioException() == NULL);

    Formatter g((Appendable *)NULL);
    EXPECT_TRUE(g.out()->asStringBuilder() != NULL);
}

TEST(FormatterTests, closed)
{
    Formatter f;
    f.close();
    f.close();
    EXPECT_THROW(f.out(), FormatterClosedException);
    EXPECT_THROW(f.toString(), FormatterClosedException);
    EXPECT_THROW(f.flush(), FormatterClosedException);
    EXPECT_THROW(f.format("x"), IllegalStateException);
    EXPECT_TRUE(f.ioException() == NULL);
}

TEST(FormatterTests, givenStringBuilder)
{
    StringBuilder sb("p");
    Formatter f(&sb);
    f.format("%d", 5);
    EXPECT_TRUE(f.out() == (Appendable *)&sb);
    EXPECT_STREQ("p5", f.toString().c_str());
    f.close();
    EXPECT_STREQ("p5", sb.toString().c_str());
}

TEST(FormatterTests, outputStreamIsBuffered)
{
    LogStream log;
    Formatter f(&log);
    f.format("%s", "abc");
    f.out()->append("xyz", 1, 2).append('-');
    EXPECT_STREQ("", log.text.toString().c_str());
    f.flush();
    EXPECT_STREQ("abcy-", log.text.toString().c_str());
    EXPECT_EQ(1, log.flushes);
    f.format("d");
    f.close();
    EXPECT_STREQ("abcy-d", log.text.toString().c_str());
    EXPECT_EQ(2, log.flushes);
    EXPECT_EQ(1, log.closes);
}

TEST(FormatterTests, printStreamIsTheDestination)
{
    LogStream log;
    PrintStream ps(&log);
    Formatter f(&ps);
    f.format("%s", "abc");
    EXPECT_TRUE(f.out() == (Appendable *)&ps);
    EXPECT_STREQ("abc", log.text.toString().c_str());
    f.close();
    EXPECT_EQ(1, log.closes);
}

TEST(FormatterTests, exceptionsOfTheDestination)
{
#ifdef VSDK_WITHOUT_EXCEPTIONS
    GTEST_SKIP();
#else
    FailingAppendable failing;
    Formatter f(&failing);
    f.format("x");
    ASSERT_TRUE(f.ioException() != NULL);
    EXPECT_STREQ("bad", f.ioException()->getMessage().c_str());
    f.close();
    EXPECT_STREQ("bad", f.ioException()->getMessage().c_str());
#endif
}

TEST(FormatterTests, appendables)
{
    StringBuilder sb;
    sb.append(String("abcdef"), 2, 4).append('z');
    EXPECT_STREQ("cdz", sb.toString().c_str());
    EXPECT_THROW(sb.append(String("abc"), 2, 1), IndexOutOfBoundsException);
    EXPECT_THROW(sb.append(String("abc"), 0, 9), IndexOutOfBoundsException);

    LogStream log;
    PrintStream ps(&log);
    ps.append("abcdef", 2, 4).append("Q").append('z');
    EXPECT_STREQ("cdQz", log.text.toString().c_str());
    EXPECT_THROW(ps.append("abc", 2, 1), IndexOutOfBoundsException);
}

VITRAL_TEST_MAIN()
