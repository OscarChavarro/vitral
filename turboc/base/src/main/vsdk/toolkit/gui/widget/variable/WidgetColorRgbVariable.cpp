#include "vsdk/toolkit/gui/widget/variable/WidgetColorRgbVariable.h"

const Class WidgetColorRgbVariable::CLASS = { "WidgetColorRgbVariable", &WidgetVariable::CLASS };

const Class *
WidgetColorRgbVariable::getClass() const
{
    return &CLASS;
}

WidgetColorRgbVariable::WidgetColorRgbVariable() : WidgetVariable()
{
    this->validRange = "<[0.0, 1.0], [0.0, 1.0], [0.0, 1.0]>";
}

String
WidgetColorRgbVariable::getType() const
{
    return String("ColorRgb");
}

String
WidgetColorRgbVariable::getValidRange() const
{
    return validRange;
}

void
WidgetColorRgbVariable::setValidRange(const String& vr)
{
    validRange = vr;
}
