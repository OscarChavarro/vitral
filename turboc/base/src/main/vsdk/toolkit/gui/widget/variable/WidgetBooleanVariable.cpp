#include "java/lang/UnsupportedOperationException.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetBooleanVariable.h"

const Class WidgetBooleanVariable::CLASS = { "WidgetBooleanVariable", &WidgetVariable::CLASS };

const Class *
WidgetBooleanVariable::getClass() const
{
    return &CLASS;
}

WidgetBooleanVariable::WidgetBooleanVariable() :
    WidgetVariable(), imageForTrueState(NULL), imageForFalseState(NULL)
{
    this->validRange = "false, true";
}

String
WidgetBooleanVariable::getType() const
{
    return String("Boolean");
}

String
WidgetBooleanVariable::getValidRange() const
{
    return validRange;
}

Image*
WidgetBooleanVariable::getImageForTrueState() const
{
    return imageForTrueState;
}

Image*
WidgetBooleanVariable::getImageForFalseState() const
{
    return imageForFalseState;
}

void
WidgetBooleanVariable::setValidRange(const String& /*vr*/)
{
    throw UnsupportedOperationException("Not supported yet.");
}

void
WidgetBooleanVariable::setImageForTrueState(Image* imageForTrueState)
{
    this->imageForTrueState = imageForTrueState;
}

void
WidgetBooleanVariable::setImageForFalseState(Image* imageForFalseState)
{
    this->imageForFalseState = imageForFalseState;
}
