#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_ConvexPolygon.h"
#include "vsdk/toolkit/render/auralization/DirectSoundAuralizer.h"

java::ArrayList<AcousticPath>
DirectSoundAuralizer::findPaths(const AcousticSource &source, const AcousticReceiver &receiver) const
{
    const Vector3Dd &start = source.getPose().getPosition();
    const Vector3Dd &end = receiver.getPose().getPosition();
    java::ArrayList<AcousticPath> paths;
    for ( int i = 0; i < scene.getSpace().getPolygonCount(); i++ ) {
        if ( isCrossed(scene.getSpace().getPolygon(i).getCorners(), start, end) ) {
            return paths;
        }
    }
    java::ArrayList<Vector3Dd> points;
    points.add(start);
    points.add(end);
    paths.add(AcousticPath(points, 1));
    return paths;
}

/** What only touches an edge of the polygon crosses it */
bool
DirectSoundAuralizer::isCrossed(const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &start,
    const Vector3Dd &end) const
{
    const Vector3Dd normal = _ConvexPolygon::areaVectorOf(polygon).normalized();
    const double startHeight = start.subtract(polygon.get(0)).dotProduct(normal);
    const double endHeight = end.subtract(polygon.get(0)).dotProduct(normal);
    if ( startHeight*endHeight >= 0 ) {
        // Both at the same side, or one of them on the plane
        return false;
    }
    const Vector3Dd point = start.add(end.subtract(start).multiply(startHeight/(startHeight - endHeight)));
    const double tolerance = scene.getSpace().getSubdivision().getTolerance();
    for ( int i = 0; i < polygon.size(); i++ ) {
        if ( polygon.get(i).distance(polygon.get((i + 1) % polygon.size())) > tolerance &&
            point.subtract(polygon.get(i)).dotProduct(_ConvexPolygon::edgeNormalOf(polygon, i, normal)) > tolerance ) {
            return false;
        }
    }
    return true;
}
