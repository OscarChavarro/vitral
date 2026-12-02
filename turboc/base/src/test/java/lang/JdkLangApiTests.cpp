#include "vsdk/toolkit/common/VSDK.h"
#include "VitralTest.h"

#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/Process.h"
#include "java/lang/ProcessBuilder.h"
#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "java/util/concurrent/locks/Condition.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

TEST(JdkStringApiTest, CompareToAndLastIndexOf)
{
    EXPECT_LT(String("apple").compareTo(String("pear")), 0);
    EXPECT_GT(String("pear").compareTo(String("apple")), 0);
    EXPECT_EQ(0, String("fig").compareTo(String("fig")));
    EXPECT_LT(String("ab").compareTo(String("abc")), 0);
    String path("a/b/c.txt");
    EXPECT_EQ(3, path.lastIndexOf('/'));
    EXPECT_EQ(1, path.lastIndexOf('/', 2));
    EXPECT_EQ(-1, path.lastIndexOf('/', -1));
    EXPECT_EQ(5, path.lastIndexOf(String(".txt")));
    EXPECT_EQ(-1, path.lastIndexOf(String(".txt"), 4));
}

TEST(JdkStringBuilderApiTest, SetLengthTruncatesAndEmpties)
{
    StringBuilder builder;
    builder.append("hello");
    builder.setLength(2);
    EXPECT_EQ(2, builder.length());
    EXPECT_STREQ("he", builder.toString().c_str());
    builder.setLength(0);
    EXPECT_EQ(0, builder.length());
    builder.append("x");
    EXPECT_STREQ("x", builder.toString().c_str());
    builder.setLength(3);
    EXPECT_EQ(3, builder.length());
    EXPECT_THROW(builder.setLength(-1), IndexOutOfBoundsException);
}

// The null characters added by `setLength` are part of the text: what follows
// them is kept when the builder grows or is copied

TEST(JdkStringBuilderApiTest, GrowingKeepsTheTextAfterNullCharacters)
{
    StringBuilder builder;
    builder.append("ab");
    builder.setLength(4);
    builder.append("cd");
    for ( int i = 0; i < 100; i++ ) {
        builder.append('x');
    }
    ASSERT_EQ(106, builder.length());
    EXPECT_EQ('a', builder.charAt(0));
    EXPECT_EQ('b', builder.charAt(1));
    EXPECT_EQ('\0', builder.charAt(2));
    EXPECT_EQ('\0', builder.charAt(3));
    EXPECT_EQ('c', builder.charAt(4));
    EXPECT_EQ('d', builder.charAt(5));
    for ( int i = 6; i < 106; i++ ) {
        ASSERT_EQ('x', builder.charAt(i));
    }
}

TEST(JdkStringBuilderApiTest, CopiesKeepTheTextAfterNullCharacters)
{
    StringBuilder builder;
    builder.append("ab");
    builder.setLength(3);
    builder.append("cd");

    StringBuilder copy(builder);
    ASSERT_EQ(5, copy.length());
    EXPECT_EQ('\0', copy.charAt(2));
    EXPECT_EQ('d', copy.charAt(4));

    StringBuilder assigned;
    assigned.append("a longer text than the one assigned");
    assigned = builder;
    ASSERT_EQ(5, assigned.length());
    EXPECT_EQ('b', assigned.charAt(1));
    EXPECT_EQ('c', assigned.charAt(3));
    assigned.append('e');
    EXPECT_EQ('e', assigned.charAt(5));
    EXPECT_EQ(5, builder.length());
}

TEST(JdkProcessBuilderApiTest, PipesBothStandardStreams)
{
    ProcessBuilder builder("tr a-z A-Z");
    Process *process = builder.start();
    const unsigned char text[] = "abc\n";
    process->getOutputStream()->write(text, 0, 4);
    process->getOutputStream()->close();
    unsigned char buffer[16];
    int count = 0;
    int read;
    while ( (read = process->getInputStream()->read(buffer, count, 16 - count)) > 0 ) {
        count += read;
    }
    EXPECT_EQ(4, count);
    EXPECT_EQ('A', buffer[0]);
    EXPECT_EQ('C', buffer[2]);
    EXPECT_EQ(0, process->waitFor());
    EXPECT_EQ(0, process->exitValue());
    delete process;
}

TEST(JdkProcessBuilderApiTest, ExitValueOfTheCommand)
{
    ProcessBuilder builder("exit 3");
    builder.redirectInput(ProcessBuilder::Redirect::INHERIT);
    Process *process = builder.start();
    EXPECT_EQ(-1, process->getInputStream()->read());
    EXPECT_EQ(3, process->waitFor());
    delete process;
}

TEST(JdkReentrantLockApiTest, NewConditionSignalsUnderTheLock)
{
    ReentrantLock lock;
    Condition *condition = lock.newCondition();
    lock.lock();
    condition->signalAll();
    condition->signal();
    lock.unlock();
    delete condition;
}

VITRAL_TEST_MAIN()
