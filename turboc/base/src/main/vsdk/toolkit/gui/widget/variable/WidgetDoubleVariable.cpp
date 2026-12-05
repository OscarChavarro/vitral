#include "vsdk/toolkit/gui/widget/variable/WidgetDoubleVariable.h"

const Class WidgetDoubleVariable::CLASS = { "WidgetDoubleVariable", &WidgetVariable::CLASS };

const Class *
WidgetDoubleVariable::getClass() const
{
    return &CLASS;
}

WidgetDoubleVariable::WidgetDoubleVariable() : WidgetVariable()
{
    this->validRange = "(-INF, INF)";
}

String
WidgetDoubleVariable::getType() const
{
    return String("Double");
}

String
WidgetDoubleVariable::getValidRange() const
{
    return validRange;
}

void
WidgetDoubleVariable::setValidRange(const String& vr)
{
    validRange = vr;
}
