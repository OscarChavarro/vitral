#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralDistanceField.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/** Faces by vertices up to which the convexity is tested: it is the time of one image, or less */
static const double MAXIMUM_CONVEXITY_TESTS = 1e7;

/** Relative to the cube of the size of the solid: volume of a solid that is flat */
static const double VOLUME_TOLERANCE = 1e-12;

/** Relative to the size of the solid: distance under which a point is in a plane */
static const double PLANE_TOLERANCE = 1e-9;

static int comparePositions(const Vector3Dd& a, const Vector3Dd& b)
{
    if ( a.x() != b.x() ) {
        return a.x() < b.x() ? -1 : 1;
    }
    if ( a.y() != b.y() ) {
        return a.y() < b.y() ? -1 : 1;
    }
    return a.z() < b.z() ? -1 : (a.z() > b.z() ? 1 : 0);
}

static double component(const Vector3Dd& v, int axis)
{
    return axis == 0 ? v.x() : (axis == 1 ? v.y() : v.z());
}

PolyhedralDistanceField::PolyhedralDistanceField(PolyhedralBoundedSolid& solid) :
    size(0), turned(false), closed(false), convex(false)
{
    collect(solid, corners, faces);
    for ( long i = 1; i < corners.size(); i++ ) {
        size = java::Math::max(size, corners.get(i).position.subtract(corners.get(0).position).length());
    }
    joinVertices();
    closed = orientFaces() && joinEdges();
    if ( closed ) {
        weightVertices();
        convex = computeConvexity();
        buildHierarchy();
    }
}

void PolyhedralDistanceField::collect(PolyhedralBoundedSolid& solid, java::ArrayList<Corner>& outCorners,
    java::ArrayList<Face>& outFaces)
{
    for ( int f = 0; f < solid.getPolygonsList().size(); f++ ) {
        /// ARENA: face of the solid; deleted with the solid.
        _PolyhedralBoundedSolidFace* faceRef = solid.getPolygonsList().get(f);
        if ( faceRef == nullptr ) {
            continue;
        }
        Face face;
        face.first = (int)outCorners.size();
        for ( int l = 0; l < faceRef->getBoundariesList().size(); l++ ) {
            /// ARENA: loop of the face; deleted with the solid.
            _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(l);
            /// ARENA: first half-edge of the loop; deleted with the solid.
            _PolyhedralBoundedSolidHalfEdge* startRef =
                loopRef != nullptr ? loopRef->getBoundaryStartHalfEdge() : nullptr;
            /// ARENA: half-edge of the loop; deleted with the solid.
            _PolyhedralBoundedSolidHalfEdge* halfEdgeRef = startRef;
            const int loopStart = (int)outCorners.size();
            while ( halfEdgeRef != nullptr ) {
                Corner corner;
                corner.position = halfEdgeRef->getStartingVertex()->getPosition();
                corner.vertex = 0;
                halfEdgeRef = halfEdgeRef->next();
                const bool last = halfEdgeRef == nullptr || halfEdgeRef == startRef;
                corner.next = last ? loopStart : (int)outCorners.size() + 1;
                outCorners.add(corner);
                if ( last ) {
                    break;
                }
            }
        }
        face.end = (int)outCorners.size();
        outFaces.add(face);
    }
}

bool PolyhedralDistanceField::describes(PolyhedralBoundedSolid& solid) const
{
    java::ArrayList<Corner> currentCorners;
    java::ArrayList<Face> currentFaces;
    collect(solid, currentCorners, currentFaces);
    if ( currentCorners.size() != corners.size() || currentFaces.size() != faces.size() ) {
        return false;
    }
    for ( long i = 0; i < faces.size(); i++ ) {
        if ( currentFaces.get(i).end != faces.get(i).end ) {
            return false;
        }
    }
    for ( long i = 0; i < corners.size(); i++ ) {
        if ( currentCorners.get(i).next != corners.get(i).next ||
             comparePositions(currentCorners.get(i).position, corners.get(i).position) != 0 ) {
            return false;
        }
    }
    return true;
}

