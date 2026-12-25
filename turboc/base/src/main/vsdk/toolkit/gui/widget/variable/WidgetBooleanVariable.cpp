#include "java/lang/UnsupportedOperationException.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetBooleanVariable.h"

const Class WidgetBooleanVariable::CLASS = { "WidgetBooleanVariable", &WidgetVariable::CLASS };

const Class *
WidgetBooleanVariable::getClass() const
{
    return &CLASS;
}

WidgetBooleanVariable::WidgetBooleanVariable() :
    WidgetVariable(), imageForTrueStateRef(NULL), imageForFalseStateRef(NULL)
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
    return imageForTrueStateRef;
}

Image*
WidgetBooleanVariable::getImageForFalseState() const
{
    return imageForFalseStateRef;
}

void
WidgetBooleanVariable::setValidRange(const String& /*vr*/)
{
    throw UnsupportedOperationException("Not supported yet.");
}

void
WidgetBooleanVariable::setImageForTrueState(Image* imageForTrueStateRef)
{
    this->imageForTrueStateRef = imageForTrueStateRef;
}

void
WidgetBooleanVariable::setImageForFalseState(Image* imageForFalseStateRef)
{
    this->imageForFalseStateRef = imageForFalseStateRef;
}
