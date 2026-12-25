#ifndef __WIDGET_COLOR_RGB_VARIABLE__
#define __WIDGET_COLOR_RGB_VARIABLE__

#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"

/**
A variable of type "ColorRgb".
*/
class WidgetColorRgbVariable : public WidgetVariable {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    WidgetColorRgbVariable();
    virtual ~WidgetColorRgbVariable() {}

    virtual String getType() const;
    virtual String getValidRange() const;
    virtual void setValidRange(const String& vr);
};

#endif
