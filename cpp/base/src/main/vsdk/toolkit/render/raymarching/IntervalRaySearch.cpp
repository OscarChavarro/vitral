#include "vsdk/toolkit/environment/geometry/element/IntervalField.h"
#include "vsdk/toolkit/render/raymarching/IntervalRaySearch.h"

IntervalRaySearch::IntervalRaySearch(const IntervalField& field, const Vector3Dd& origin, const Vector3Dd& direction,
    double startT, int maximumSteps)
    : RayRootSearch(field, origin, direction, startT, maximumSteps), intervals(field)
{
}

RayRootSearch::Inclusion IntervalRaySearch::test(double lowT, double highT, bool crosses, double&)
{
    const FloatingInterval t = FloatingInterval::spanning(lowT, highT);
    const FloatingInterval dx = FloatingInterval::exact(direction.x());
    const FloatingInterval dy = FloatingInterval::exact(direction.y());
    const FloatingInterval dz = FloatingInterval::exact(direction.z());
    const FloatingInterval x = FloatingInterval::exact(origin.x()).add(dx.multiply(t));
    const FloatingInterval y = FloatingInterval::exact(origin.y()).add(dy.multiply(t));
    const FloatingInterval z = FloatingInterval::exact(origin.z()).add(dz.multiply(t));

    // Step 1 of the paper
    if ( !crosses ) {
        countEvaluation();
        if ( IntervalField::excludesZero(intervals.encloseField(x, y, z)) ) {
            return Inclusion::NONE;
        }
    }
    // Step 2
    FloatingInterval gx;
    FloatingInterval gy;
    FloatingInterval gz;
    countEvaluation();
    return intervals.encloseFieldGradient(x, y, z, gx, gy, gz) &&
        IntervalField::excludesZero(gx.multiply(dx).add(gy.multiply(dy)).add(gz.multiply(dz))) ?
        Inclusion::MONOTONIC : Inclusion::UNKNOWN;
}