void PolyhedralDistanceField::joinVertices()
{
    java::ArrayList<int> order;
    for ( int i = 0; i < corners.size(); i++ ) {
        order.add(i);
    }
    const java::ArrayList<Corner>& all = corners;
    order.sort([&all] (int a, int b) { return comparePositions(all.get(a).position, all.get(b).position); });
    for ( long i = 1; i < order.size(); i++ ) {
        const Corner& previous = corners.get(order.get(i - 1));
        Corner& corner = corners.get(order.get(i));
        corner.vertex = previous.vertex + (comparePositions(previous.position, corner.position) != 0 ? 1 : 0);
    }
}

/**
Normals of the faces, by the sum of the cross products along their loops. The
loops of the holes go the other way, so they only reduce the area.
@return false if the solid encloses no volume. If the volume is negative all the
faces look inwards, and they are turned
*/
bool PolyhedralDistanceField::orientFaces()
{
    double volume = 0;
    for ( long f = 0; f < faces.size(); f++ ) {
        Face& face = faces.get(f);
        Vector3Dd area(0, 0, 0);
        for ( int i = face.first; i < face.end; i++ ) {
            const Vector3Dd& start = corners.get(face.first).position;
            area = area.add(corners.get(i).position.subtract(start).crossProduct(
                corners.get(corners.get(i).next).position.subtract(start)));
        }
        const double length = area.length();
        face.normal = length > 0 ? area.multiply(1 / length) : Vector3Dd(0, 0, 0);
        if ( face.end > face.first ) {
            volume += corners.get(face.first).position.subtract(corners.get(0).position).dotProduct(area);
        }
    }
    turned = volume < 0;
    for ( long f = 0; f < faces.size() && turned; f++ ) {
        faces.get(f).normal = faces.get(f).normal.multiply(-1);
    }
    return java::Math::abs(volume) > VOLUME_TOLERANCE * size * size * size;
}

/**
Gives each edge the sum of the normals of its faces.
@return true if each edge is used as many times in one direction as in the
other: the surface has no border
*/
bool PolyhedralDistanceField::joinEdges()
{
    java::ArrayList<EdgeUse> uses;
    for ( int f = 0; f < faces.size(); f++ ) {
        for ( int i = faces.get(f).first; i < faces.get(f).end; i++ ) {
            const int from = corners.get(i).vertex;
            const int to = corners.get(corners.get(i).next).vertex;
            if ( from != to ) {
                const EdgeUse use = {java::Math::min(from, to), java::Math::max(from, to), i, f, from < to ? 1 : -1};
                uses.add(use);
            }
        }
    }
    uses.sort([] (const EdgeUse& a, const EdgeUse& b) { return a.low != b.low ? a.low - b.low : a.high - b.high; });
    bool balanced = true;
    for ( long first = 0; first < uses.size(); ) {
        Vector3Dd normal(0, 0, 0);
        int direction = 0;
        long end = first;
        for ( ; end < uses.size() && uses.get(end).low == uses.get(first).low &&
              uses.get(end).high == uses.get(first).high; end++ ) {
            normal = normal.add(faces.get(uses.get(end).face).normal);
            direction += uses.get(end).direction;
        }
        balanced = balanced && direction == 0;
        for ( ; first < end; first++ ) {
            corners.get(uses.get(first).corner).edgeNormal = normal;
        }
    }
    return balanced;
}

/**
Angle of a face at a corner, inside the face: more than half a turn in a concave
corner, and a complete one at the end of an edge that enters the face and returns
*/
double PolyhedralDistanceField::angleAt(int corner, const Vector3Dd& normal,
    const java::ArrayList<int>& previous) const
{
    const Corner& center = corners.get(corner);
    int before = previous.get(corner);
    while ( corners.get(before).vertex == center.vertex && before != corner ) {
        before = previous.get(before);
    }
    int after = center.next;
    while ( corners.get(after).vertex == center.vertex && after != corner ) {
        after = corners.get(after).next;
    }
    const Vector3Dd out = corners.get(after).position.subtract(center.position);
    const Vector3Dd in = corners.get(before).position.subtract(center.position);
    const double angle = java::Math::atan2(
        out.crossProduct(in).dotProduct(normal) * (turned ? -1 : 1), out.dotProduct(in));
    return angle > 0 ? angle : angle + 2 * java::Math::PI;
}

