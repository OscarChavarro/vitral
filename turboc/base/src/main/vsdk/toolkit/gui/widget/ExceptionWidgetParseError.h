#ifndef __EXCEPT_WIDGET_PARSE_ERROR__
#define __EXCEPT_WIDGET_PARSE_ERROR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDKException.h"

/**
The data of a GUI definition can not be read.

C++ port note: it derives from `VSDKException` (an `Exception`), and its
message is the text of the Java `toString`.
*/
class ExceptionWidgetParseError : public VSDKException {
public:
    ExceptionWidgetParseError() : VSDKException("Parse error reading GUI data") {}
    virtual ~ExceptionWidgetParseError() {}

    String toString() const
    {
        return String("Parse error reading GUI data");
    }
};

#endif
