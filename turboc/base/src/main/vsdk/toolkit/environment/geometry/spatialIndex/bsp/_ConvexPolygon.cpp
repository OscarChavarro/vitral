#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_ConvexPolygon.h"

Vector3Dd
_ConvexPolygon::areaVectorOf(const ArrayList<Vector3Dd> &polygon)
{
    Vector3Dd sum;
    for ( int i = 2; i < polygon.size(); i++ ) {
        const Vector3Dd first = polygon.get(i - 1).subtract(polygon.get(0));
        sum = sum.add(first.crossProduct(polygon.get(i).subtract(polygon.get(0))));
    }
    return sum.multiply(0.5);
}

double
_ConvexPolygon::perimeterOf(const ArrayList<Vector3Dd> &polygon)
{
    double length = 0;
    for ( int i = 0; i < polygon.size(); i++ ) {
        length += polygon.get(i).distance(polygon.get((i + 1) % polygon.size()));
    }
    return length;
}

Vector3Dd
_ConvexPolygon::middleOf(const ArrayList<Vector3Dd> &polygon)
{
    Vector3Dd sum;
    for ( int i = 0; i < polygon.size(); i++ ) {
        sum = sum.add(polygon.get(i));
    }
    return sum.multiply(1.0/polygon.size());
}

Vector3Dd
_ConvexPolygon::edgeNormalOf(const ArrayList<Vector3Dd> &polygon, int edge, const Vector3Dd &normal)
{
    const Vector3Dd along = polygon.get((edge + 1) % polygon.size()).subtract(polygon.get(edge));
    const Vector3Dd side = along.crossProduct(normal);
    const double sign = areaVectorOf(polygon).dotProduct(normal) < 0 ? -1 : 1;
    return side.multiply(sign/side.length());
}
