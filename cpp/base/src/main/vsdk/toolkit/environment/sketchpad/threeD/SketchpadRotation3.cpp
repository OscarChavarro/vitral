#include <cmath>

#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadRotation3.h"

// Quaternion of a rotation vector
static void
toQuaternion(const Vector3Dd &rotation, double &outW, Vector3Dd &outV)
{
    const double angle = rotation.length();
    outW = std::cos(0.5 * angle);
    outV = rotation.multiply(angle < 1e-9 ? 0.5 : std::sin(0.5 * angle) / angle);
}

Vector3Dd
SketchpadRotation3::compose(const Vector3Dd &outer, const Vector3Dd &inner)
{
    double w1;
    double w2;
    Vector3Dd v1;
    Vector3Dd v2;
    toQuaternion(outer, w1, v1);
    toQuaternion(inner, w2, v2);
    const double w = w1 * w2 - v1.dotProduct(v2);
    const Vector3Dd v = v2.multiply(w1).add(v1.multiply(w2)).add(v1.crossProduct(v2));
    const double sine = v.length();
    if ( sine < 1e-12 ) {
        return Vector3Dd(0, 0, 0);
    }
    // Of the two quaternions of a rotation, the one of the smaller angle
    const double sign = w < 0.0 ? -1.0 : 1.0;
    return v.multiply(sign * 2.0 * std::atan2(sine, sign * w) / sine);
}
