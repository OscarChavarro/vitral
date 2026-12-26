#include "java/lang/StackTraceElement.h"

namespace java {

StackTraceElement::StackTraceElement(const String &declaringClass, const String &methodName,
    const char *fileNameRef, int lineNumber) :
    declaringClass(declaringClass),
    methodName(methodName),
    hasFileName(fileNameRef != nullptr),
    fileName(fileNameRef != nullptr ? fileNameRef : ""),
    lineNumber(lineNumber)
{
}

String
StackTraceElement::toString() const {
    String text(declaringClass);
    text += ".";
    text += methodName;
    if ( isNativeMethod() ) {
        text += "(Native Method)";
    }
    else if ( !hasFileName ) {
        text += "(Unknown Source)";
    }
    else {
        text += "(";
        text += fileName;
        if ( lineNumber >= 0 ) {
            text += ":";
            text += String::valueOf(lineNumber);
        }
        text += ")";
    }
    return text;
}

bool
StackTraceElement::equals(const StackTraceElement &other) const {
    return declaringClass.equals(other.declaringClass) && lineNumber == other.lineNumber &&
        methodName.equals(other.methodName) && hasFileName == other.hasFileName &&
        fileName.equals(other.fileName);
}

int
StackTraceElement::hashCode() const {
    // As Java, with the names of the class loader and of the module, that are
    // null here, between the method and the file
    unsigned int hash = 31U * static_cast<unsigned int>(declaringClass.hashCode()) +
        static_cast<unsigned int>(methodName.hashCode());
    hash = hash * 31U * 31U * 31U;
    hash = 31U * hash + static_cast<unsigned int>(hasFileName ? fileName.hashCode() : 0);
    return static_cast<int>(31U * hash + static_cast<unsigned int>(lineNumber));
}

}
