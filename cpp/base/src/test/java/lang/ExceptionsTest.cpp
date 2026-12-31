#include <gtest/gtest.h>

#include "java/io/EOFException.h"
#include "java/io/FileNotFoundException.h"
#include "java/io/InterruptedIOException.h"
#include "java/io/NotSerializableException.h"
#include "java/io/ObjectStreamException.h"
#include "java/io/StreamCorruptedException.h"
#include "java/io/UTFDataFormatException.h"
#include "java/io/WriteAbortedException.h"
#include "java/lang/ArithmeticException.h"
#include "java/lang/ArrayIndexOutOfBoundsException.h"
#include "java/lang/ClassNotFoundException.h"
#include "java/lang/CloneNotSupportedException.h"
#include "java/lang/Error.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalThreadStateException.h"
#include "java/lang/NegativeArraySizeException.h"
#include "java/lang/OutOfMemoryError.h"
#include "java/lang/ReflectiveOperationException.h"
#include "java/lang/StringIndexOutOfBoundsException.h"
#include "java/lang/UnsupportedOperationException.h"
#include "java/lang/VirtualMachineError.h"
#include "java/net/BindException.h"
#include "java/net/ConnectException.h"
#include "java/net/SocketException.h"
#include "java/net/SocketTimeoutException.h"
#include "java/net/UnknownHostException.h"

// The exceptions of the JDK, without a message and with one, and their parents.

namespace {

template <class T, class Parent>
void
expectParent(const char *name)
{
    try {
        throw T();
    }
    catch ( const Parent &problem ) {
        EXPECT_STREQ("", problem.getMessage().c_str()) << name;
    }
    try {
        throw T("reason");
    }
    catch ( const Parent &problem ) {
        EXPECT_STREQ("reason", problem.getMessage().c_str()) << name;
    }
}

}

TEST(ExceptionsTest, given_eachOne_when_catchingItsParent_then_itsMessage)
{
    expectParent<java::EOFException, java::IOException>("EOFException");
    expectParent<java::FileNotFoundException, java::IOException>("FileNotFoundException");
    expectParent<java::InterruptedIOException, java::IOException>("InterruptedIOException");
    expectParent<java::NotSerializableException, java::ObjectStreamException>("NotSerializableException");
    expectParent<java::StreamCorruptedException, java::ObjectStreamException>("StreamCorruptedException");
    expectParent<java::UTFDataFormatException, java::IOException>("UTFDataFormatException");
    expectParent<java::ArithmeticException, java::RuntimeException>("ArithmeticException");
    expectParent<java::ArrayIndexOutOfBoundsException, java::IndexOutOfBoundsException>("ArrayIndexOutOfBoundsException");
    expectParent<java::ClassNotFoundException, java::ReflectiveOperationException>("ClassNotFoundException");
    expectParent<java::CloneNotSupportedException, java::Exception>("CloneNotSupportedException");
    expectParent<java::Error, java::Throwable>("Error");
    expectParent<java::IllegalArgumentException, java::RuntimeException>("IllegalArgumentException");
    expectParent<java::IllegalThreadStateException, java::IllegalArgumentException>("IllegalThreadStateException");
    expectParent<java::NegativeArraySizeException, java::RuntimeException>("NegativeArraySizeException");
    expectParent<java::OutOfMemoryError, java::VirtualMachineError>("OutOfMemoryError");
    expectParent<java::ReflectiveOperationException, java::Exception>("ReflectiveOperationException");
    expectParent<java::StringIndexOutOfBoundsException, java::IndexOutOfBoundsException>("StringIndexOutOfBoundsException");
    expectParent<java::UnsupportedOperationException, java::RuntimeException>("UnsupportedOperationException");
    expectParent<java::net::BindException, java::net::SocketException>("BindException");
    expectParent<java::net::ConnectException, java::net::SocketException>("ConnectException");
    expectParent<java::net::SocketException, java::IOException>("SocketException");
    expectParent<java::net::SocketTimeoutException, java::InterruptedIOException>("SocketTimeoutException");
    expectParent<java::net::UnknownHostException, java::IOException>("UnknownHostException");
}

/// Java says which exception stopped the other program, and gives it as the cause
TEST(ExceptionsTest, given_theExceptionOfAWriter_when_catchingItsParent_then_itsMessage)
{
    try {
        throw java::WriteAbortedException("writing aborted");
    }
    catch ( const java::ObjectStreamException &problem ) {
        EXPECT_STREQ("writing aborted", problem.getMessage().c_str());
    }
    EXPECT_STREQ("", java::WriteAbortedException().getMessage().c_str());
}
