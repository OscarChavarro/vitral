#ifndef __EXCEPTION_WIDGET_BAD_NAME__
#define __EXCEPTION_WIDGET_BAD_NAME__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDKException.h"

/**
Thrown when a part of a GUI definition lacks its required name (or id).

C++ port note: it derives from `VSDKException` (an `Exception`), and its
message is the text of the Java `toString`.
*/
class ExceptionWidgetBadName : public VSDKException {
public:
    ExceptionWidgetBadName() : VSDKException("Bad name") {}
    virtual ~ExceptionWidgetBadName() {}

    String toString() const
    {
        return String("Bad name");
    }
};

#endif
