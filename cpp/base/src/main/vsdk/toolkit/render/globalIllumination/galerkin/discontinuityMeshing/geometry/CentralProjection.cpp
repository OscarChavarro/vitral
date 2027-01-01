#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/CentralProjection.h"

Vector3Dd
CentralProjection::project(
    const Vector3Dd &center,
    const Vector3Dd &point,
    const Vector3Dd &normal,
    double constant)
{
    const double dc = normal.dotProduct(center) + constant;
    const double dp = normal.dotProduct(point) + constant;
    const double t = dc / (dc - dp);
    return center.add(point.subtract(center).multiply(t));
}
