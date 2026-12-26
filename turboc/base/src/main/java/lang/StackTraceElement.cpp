#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/StackTraceElement.h"
#include "java/util/Objects.h"

StackTraceElement::StackTraceElement(const String &declaringClass, const String &methodName,
    const char *fileNameRef, int lineNumber) :
    declaringClass(declaringClass),
    methodName(methodName),
    hasFileName(fileNameRef != NULL),
    fileName(fileNameRef != NULL ? fileNameRef : ""),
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

BOOLEAN
StackTraceElement::equals(const StackTraceElement &other) const {
    return declaringClass.equals(other.declaringClass) && lineNumber == other.lineNumber &&
        methodName.equals(other.methodName) && hasFileName == other.hasFileName &&
        fileName.equals(other.fileName);
}

long
StackTraceElement::hashCode() const {
    // As Java, with the names of the class loader and of the module, that are
    // null here, between the method and the file
    unsigned long hash = 31UL * (unsigned long)declaringClass.hashCode() +
        (unsigned long)methodName.hashCode();
    hash = hash * 31UL * 31UL * 31UL;
    hash = 31UL * hash + (hasFileName ? (unsigned long)fileName.hashCode() : 0UL);
    return vsdkJavaInt((31UL * hash + (unsigned long)(long)lineNumber) & 0xFFFFFFFFUL);
}
