// Created on: 1993-03-10
// Created by: JCV

#include "vsdk/toolkit/environment/geometry/surface/nurbs/DifferentiableSurface.h"

#include "java/util/NoSuchElementException.h"

typedef DifferentiableSurface Surface;

double
DifferentiableSurface::getUPeriod() const
{
    if (!isUPeriodic()) {
        throw java::NoSuchElementException("DifferentiableSurface::getUPeriod");
    }

    double uFirstParameter;
    double uLastParameter;
    double vFirstParameter;
    double vLastParameter;
    computeBounds(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter);
    return (uLastParameter - uFirstParameter);
}

double
DifferentiableSurface::getVPeriod() const
{
    if (!isVPeriodic()) {
        throw java::NoSuchElementException("DifferentiableSurface::getVPeriod");
    }

    double uFirstParameter;
    double uLastParameter;
    double vFirstParameter;
    double vLastParameter;
    computeBounds(uFirstParameter, uLastParameter, vFirstParameter, vLastParameter);
    return (vLastParameter - vFirstParameter);
}
