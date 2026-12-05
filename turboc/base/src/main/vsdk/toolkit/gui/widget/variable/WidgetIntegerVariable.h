#ifndef __WIDGET_INTEGER_VARIABLE__
#define __WIDGET_INTEGER_VARIABLE__

#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"

/**
A variable of type "Integer".
*/
class WidgetIntegerVariable : public WidgetVariable {
public:
    static const Class CLASS;
    virtual const Class *getClass() const;

    WidgetIntegerVariable();
    virtual ~WidgetIntegerVariable() {}

    virtual String getType() const;
    virtual String getValidRange() const;
    virtual void setValidRange(const String& vr);
};

#endif
