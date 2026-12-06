#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/visualAnalytics/VisualVariableSet.h"

VisualVariableSet::~VisualVariableSet()
{
    long i;
    for ( i = 0; i < doubles.size(); i++ ) {
        delete doubles.get(i);
    }
}

VisualVariableSet::VisualVariableSet()
{
}

ArrayList<VisualDoubleVariable*>& VisualVariableSet::getDoubles()
{
    return doubles;
}

const Class VisualVariableSet::CLASS = { "VisualVariableSet", &PresentationElement::CLASS };

const Class *
VisualVariableSet::getClass() const
{
    return &CLASS;
}
