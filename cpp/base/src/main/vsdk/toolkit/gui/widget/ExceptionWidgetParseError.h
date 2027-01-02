#ifndef __EXCEPTION_WIDGET_PARSE_ERROR__
#define __EXCEPTION_WIDGET_PARSE_ERROR__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDKException.h"

/**
The data of a GUI definition can not be read.

C++ port note: it derives from `VSDKException` (a `java::Exception`), and
its message is the text of the Java `toString`.
*/
class ExceptionWidgetParseError : public VSDKException {
public:
    ExceptionWidgetParseError() : VSDKException("Parse error reading GUI data") {}
    virtual ~ExceptionWidgetParseError() {}

    java::String toString() const
    {
        return "Parse error reading GUI data";
    }
};

#endif
