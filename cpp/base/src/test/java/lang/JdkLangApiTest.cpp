#include <gtest/gtest.h>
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
    EXPECT_STREQ("a.B.m(F.java:7)", java::StackTraceElement("a.B", "m", "F.java", 7).toString().c_str());
    EXPECT_STREQ("a.B.m(F.java:0)", java::StackTraceElement("a.B", "m", "F.java", 0).toString().c_str());
    EXPECT_STREQ("a.B.m(F.java)", java::StackTraceElement("a.B", "m", "F.java", -1).toString().c_str());
    EXPECT_STREQ("a.B.m(Unknown Source)", java::StackTraceElement("a.B", "m", nullptr, 7).toString().c_str());
    EXPECT_STREQ("a.B.m(Native Method)", java::StackTraceElement("a.B", "m", "F.java", -2).toString().c_str());
}

TEST(StackTraceElementTest, given_places_when_hashCodeAndEquals_then_asInJava)
{
    const java::StackTraceElement known("a.B", "m", "F.java", 7);
    const java::StackTraceElement unknown("a.B", "m", nullptr, 7);
    EXPECT_EQ(20339813, known.hashCode());
    EXPECT_EQ(901751279, unknown.hashCode());
    EXPECT_TRUE(known.equals(java::StackTraceElement("a.B", "m", "F.java", 7)));
    EXPECT_FALSE(known.equals(unknown));
    EXPECT_EQ(nullptr, unknown.getFileName());
}

/// @return the message of the exception of `subSequence`
static java::String
subSequenceMessage(const java::CharSequence &text, int start, int end)
{
    try {
        text.subSequence(start, end);
    }
    catch ( const java::StringIndexOutOfBoundsException &problem ) {
        return problem.getMessage();
    }
    return "no exception";
}

TEST(StringBufferTest, given_aText_when_usingItAsACharSequence_then_asInJava)
{
    // Arrange
    java::StringBuffer buffer("ab");
    java::StringBuilder builder("abc");

    // Action
    buffer.append('c').append(1).append(2.0).append(true).append("xyz", 1, 2);

    // Assert
    EXPECT_STREQ("abc12.0truey", buffer.toString().c_str());
    EXPECT_STREQ("c1", buffer.subSequence(2, 4).c_str());
    EXPECT_STREQ("start 2, end 5, length 3", subSequenceMessage(builder, 2, 5).c_str());
    EXPECT_STREQ("start -1, end 2, length 3", subSequenceMessage(builder, -1, 2).c_str());
    EXPECT_STREQ("start 2, end 1, length 12", subSequenceMessage(buffer, 2, 1).c_str());
    EXPECT_THROW(buffer.charAt(12), java::StringIndexOutOfBoundsException);
    EXPECT_THROW(buffer.setLength(-1), java::StringIndexOutOfBoundsException);
    buffer.setLength(2);
    EXPECT_EQ(2, buffer.length());
}

class BufferWriter : public java::Runnable {
  private:
    /// BORROW: buffer of the test; never deleted here.
    java::StringBuffer *bufferRef;

  public:
    /// BORROW: `bufferRef`: buffer of the test; never deleted here.
    explicit BufferWriter(java::StringBuffer *bufferRef) : bufferRef(bufferRef) {}

    void
    run() override
    {
        for ( int i = 0; i < 2000; i++ ) {
            bufferRef->append("0123456789");
        }
    }
};

TEST(StringBufferTest, given_twoThreads_when_appending_then_noTextIsLostOrMixed)
{
    // Arrange
    java::StringBuffer buffer;
    BufferWriter writer(&buffer);
    java::Thread first(&writer);
    java::Thread second(&writer);

    // Action
    first.start();
    second.start();
    first.join();
    second.join();

    // Assert
    const java::String text = buffer.toString();
    ASSERT_EQ(40000, text.length());
    for ( int i = 0; i < 40000; i++ ) {
        ASSERT_EQ('0' + i % 10, text.charAt(i)) << i;
    }
}

