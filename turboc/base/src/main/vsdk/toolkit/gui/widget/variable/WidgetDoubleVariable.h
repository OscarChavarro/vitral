#ifndef __WIDGET_DOUBLE_VARIABLE__
#define __WIDGET_DOUBLE_VARIABLE__

#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"

/**
A variable of type "Double".
*/
class WidgetDoubleVariable : public WidgetVariable {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    WidgetDoubleVariable();
    virtual ~WidgetDoubleVariable() {}

    virtual String getType() const;
    virtual String getValidRange() const;
    virtual void setValidRange(const String& vr);
};

#endif
