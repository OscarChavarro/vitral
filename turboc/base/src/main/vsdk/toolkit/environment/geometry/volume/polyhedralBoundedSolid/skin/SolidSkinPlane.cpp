#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinPlane.h"

// Two normals are the same one when the sine of their angle is less than this
static const double ANGLE_TOLERANCE = 1.0e-6;

SolidSkinPlane::SolidSkinPlane(const Vector3Dd &normal, const Vector3Dd &point): normal(normal)
{
    const Vector3Dd horizontal(-normal.y(), normal.x(), 0.0);
    if ( horizontal.length() > ANGLE_TOLERANCE ) {
        axisU = horizontal.normalized();
    }
    else {
        axisU = Vector3Dd(1.0, 0.0, 0.0);
    }
    axisV = normal.crossProduct(axisU);
    origin = normal.multiply(normal.dotProduct(point));
}

Vector3Dd
SolidSkinPlane::normalOf(const ArrayList<Vector3Dd> &polygon)
{
    return doubleAreaOf(polygon).normalized();
}

Vector3Dd
SolidSkinPlane::normalOfLoops(const ArrayList<ArrayList<Vector3Dd> > &loops)
{
    Vector3Dd sum;
    for ( long i = 0; i < loops.size(); i++ ) {
        sum = sum.add(doubleAreaOf(loops.get(i)));
    }
    return sum.normalized();
}

Vector3Dd
SolidSkinPlane::doubleAreaOf(const ArrayList<Vector3Dd> &polygon)
{
    Vector3Dd sum;
    for ( long i = 2; i < polygon.size(); i++ ) {
        const Vector3Dd first = polygon.get(i - 1).subtract(polygon.get(0));
        const Vector3Dd second = polygon.get(i).subtract(polygon.get(0));
        sum = sum.add(first.crossProduct(second));
    }
    return sum;
}

Vector2Dd
SolidSkinPlane::project(const Vector3Dd &point) const
{
    const Vector3Dd offset = point.subtract(origin);
    return Vector2Dd(offset.dotProduct(axisU), offset.dotProduct(axisV));
}

Vector3Dd
SolidSkinPlane::unproject(const Vector2Dd &point) const
{
    return origin.add(axisU.multiply(point.x())).add(axisV.multiply(point.y()));
}

double
SolidSkinPlane::signedDistance(const Vector3Dd &point) const
{
    return point.subtract(origin).dotProduct(normal);
}

BOOLEAN
SolidSkinPlane::hasPolygon(const ArrayList<Vector3Dd> &polygon, const Vector3Dd &polygonNormal,
    double tolerance) const
{
    if ( normal.dotProduct(polygonNormal) < 0.0 ||
         normal.crossProduct(polygonNormal).length() > ANGLE_TOLERANCE ) {
        return FALSE;
    }
    for ( long i = 0; i < polygon.size(); i++ ) {
        if ( Math::abs(signedDistance(polygon.get(i))) > tolerance ) {
            return FALSE;
        }
    }
    return TRUE;
}