class LocalUser : public java::Runnable {
  private:
    /// BORROW: variable of the test; never deleted here.
    java::ThreadLocal<int> *variableRef;
    int first;
    int last;

  public:
    /// BORROW: `variableRef`: variable of the test; never deleted here.
    explicit LocalUser(java::ThreadLocal<int> *variableRef) : variableRef(variableRef), first(0), last(0) {}

    void
    run() override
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
    java::ThreadLocal<int> variable(java::Supplier<int>([]() { return 5; }));
    LocalUser user(&variable);
    java::Thread thread(&user);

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

TEST(ThreadLocalTest, given_noInitialValue_when_getting_then_itIsNull)
{
    java::ThreadLocal<const char *> variable;
    EXPECT_EQ(nullptr, variable.get());
}

TEST(ClassLoaderTest, given_aRegisteredClass_when_loadingItByName_then_itIsFound)
{
    // Arrange
    static const java::Class parent("vsdk.Solid");
    static const java::Class child("vsdk.Sphere", &parent);
    java::ClassLoader loader;
    loader.registerClass(&child);

    // Action, Assert
    EXPECT_EQ(&child, loader.loadClass("vsdk.Sphere"));
    EXPECT_STREQ("Sphere", child.getSimpleName().c_str());
    EXPECT_TRUE(parent.isAssignableFrom(&child));
    EXPECT_FALSE(child.isAssignableFrom(&parent));
    try {
        loader.loadClass("no.Such");
        FAIL();
    }
    catch ( const java::ClassNotFoundException &problem ) {
        EXPECT_STREQ("no.Such", problem.getMessage().c_str());
    }
    EXPECT_EQ(&java::ClassLoader::getSystemClassLoader(), &java::ClassLoader::getSystemClassLoader());
}

TEST(MethodTest, given_aFunction_when_invoking_then_itReceivesTheTargetAndTheArguments)
{
    const java::Method<java::StringBuilder, int, const java::String &, int> method("add",
        [](java::StringBuilder &target, const java::String &text, int number) {
            target.append(text).append(number);
            return target.length();
        });
    java::StringBuilder target;
    EXPECT_STREQ("add", method.getName().c_str());
    EXPECT_EQ(3, method.invoke(target, "ab", 1));
    EXPECT_STREQ("ab1", target.toString().c_str());
}

class Version : public java::Comparable<Version>, public java::Cloneable, public java::Serializable {
  private:
    int number;

  public:
    Version() : number(0) {}
    explicit Version(int number) : number(number) {}
    int getNumber() const { return number; }
    int compareTo(const Version &other) const override { return number - other.number; }
};

TEST(ComparableTest, given_comparableObjects_when_addedToATreeSet_then_theyAreSorted)
{
    java::TreeSet<Version> versions;
    versions.add(Version(3));
    versions.add(Version(1));
    versions.add(Version(3));
    ASSERT_EQ(2, versions.size());
    EXPECT_EQ(1, versions.first().getNumber());
}

TEST(LangExceptionsTest, given_theirParents_when_catching_then_asInJava)
{
    EXPECT_THROW(throw java::ArithmeticException("/ by zero"), java::RuntimeException);
    EXPECT_THROW(throw java::NegativeArraySizeException("-1"), java::RuntimeException);
    EXPECT_THROW(throw java::CloneNotSupportedException("X"), java::Exception);
    EXPECT_THROW(throw java::StringIndexOutOfBoundsException(3), java::IndexOutOfBoundsException);
    EXPECT_STREQ("String index out of range: 3", java::StringIndexOutOfBoundsException(3).getMessage().c_str());
}

TEST(AnnotationsTest, given_theirValues_when_getting_then_theyAreTheSame)
{
    java::ArrayList<java::String> names;
    names.add("unused");
    EXPECT_STREQ("unused", java::SuppressWarnings(names).getValue().get(0).c_str());
    EXPECT_STREQ("9", java::Deprecated("9", true).getSince().c_str());
    EXPECT_FALSE(java::Deprecated().isForRemoval());
    (void)java::Override();
    (void)java::FunctionalInterface();
    (void)java::Serial();
}
