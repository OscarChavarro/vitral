#include <cmath>

#include "java/lang/Math.h"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadPolyhedron.h"

SketchpadPolyhedron::SketchpadPolyhedron(int inSolidId)
    : solidId(inSolidId), instanceId(0), placement(0), external(false), scale(0.0)
{
}

int
SketchpadPolyhedron::addPoint(int pointId, const Vector3Dd &position)
{
    pointIds.add(pointId);
    positions.add(position);
    return static_cast<int>(positions.size()) - 1;
}

void
SketchpadPolyhedron::addFace(int faceId, const java::ArrayList<int> &loop)
{
    faceIds.add(faceId);
    faces.add(loop);
}

void
SketchpadPolyhedron::reverseFace(int face)
{
    java::ArrayList<int> &loop = faces.get(face);
    for ( long i = 0, j = loop.size() - 1; i < j; i++, j-- ) {
        const int point = loop.get(i);
        loop.set(i, loop.get(j));
        loop.set(j, point);
    }
}

double
SketchpadPolyhedron::computePlane(const java::ArrayList<Vector3Dd> &positions, const java::ArrayList<int> &loop,
    Vector3Dd &outNormal, double &outOffset)
{
    outNormal = Vector3Dd(0, 0, 0);
    outOffset = 0.0;
    if ( loop.size() < 3 ) {
        return 0.0;
    }
    // From the first point: the products lose nothing far from the origin
    const Vector3Dd origin = positions.get(loop.get(0));
    Vector3Dd sum(0, 0, 0);
    Vector3Dd middle(0, 0, 0);
    for ( long i = 0; i < loop.size(); i++ ) {
        const Vector3Dd a = positions.get(loop.get(i)).subtract(origin);
        const Vector3Dd b = positions.get(loop.get((i + 1) % loop.size())).subtract(origin);
        sum = sum.add(a.crossProduct(b));
        middle = middle.add(a);
    }
    const double length = sum.length();
    if ( length <= 0.0 ) {
        return 0.0;
    }
    outNormal = sum.multiply(1.0 / length);
    outOffset = outNormal.dotProduct(origin.add(middle.multiply(1.0 / static_cast<double>(loop.size()))));
    return 0.5 * length;
}

bool
SketchpadPolyhedron::isNear(const Vector3Dd &start, const Vector3Dd &end, double margin) const
{
    for ( int axis = 0; axis < 3; axis++ ) {
        if ( java::Math::max(start.component(axis), end.component(axis)) < low.component(axis) - margin ||
            java::Math::min(start.component(axis), end.component(axis)) > high.component(axis) + margin ) {
            return false;
        }
    }
    return true;
}

void
SketchpadPolyhedron::complete()
{
    normals.clear();
    offsets.clear();
    edges.clear();
    scale = 0.0;
    if ( !positions.isEmpty() ) {
        low = positions.get(0);
        high = low;
        for ( long i = 1; i < positions.size(); i++ ) {
            const Vector3Dd &p = positions.get(i);
            low = Vector3Dd(java::Math::min(low.x(), p.x()), java::Math::min(low.y(), p.y()),
                java::Math::min(low.z(), p.z()));
            high = Vector3Dd(java::Math::max(high.x(), p.x()), java::Math::max(high.y(), p.y()),
                java::Math::max(high.z(), p.z()));
        }
        scale = high.subtract(low).length();
    }

    java::HashMap<long, int> places;
    for ( long i = 0; i < faces.size(); i++ ) {
        const java::ArrayList<int> &loop = faces.get(i);
        Vector3Dd normal;
        double offset;
        computePlane(positions, loop, normal, offset);
        normals.add(normal);
        offsets.add(offset);
        for ( long j = 0; j < loop.size(); j++ ) {
            const int from = loop.get(j);
            const int to = loop.get((j + 1) % loop.size());
            const long first = java::Math::min(from, to);
            const long key = first * positions.size() + java::Math::max(from, to);
            const int *placeRef = places.get(key);
            if ( placeRef == nullptr ) {
                places.put(key, static_cast<int>(edges.size()));
                edges.add(SketchpadSolidEdge(from, to, static_cast<int>(i)));
                continue;
            }
            SketchpadSolidEdge &edge = edges.get(*placeRef);
            if ( edge.getUseCount() == 1 ) {
                edge.setOtherFace(static_cast<int>(i), edge.getStart() == to);
            }
            edge.addUse();
        }
    }
}
