// Created on: 1993-03-10
// Created by: JCV

#include "vsdk/toolkit/environment/geometry/curve/nurbs/DifferentiableCurve.h"

#include "java/util/NoSuchElementException.h"

typedef DifferentiableCurve Curve;

double
DifferentiableCurve::getPeriod() const
{
    if (!isPeriodic()) {
        throw java::NoSuchElementException("DifferentiableCurve::getPeriod");
    }

    return (getLastParameter() - getFirstParameter());
}
