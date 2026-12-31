#include <cstdarg>

#include <gtest/gtest.h>

#include "java/io/ByteArrayOutputStream.h"
#include "java/io/IOException.h"
#include "java/io/PrintStream.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/NullPointerException.h"
#include "java/lang/StringBuilder.h"
#include "java/util/Formatter.h"
#include "java/util/FormatterClosedException.h"
#include "java/util/_CFormatter.h"

// The expected values are the ones of the JDK 17.

namespace {

class LogStream : public java::OutputStream {
  public:
    java::StringBuilder text;
    int flushes;
    int closes;

    LogStream() : text(), flushes(0), closes(0) {}
    void write(int value) override { text.append(static_cast<char>(value)); }
    void write(const unsigned char *buffer, int offset, int length) override {
        text.append(reinterpret_cast<const char *>(buffer), offset, length);
    }
    void flush() override { flushes++; }
    void close() override { closes++; }
};

class BrokenStream : public LogStream {
  public:
    void flush() override { throw java::IOException("full"); }
};

/// A stream whose operations fail with their name when they are in `failing`
class FailingStream : public java::OutputStream {
  private:
    java::String failing;

    void
    doOperation(const char *name) const
    {
        if ( failing.contains(name) ) {
            throw java::IOException(name);
        }
    }

  public:
    explicit FailingStream(const char *failing) : failing(failing) {}
    void write(int) override { doOperation("write"); }
    void write(const unsigned char *, int, int) override { doOperation("write"); }
    void flush() override { doOperation("flush"); }
    void close() override { doOperation("close"); }
};

class FailingAppendable : public java::Appendable {
  public:
    FailingAppendable &append(const java::String &) override { throw java::IOException("bad"); }
    FailingAppendable &append(const java::String &, int, int) override { throw java::IOException("bad"); }
    FailingAppendable &append(char) override { throw java::IOException("bad"); }
};

}

TEST(FormatterTest, ownStringBuilder) {
    // 1. Arrange
    java::Formatter f;
    java::Formatter g(static_cast<java::Appendable *>(nullptr));

    // Action
    const java::Formatter& formatted = f.format("%d-%s", 1, "a").format("!");
    const java::StringBuilder *out = dynamic_cast<const java::StringBuilder *>(f.out());
    java::Appendable* out2 = g.out();

    // Assert
    EXPECT_EQ(&f, &formatted);
    ASSERT_NE(nullptr, out);
    EXPECT_STREQ("1-a!", out->toString().c_str());
    EXPECT_STREQ("1-a!", f.toString().c_str());

    // Action
    f.flush();
    const java::IOException* ioException = f.ioException();

    // Assert
    EXPECT_EQ(nullptr, ioException);
    EXPECT_NE(nullptr, dynamic_cast<java::StringBuilder *>(out2));
}

TEST(FormatterTest, closed) {
    // 1. Arrange
    java::Formatter f;

    // Action
    f.close();
    f.close();

    // Action / Assert
    EXPECT_THROW(f.out(), java::FormatterClosedException);
    EXPECT_THROW(f.toString(), java::FormatterClosedException);
    EXPECT_THROW(f.flush(), java::FormatterClosedException);
    EXPECT_THROW(f.format("x"), java::IllegalStateException);

    // Action
    const java::IOException* ioException = f.ioException();

    // Assert
    EXPECT_EQ(nullptr, ioException);
}

TEST(FormatterTest, givenStringBuilder) {
    // 1. Arrange
    java::StringBuilder sb("p");
    java::Formatter f(&sb);

    // Action
    f.format("%d", 5);
    java::Appendable* out = f.out();

    // Assert
    EXPECT_EQ(&sb, out);
    EXPECT_STREQ("p5", f.toString().c_str());

    // Action
    f.close();

    // Assert
    EXPECT_STREQ("p5", sb.toString().c_str());
}

