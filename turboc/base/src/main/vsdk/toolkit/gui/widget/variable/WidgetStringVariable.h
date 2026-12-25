#ifndef __WIDGET_STRING_VARIABLE__
#define __WIDGET_STRING_VARIABLE__

#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"

/**
A variable of type "String".
*/
class WidgetStringVariable : public WidgetVariable {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    WidgetStringVariable();
    virtual ~WidgetStringVariable() {}

    virtual String getType() const;
    virtual String getValidRange() const;
    virtual void setValidRange(const String& vr);
};

#endif
