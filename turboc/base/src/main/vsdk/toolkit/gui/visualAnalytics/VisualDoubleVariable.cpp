#include "vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariable.h"

const Class VisualDoubleVariable::CLASS = { "VisualDoubleVariable", &PresentationElement::CLASS };

const Class *
VisualDoubleVariable::getClass() const
{
    return &CLASS;
}
