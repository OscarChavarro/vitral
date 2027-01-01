#include "vsdk/toolkit/environment/geometry/curve/nurbs/CurveSampler.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/DifferentiableCurve.h"

static const int MAXIMUM_BISECTIONS = 10;
/// Parts of a segment that are examined
static const int EXAMINED_PARTS = 4;

CurveSampler::CurveSampler(const DifferentiableCurve& curve, double angularDeflection, double linearDeflection)
    : curve(curve), angularDeflection(angularDeflection), linearDeflection(linearDeflection)
{}

void
CurveSampler::divide(double first, double last, const ArrayList<double>& breaks)
{
    parameters.clear();
    points.clear();
    parameters.add(first);
    points.add(curve.evaluatePoint(first));
    const double margin = 1.0e-6 * (last - first);
    for (long i = 0; i < breaks.size(); i++) {
        const double start = parameters.get(parameters.size() - 1);
        if (breaks.get(i) > start + margin && breaks.get(i) < last - margin) {
            addStretch(start, breaks.get(i), 0);
        }
    }
    addStretch(parameters.get(parameters.size() - 1), last, 0);
}

/**
Adds the points of a stretch but the first one.
*/
void
CurveSampler::addStretch(double first, double last, int bisections)
{
    if (bisections < MAXIMUM_BISECTIONS && !isNearlyStraight(first, last)) {
        const double middle = (first + last) / 2.0;
        addStretch(first, middle, bisections + 1);
        addStretch(middle, last, bisections + 1);
        return;
    }
    parameters.add(last);
    points.add(curve.evaluatePoint(last));
}

BOOLEAN
CurveSampler::isNearlyStraight(double first, double last) const
{
    const Vector3Dd start = curve.evaluatePoint(first);
    const Vector3Dd chord = curve.evaluatePoint(last).subtract(start);
    const double length = chord.length();
    int i;
    for (i = 1; i < EXAMINED_PARTS; i++) {
        const Vector3Dd toPoint =
            curve.evaluatePoint(first + (last - first) * i / EXAMINED_PARTS).subtract(start);
        const double distance = length > 0.0 ? chord.crossProduct(toPoint).length() / length : toPoint.length();
        if (distance > linearDeflection) {
            return FALSE;
        }
    }

    // The tangents are taken inside of the parts, because the ends of the stretch can be corners. They turn a bit less
    // than the ones of the ends
    const double limit = Math::cos(angularDeflection * (EXAMINED_PARTS - 1) / EXAMINED_PARTS);
    Vector3Dd firstTangent;
    BOOLEAN hasFirstTangent = FALSE;
    for (i = 0; i < EXAMINED_PARTS; i++) {
        const Vector3Dd tangent =
            curve.evaluateUpToFirstDerivative(first + (last - first) * (i + 0.5) / EXAMINED_PARTS)
                .getFirstDerivative();
        const double tangentLength = tangent.length();
        if (!(tangentLength > 0.0)) {
            continue;
        }
        const Vector3Dd unitVectorTangent(
            tangent.x() / tangentLength, tangent.y() / tangentLength, tangent.z() / tangentLength);
        if (!hasFirstTangent) {
            firstTangent = unitVectorTangent;
            hasFirstTangent = TRUE;
        } else if (firstTangent.dotProduct(unitVectorTangent) < limit) {
            return FALSE;
        }
    }
    return TRUE;
}
