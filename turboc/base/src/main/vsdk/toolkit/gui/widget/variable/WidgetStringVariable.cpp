#include "vsdk/toolkit/gui/widget/variable/WidgetStringVariable.h"

const Class WidgetStringVariable::CLASS = { "WidgetStringVariable", &WidgetVariable::CLASS };

const Class *
WidgetStringVariable::getClass() const
{
    return &CLASS;
}

WidgetStringVariable::WidgetStringVariable() : WidgetVariable()
{
}

String
WidgetStringVariable::getType() const
{
    return String("String");
}

String
WidgetStringVariable::getValidRange() const
{
    return validRange;
}

void
WidgetStringVariable::setValidRange(const String& vr)
{
    validRange = vr;
}