void PolyhedralDistanceField::weightVertices()
{
    java::ArrayList<int> previous;
    java::ArrayList<Vector3Dd> sums;
    for ( long i = 0; i < corners.size(); i++ ) {
        previous.add(0);
        sums.add(Vector3Dd(0, 0, 0)); // There are no more vertices than corners
    }
    for ( int i = 0; i < corners.size(); i++ ) {
        previous.set(corners.get(i).next, i);
    }
    for ( long f = 0; f < faces.size(); f++ ) {
        const Face& face = faces.get(f);
        for ( int i = face.first; i < face.end; i++ ) {
            // Equal consecutive corners are one: only the last one has an edge
            const int vertex = corners.get(i).vertex;
            if ( corners.get(corners.get(i).next).vertex != vertex ) {
                sums.set(vertex, sums.get(vertex).add(face.normal.multiply(angleAt(i, face.normal, previous))));
            }
        }
    }
    for ( long i = 0; i < corners.size(); i++ ) {
        corners.get(i).vertexNormal = sums.get(corners.get(i).vertex);
    }
}

/** @return true if no corner is over the plane of a face; false too if the test is too long */
bool PolyhedralDistanceField::computeConvexity() const
{
    if ( (double)faces.size() * (double)corners.size() > MAXIMUM_CONVEXITY_TESTS ) {
        return false;
    }
    for ( long f = 0; f < faces.size(); f++ ) {
        const Face& face = faces.get(f);
        for ( long i = 0; i < corners.size() && face.end > face.first; i++ ) {
            if ( corners.get(i).position.subtract(corners.get(face.first).position).dotProduct(face.normal) >
                 PLANE_TOLERANCE * size ) {
                return false;
            }
        }
    }
    return true;
}

void PolyhedralDistanceField::buildHierarchy()
{
    java::ArrayList<double> boxes;
    for ( long f = 0; f < faces.size(); f++ ) {
        for ( int side = 0; side < 2; side++ ) {
            for ( int axis = 0; axis < 3; axis++ ) {
                double limit = side == 0 ? java::Double::POSITIVE_INFINITY : java::Double::NEGATIVE_INFINITY;
                for ( int i = faces.get(f).first; i < faces.get(f).end; i++ ) {
                    const double value = component(corners.get(i).position, axis);
                    limit = side == 0 ? java::Math::min(limit, value) : java::Math::max(limit, value);
                }
                boxes.add(limit);
            }
        }
    }
    hierarchy.build(boxes);
}

double PolyhedralDistanceField::squaredDistanceToBox(const Vector3Dd& point, int node) const
{
    const java::ArrayList<double>& bounds = hierarchy.getNodeBounds();
    double squared = 0;
    for ( int axis = 0; axis < 3; axis++ ) {
        const double value = component(point, axis);
        const double beyond = java::Math::max(bounds.get(6L * node + axis) - value,
            java::Math::max(value - bounds.get(6L * node + 3 + axis), 0.0));
        squared += beyond * beyond;
    }
    return squared;
}

/**
@return true if the projection of the point on the plane of the face is in the
face: a line from it crosses the loops an odd number of times
*/
bool PolyhedralDistanceField::projectsInside(const Vector3Dd& point, const Face& face) const
{
    // The largest component of the normal is removed
    int axis = 0;
    for ( int other = 1; other < 3; other++ ) {
        if ( java::Math::abs(component(face.normal, other)) > java::Math::abs(component(face.normal, axis)) ) {
            axis = other;
        }
    }
    const int uAxis = (axis + 1) % 3;
    const int vAxis = (axis + 2) % 3;
    const double u = component(point, uAxis);
    const double v = component(point, vAxis);
    bool inside = false;
    for ( int i = face.first; i < face.end; i++ ) {
        const Vector3Dd& a = corners.get(i).position;
        const Vector3Dd& b = corners.get(corners.get(i).next).position;
        const double av = component(a, vAxis);
        const double bv = component(b, vAxis);
        if ( (av > v) != (bv > v) ) {
            const double au = component(a, uAxis);
            inside = inside != (u < au + (v - av) / (bv - av) * (component(b, uAxis) - au));
        }
    }
    return inside;
}

