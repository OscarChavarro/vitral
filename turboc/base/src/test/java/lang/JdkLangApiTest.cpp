#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/ArithmeticException.h"
#include "java/lang/ClassLoader.h"
#include "java/lang/ClassNotFoundException.h"
#include "java/lang/CloneNotSupportedException.h"
#include "java/lang/Cloneable.h"
#include "java/lang/Comparable.h"
#include "java/lang/Deprecated.h"
#include "java/lang/FunctionalInterface.h"
#include "java/lang/NegativeArraySizeException.h"
#include "java/lang/Override.h"
#include "java/lang/StackTraceElement.h"
#include "java/lang/StringBuffer.h"
#include "java/lang/StringIndexOutOfBoundsException.h"
#include "java/lang/SuppressWarnings.h"
#include "java/lang/Thread.h"
#include "java/lang/ThreadLocal.h"
#include "java/lang/reflect/Method.h"
#include "java/io/Serial.h"
#include "java/io/Serializable.h"
#include "java/util/TreeSet.txx"

// The expected values are the ones that JDK 17 gives

TEST(StackTraceElementTest, given_places_when_toString_then_asInJava)
{
    EXPECT_STREQ("a.B.m(F.java:7)", StackTraceElement("a.B", "m", "F.java", 7).toString().c_str());
    EXPECT_STREQ("a.B.m(F.java:0)", StackTraceElement("a.B", "m", "F.java", 0).toString().c_str());
    EXPECT_STREQ("a.B.m(F.java)", StackTraceElement("a.B", "m", "F.java", -1).toString().c_str());
    EXPECT_STREQ("a.B.m(Unknown Source)", StackTraceElement("a.B", "m", NULL, 7).toString().c_str());
    EXPECT_STREQ("a.B.m(Native Method)", StackTraceElement("a.B", "m", "F.java", -2).toString().c_str());
}

TEST(StackTraceElementTest, given_places_when_hashCodeAndEquals_then_asInJava)
{
    const StackTraceElement known("a.B", "m", "F.java", 7);
    const StackTraceElement unknown("a.B", "m", NULL, 7);
    EXPECT_EQ(20339813, known.hashCode());
    EXPECT_EQ(901751279, unknown.hashCode());
    EXPECT_TRUE(known.equals(StackTraceElement("a.B", "m", "F.java", 7)));
    EXPECT_FALSE(known.equals(unknown));
    EXPECT_TRUE(unknown.getFileName() == NULL);
}

#ifndef VSDK_WITHOUT_EXCEPTIONS
/// @return the message of the exception of `subSequence`
static String
subSequenceMessage(const CharSequence &text, int start, int end)
{
    try {
        text.subSequence(start, end);
    }
    catch ( const StringIndexOutOfBoundsException &problem ) {
        return problem.getMessage();
    }
    return "no exception";
}
#endif

TEST(StringBufferTest, given_aText_when_usingItAsACharSequence_then_asInJava)
{
    // Arrange
    StringBuffer buffer("ab");
    StringBuilder builder("abc");

    // Action
    buffer.append('c').append(1).append(2.0).appendBoolean(TRUE).append("xyz", 1, 2);

    // Assert
    EXPECT_STREQ("abc12.0truey", buffer.toString().c_str());
    EXPECT_STREQ("c1", buffer.subSequence(2, 4).c_str());
#ifndef VSDK_WITHOUT_EXCEPTIONS
    EXPECT_STREQ("start 2, end 5, length 3", subSequenceMessage(builder, 2, 5).c_str());
    EXPECT_STREQ("start -1, end 2, length 3", subSequenceMessage(builder, -1, 2).c_str());
    EXPECT_STREQ("start 2, end 1, length 12", subSequenceMessage(buffer, 2, 1).c_str());
#endif
    EXPECT_THROW(buffer.charAt(12), StringIndexOutOfBoundsException);
    EXPECT_THROW(buffer.setLength(-1), StringIndexOutOfBoundsException);
    buffer.setLength(2);
    EXPECT_EQ(2, buffer.length());
}

#ifndef VITRAL_WITHOUT_PTHREADS
class BufferWriter : public Runnable {
  private:
    /// BORROW: buffer of the test; never deleted here.
    StringBuffer *bufferRef;

  public:
    /// BORROW: `bufferRef`: buffer of the test; never deleted here.
    explicit BufferWriter(StringBuffer *bufferRef) : bufferRef(bufferRef) {}

    void
    run()
    {
        for ( int i = 0; i < 2000; i++ ) {
            bufferRef->append("0123456789");
        }
    }
};

TEST(StringBufferTest, given_twoThreads_when_appending_then_noTextIsLostOrMixed)
{
    // Arrange
    StringBuffer buffer;
    BufferWriter writer(&buffer);
    Thread first(&writer);
    Thread second(&writer);

    // Action
    first.start();
    second.start();
    first.join();
    second.join();

    // Assert
    const String text = buffer.toString();
    ASSERT_EQ(40000, text.length());
    for ( int i = 0; i < 40000; i++ ) {
        ASSERT_EQ('0' + i % 10, text.charAt(i));
    }
}