TEST(FormatterTest, outputStreamIsBuffered) {
    // 1. Arrange
    LogStream log;
    java::Formatter f(&log);
    f.format("%s", "abc");

    // Action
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

TEST(FormatterTest, printStreamIsTheDestination) {
    // 1. Arrange
    LogStream log;
    java::PrintStream ps(&log);
    java::Formatter f(&ps);
    f.format("%s", "abc");

    // Action
    java::Appendable* out = f.out();

    // Assert
    EXPECT_EQ(static_cast<java::Appendable *>(&ps), out);
    EXPECT_STREQ("abc", log.text.toString().c_str());

    // Action
    f.close();

    // Assert
    EXPECT_EQ(1, log.closes);
}

TEST(FormatterTest, exceptionsOfTheDestination) {
    // 1. Arrange
    FailingAppendable failing;
    java::Formatter f(&failing);
    f.format("x");

    // Action
    const java::IOException* ioException1 = f.ioException();

    // Assert
    ASSERT_NE(nullptr, ioException1);

    // Action
    const java::IOException* ioException2 = f.ioException();
    f.close();
    const java::IOException* ioException3 = f.ioException();

    // Assert
    EXPECT_STREQ("bad", ioException2->getMessage().c_str());
    EXPECT_STREQ("bad", ioException3->getMessage().c_str());
}

TEST(FormatterTest, appendables) {
    // 1. Arrange
    java::StringBuilder sb;
    LogStream log;
    java::PrintStream ps(&log);

    // Action
    sb.append(java::String("abcdef"), 2, 4).append('z');

    // Assert
    EXPECT_STREQ("cdz", sb.toString().c_str());

    // Action / Assert
    EXPECT_THROW(sb.append(java::String("abc"), 2, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(sb.append(java::String("abc"), 0, 9), java::IndexOutOfBoundsException);

    // Action
    ps.append("abcdef", 2, 4).append("Q").append('z');

    // Assert
    EXPECT_STREQ("cdQz", log.text.toString().c_str());

    // Action / Assert
    EXPECT_THROW(ps.append("abc", 2, 1), java::IndexOutOfBoundsException);
}

TEST(FormatterTest, given_muchText_when_formatting_then_theStreamGetsItWithoutAFlush) {
    // Arrange
    LogStream log;
    java::Formatter formatter(&log);

    // Action
    formatter.format("%8191d", 1);
    const int before = log.text.length();
    formatter.format("%d", 2);

    // Assert
    EXPECT_EQ(0, before);
    EXPECT_EQ(8192, log.text.length());
    EXPECT_EQ(0, log.flushes);
}

TEST(FormatterTest, given_aStreamThatFails_when_flushingAndClosing_then_theExceptionIsKeptAndTheStreamIsClosed) {
    // Arrange
    BrokenStream broken;
    java::Formatter formatter(&broken);
    formatter.format("x");

    // Action
    formatter.flush();

    // Assert
    ASSERT_NE(nullptr, formatter.ioException());
    EXPECT_STREQ("full", formatter.ioException()->getMessage().c_str());
    EXPECT_EQ(0, broken.closes);

    // Action
    formatter.close();

    // Assert
    EXPECT_EQ(1, broken.closes);
    EXPECT_STREQ("full", formatter.ioException()->getMessage().c_str());
}

static java::String
problemOf(const java::Formatter &formatter)
{
    return formatter.ioException() == nullptr ? java::String("") : formatter.ioException()->getMessage();
}

TEST(FormatterTest, exceptionsOfTheStream)
{
    struct Case {
        /// BORROW: string constants; never deleted.
        const char *failingRef;
        const char *afterFlushRef;
        const char *afterCloseRef;
    };
    const Case cases[] = {
        {"", "", ""},
        {"write", "write", "write"},
        {"flush", "flush", "flush"},
        {"write flush", "write", "write"},
        {"close", "", "close"},
        {"write close", "write", "write"},
        {"flush close", "flush", "close"},
        {"write flush close", "write", "write"},
    };
    for ( const Case &item : cases ) {
        // 1. Arrange
        FailingStream stream(item.failingRef);
        java::Formatter flushed(&stream);
        java::Formatter closed(&stream);
        flushed.format("abc");
        closed.format("abc");
        // The text waits for one of them
        ASSERT_EQ(nullptr, flushed.ioException());

        // Action
        flushed.flush();
        closed.close();

        // Assert
        EXPECT_STREQ(item.afterFlushRef, problemOf(flushed).c_str()) << item.failingRef;
        EXPECT_STREQ(item.afterCloseRef, problemOf(closed).c_str()) << item.failingRef;
    }
}

TEST(FormatterTest, given_noFormat_when_formatting_then_nullPointerException) {
    java::Formatter formatter;
    EXPECT_THROW(formatter.format(nullptr), java::NullPointerException);
    EXPECT_STREQ("", formatter.toString().c_str());
}

static java::String
formatWithC(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const java::String text = java::_CFormatter::toString(format, arguments);
    va_end(arguments);
    return text;
}

static int
formatToBuffer(char *buffer, int size, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const int length = java::_CFormatter::vformat(buffer, size, format, arguments);
    va_end(arguments);
    return length;
}

TEST(_CFormatterTest, given_formats_when_formatting_then_theTextOrNothingWithAnError) {
    // Arrange: a character that is not in the locale `C`
    const wchar_t wide[] = {static_cast<wchar_t>(0x4E2D), 0};
    char buffer[4] = "abc";

    // Action, Assert
    EXPECT_EQ(300, formatWithC("%300d", 1).length());
    EXPECT_STREQ("", formatWithC(nullptr).c_str());
    EXPECT_STREQ("", formatWithC("a%ls", wide).c_str());
    EXPECT_EQ(5, formatToBuffer(buffer, 4, "%d", 12345));
    EXPECT_STREQ("123", buffer);
    EXPECT_EQ(-1, formatToBuffer(buffer, 4, "a%ls", wide));
    EXPECT_STREQ("", buffer);
    EXPECT_EQ(-1, formatToBuffer(nullptr, 4, "a"));
    EXPECT_EQ(-1, formatToBuffer(buffer, 0, "a"));
}
