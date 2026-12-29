#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/element/LipschitzField.h"

static const double LARGEST_DISTANCE = 1e12;
static const int MAXIMUM_BRACKET_STEPS = 24;

void LipschitzField::sampleSegment(const Vector3Dd& origin, const Vector3Dd& direction, double t, double length,
    double& outValue, double& outLowestSlope, double& outHighestSlope) const
{
    const Vector3Dd middle = origin.add(direction.multiply(t + 0.5 * length));
    const double speed = direction.length();
    const double radius = 0.5 * length * speed;
    const double slope = fieldGradientAt(middle).dotProduct(direction);
    const double change = gradientLipschitzConstant(middle, radius) * radius * speed;
    outValue = fieldAt(origin.add(direction.multiply(t)));
    outLowestSlope = slope - change;
    outHighestSlope = slope + change;
}

double LipschitzField::signedDistanceBound(const Vector3Dd& point) const
{
    const double value = fieldAt(point);
    const double magnitude = java::Math::abs(value);
    if ( !(magnitude > 0) || !java::Double::isFinite(magnitude) ) {
        return magnitude > 0 ? java::Double::NaN : value;
    }

    // r = |f| / L(r) has one solution, because L does not decrease with r. It
    // is not above the one of the smallest ball, nor below safe = |f| / L(r)
    // for any r larger than it
    double high = magnitude / fieldGradientAt(point).length();
    if ( !(high < LARGEST_DISTANCE) ) {
        high = LARGEST_DISTANCE;
    }
    double low = 0;
    for ( int i = 0; i < MAXIMUM_BRACKET_STEPS && low * DISTANCE_SPREAD < high; i++ ) {
        const double radius = low > 0 ? java::Math::sqrt(low * high) : high;
        const double safe = magnitude / lipschitzConstant(point, radius);
        if ( safe >= radius ) {
            low = radius;
        }
        else {
            // A constant that is not finite proves nothing
            low = java::Math::max(low, safe > 0 ? safe : java::Double::MIN_VALUE);
            high = radius;
        }
    }
    return value < 0 ? -low : low;
}
