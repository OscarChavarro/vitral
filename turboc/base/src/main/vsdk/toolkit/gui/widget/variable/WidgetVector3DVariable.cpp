#include "vsdk/toolkit/gui/widget/variable/WidgetVector3DVariable.h"

const Class WidgetVector3DVariable::CLASS = { "WidgetVector3DVariable", &WidgetVariable::CLASS };

const Class *
WidgetVector3DVariable::getClass() const
{
    return &CLASS;
}

WidgetVector3DVariable::WidgetVector3DVariable() : WidgetVariable()
{
    this->validRange = "<(-INF, INF), (-INF, INF), (-INF, INF)>";
}

String
WidgetVector3DVariable::getType() const
{
    return String("Vector3Dd");
}

String
WidgetVector3DVariable::getValidRange() const
{
    return validRange;
}

void
WidgetVector3DVariable::setValidRange(const String& vr)
{
    validRange = vr;
}