class FiveSupplier : public Supplier<int> {
  public:
    virtual int get() { return 5; }
};

class LocalUser : public Runnable {
  private:
    /// BORROW: variable of the test; never deleted here.
    ThreadLocal<int> *variableRef;
    int first;
    int last;

  public:
    /// BORROW: `variableRef`: variable of the test; never deleted here.
    explicit LocalUser(ThreadLocal<int> *variableRef) : variableRef(variableRef), first(0), last(0) {}

    void
    run()
    {
        first = variableRef->get();
        variableRef->set(first + 1);
        last = variableRef->get();
    }

    int getFirst() const { return first; }
    int getLast() const { return last; }
};

TEST(ThreadLocalTest, given_twoThreads_when_setting_then_eachOneHasItsValue)
{
    // Arrange
    FiveSupplier supplier;
    ThreadLocal<int> variable(&supplier);
    LocalUser user(&variable);
    Thread thread(&user);

    // Action
    variable.set(100);
    thread.start();
    thread.join();

    // Assert
    EXPECT_EQ(5, user.getFirst());
    EXPECT_EQ(6, user.getLast());
    EXPECT_EQ(100, variable.get());
    variable.remove();
    EXPECT_EQ(5, variable.get());
}
#endif

TEST(ThreadLocalTest, given_noInitialValue_when_getting_then_itIsNull)
{
    ThreadLocal<const char *> variable;
    EXPECT_TRUE(variable.get() == NULL);
}

TEST(ClassLoaderTest, given_aRegisteredClass_when_loadingItByName_then_itIsFound)
{
    // Arrange
    static const Class parent = { "Solid", NULL };
    static const Class child = { "Sphere", &parent };
    ClassLoader loader;
    loader.registerClass(&child);

    // Action, Assert
    EXPECT_EQ(&child, loader.loadClass("Sphere"));
    EXPECT_STREQ("Sphere", child.getSimpleName());
    EXPECT_TRUE(parent.isAssignableFrom(&child));
    EXPECT_FALSE(child.isAssignableFrom(&parent));
#ifndef VSDK_WITHOUT_EXCEPTIONS
    try {
        loader.loadClass("no.Such");
        EXPECT_TRUE(FALSE);
    }
    catch ( const ClassNotFoundException &problem ) {
        EXPECT_STREQ("no.Such", problem.getMessage().c_str());
    }
#endif
    EXPECT_EQ(&ClassLoader::getSystemClassLoader(), &ClassLoader::getSystemClassLoader());
}

class AppendMethod : public Method<StringBuilder, String, int> {
  public:
    AppendMethod() : Method<StringBuilder, String, int>("append") {}

    virtual int
    invoke(StringBuilder &target, const String &argument)
    {
        target.append(argument);
        return target.length();
    }
};

TEST(MethodTest, given_aMethod_when_invoking_then_itReceivesTheTargetAndTheArgument)
{
    AppendMethod method;
    StringBuilder target("x");
    EXPECT_STREQ("append", method.getName().c_str());
    EXPECT_EQ(3, method.invoke(target, "ab"));
    EXPECT_STREQ("xab", target.toString().c_str());
}

class Version : public Comparable<Version>, public Cloneable, public Serializable {
  private:
    int number;

  public:
    Version() : number(0) {}
    explicit Version(int number) : number(number) {}
    int getNumber() const { return number; }
    int compareTo(const Version &other) const { return number - other.number; }
};

inline int
_naturalOrderValueLess(const Version &a, const Version &b)
{
    return a.compareTo(b) < 0;
}

TEST(ComparableTest, given_comparableObjects_when_addedToATreeSet_then_theyAreSorted)
{
    TreeSet<Version> versions;
    versions.add(Version(3));
    versions.add(Version(1));
    versions.add(Version(3));
    ASSERT_EQ(2, versions.size());
    EXPECT_EQ(1, versions.first().getNumber());
}

TEST(LangExceptionsTest, given_theirParents_when_catching_then_asInJava)
{
    EXPECT_THROW(throw ArithmeticException("/ by zero"), RuntimeException);
    EXPECT_THROW(throw NegativeArraySizeException("-1"), RuntimeException);
    EXPECT_THROW(throw CloneNotSupportedException("X"), Exception);
    EXPECT_THROW(throw StringIndexOutOfBoundsException(3), IndexOutOfBoundsException);
    EXPECT_STREQ("String index out of range: 3", StringIndexOutOfBoundsException(3).getMessage().c_str());
}

TEST(AnnotationsTest, given_theirValues_when_getting_then_theyAreTheSame)
{
    ArrayList<String> names;
    names.add("unused");
    EXPECT_STREQ("unused", SuppressWarnings(names).getValue().get(0).c_str());
    EXPECT_STREQ("9", Deprecated("9", TRUE).getSince().c_str());
    EXPECT_FALSE(Deprecated().isForRemoval());
    (void)Override();
    (void)FunctionalInterface();
    (void)Serial();
}

VITRAL_TEST_MAIN()