/** Changes the nearest point, if there is a nearer one in the face */
void PolyhedralDistanceField::measure(const Vector3Dd& point, const Face& face, Nearest& inoutNearest) const
{
    const double height = point.subtract(corners.get(face.first).position).dotProduct(face.normal);
    if ( height * height >= inoutNearest.squaredDistance ) {
        return;
    }
    if ( projectsInside(point.subtract(face.normal.multiply(height)), face) ) {
        inoutNearest.squaredDistance = height * height;
        inoutNearest.side = height;
        return;
    }
    for ( int i = face.first; i < face.end; i++ ) {
        const Corner& start = corners.get(i);
        const Corner& end = corners.get(start.next);
        const Vector3Dd edge = end.position.subtract(start.position);
        const Vector3Dd fromStart = point.subtract(start.position);
        const double projection = fromStart.dotProduct(edge);
        const double squaredLength = edge.dotProduct(edge);
        const bool atStart = projection <= 0;
        const bool atEnd = !atStart && projection >= squaredLength;
        const Vector3Dd offset = atStart ? fromStart : (atEnd ? point.subtract(end.position) :
            fromStart.subtract(edge.multiply(projection / squaredLength)));
        const double squared = offset.dotProduct(offset);
        if ( squared < inoutNearest.squaredDistance ) {
            inoutNearest.squaredDistance = squared;
            inoutNearest.side = offset.dotProduct(
                atStart ? start.vertexNormal : (atEnd ? end.vertexNormal : start.edgeNormal));
        }
    }
}

double PolyhedralDistanceField::signedDistance(const Vector3Dd& point) const
{
    if ( !closed ) {
        return java::Double::NaN;
    }
    Nearest nearest = {java::Double::POSITIVE_INFINITY, 0};
    int nodes[BinnedSahHierarchy::STACK_SIZE];
    double squares[BinnedSahHierarchy::STACK_SIZE];
    int count = 1;
    nodes[0] = 0;
    squares[0] = 0;
    while ( count > 0 ) {
        count--;
        const int node = nodes[count];
        if ( squares[count] >= nearest.squaredDistance ) {
            continue;
        }
        const int first = hierarchy.getLeftOrFirst(node);
        const int leafSize = hierarchy.getCount(node);
        for ( int i = 0; i < leafSize; i++ ) {
            measure(point, faces.get(hierarchy.getPrimitiveOrder().get(first + i)), nearest);
        }
        if ( leafSize == 0 ) {
            // The nearest child is taken first: it goes last
            const double left = squaredDistanceToBox(point, first);
            const double right = squaredDistanceToBox(point, first + 1);
            const int farChild = left <= right ? 1 : 0;
            nodes[count] = first + farChild;
            squares[count] = java::Math::max(left, right);
            nodes[count + 1] = first + 1 - farChild;
            squares[count + 1] = java::Math::min(left, right);
            count += 2;
        }
    }
    const double distance = java::Math::sqrt(nearest.squaredDistance);
    return nearest.side < 0 ? -distance : distance;
}

Vector3Dd PolyhedralDistanceField::normalAt(const Vector3Dd& point, const Vector3Dd& direction) const
{
    // The faces that are as near as the surface, with the error of a coordinate
    const double distance = java::Math::abs(signedDistance(point));
    const double reach = distance + 1e-6 * distance + 1e-12 * point.length();
    Vector3Dd best(0, 0, 0);
    double mostDirect = -1;
    int nodes[BinnedSahHierarchy::STACK_SIZE];
    int count = 1;
    nodes[0] = 0;
    while ( closed && count > 0 ) {
        const int node = nodes[--count];
        if ( squaredDistanceToBox(point, node) > reach * reach ) {
            continue;
        }
        const int first = hierarchy.getLeftOrFirst(node);
        const int leafSize = hierarchy.getCount(node);
        for ( int i = 0; i < leafSize; i++ ) {
            const Face& face = faces.get(hierarchy.getPrimitiveOrder().get(first + i));
            const double direct = java::Math::abs(face.normal.dotProduct(direction));
            if ( direct > mostDirect ) {
                Nearest nearest = {java::Double::POSITIVE_INFINITY, 0};
                measure(point, face, nearest);
                if ( nearest.squaredDistance <= reach * reach ) {
                    mostDirect = direct;
                    best = face.normal;
                }
            }
        }
        if ( leafSize == 0 ) {
            nodes[count++] = first;
            nodes[count++] = first + 1;
        }
    }
    return best;
}
