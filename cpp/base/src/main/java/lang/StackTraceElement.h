#ifndef __JAVA_STACK_TRACE_ELEMENT__
#define __JAVA_STACK_TRACE_ELEMENT__

#include "java/lang/String.h"

namespace java {

/**
Emulation of `java.lang.StackTraceElement`: a place of the source code, as a
trace of the calls shows it.

C++ port note: the exceptions of the port do not have a trace, so only the
program makes these objects.
*/
class StackTraceElement {
  private:
    String declaringClass;
    String methodName;
    bool hasFileName;
    String fileName;
    int lineNumber;

  public:
    /**
    @param fileNameRef name of the file, or null when it is not known
    @param lineNumber line of the file, negative when it is not known, or -2
    for a native method
    */
    /// BORROW: `fileNameRef`: valid during the call; never deleted here.
    StackTraceElement(const String &declaringClass, const String &methodName, const char *fileNameRef,
                      int lineNumber);

    const String &getClassName() const { return declaringClass; }
    const String &getMethodName() const { return methodName; }

    /**
    @return the name of the file, or null when it is not known
    */
    /// BORROW (return): text of this object, or null; valid until it ends or is assigned.
    const char *getFileName() const { return hasFileName ? fileName.c_str() : nullptr; }

    int getLineNumber() const { return lineNumber; }
    bool isNativeMethod() const { return lineNumber == -2; }

    String
    toString() const;

    bool
    equals(const StackTraceElement &other) const;

    int
    hashCode() const;
};

}

#endif
