#include "vsdk/toolkit/gui/widget/variable/WidgetIntegerVariable.h"

const Class WidgetIntegerVariable::CLASS = { "WidgetIntegerVariable", &WidgetVariable::CLASS };

const Class *
WidgetIntegerVariable::getClass() const
{
    return &CLASS;
}

WidgetIntegerVariable::WidgetIntegerVariable() : WidgetVariable()
{
    this->validRange = "(-INF, INF)";
}

String
WidgetIntegerVariable::getType() const
{
    return String("Integer");
}

String
WidgetIntegerVariable::getValidRange() const
{
    return validRange;
}

void
WidgetIntegerVariable::setValidRange(const String& vr)
{
    validRange = vr;
}
