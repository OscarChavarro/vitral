#ifndef POLYHEDRAL_DISTANCE_GLSL
#define POLYHEDRAL_DISTANCE_GLSL

#include "geometry/geometryTables.glsl"

// `PolyhedralDistanceField`: distance to the nearest point of the faces, with
// the side given by its angle weighted pseudonormal ([BAER2005], equations 3
// and 5).
// integers: place of the corners (from the first integer of the geometry);
//     then for each face, in the order of the leaves of the hierarchy, its
//     first corner and the one after the last; then for each corner the next
//     one of its loop
// numbers: place of the corners (from the first number of the geometry); then
//     the unit normal of each face; then for each corner its position, the
//     pseudonormal of the edge that begins there and that of the vertex
// The leaves of the hierarchy are ranges of faces.

const int POLYHEDRAL_CORNER_SIZE = 9;

#ifdef DOUBLE_PRECISION
const real POLYHEDRAL_COORDINATE_ERROR = 1.0e-12LF;
#else
const real POLYHEDRAL_COORDINATE_ERROR = 1.0e-6;
#endif

int polyhedralCorner(GeometryRecord g, int corner)
{
    return g.number + int(numbers[g.number]) + POLYHEDRAL_CORNER_SIZE * corner;
}

real squaredDistanceToNode(rvec3 p, int node)
{
    rvec3 beyond = max(max(rvec3(hierarchyNodes[node].minimum) - p, p - rvec3(hierarchyNodes[node].maximum)),
        rvec3(0));
    return dot(beyond, beyond);
}

// Whether the projection of the point is in the face: a line from it crosses
// the loops an odd number of times
bool projectsInsideFace(GeometryRecord g, int first, int end, rvec3 normal, rvec3 p)
{
    rvec3 a = abs(normal);
    int axis = a.y > a.x ? 1 : 0;
    if ( a.z > a[axis] ) axis = 2;
    int uAxis = (axis + 1) % 3;
    int vAxis = (axis + 2) % 3;
    int nextTable = g.integer + integers[g.integer];
    bool isInside = false;
    for ( int i = first; i < end; i++ ) {
        int start = polyhedralCorner(g, i);
        int stop = polyhedralCorner(g, integers[nextTable + i]);
        real av = numbers[start + vAxis];
        real bv = numbers[stop + vAxis];
        if ( (av > p[vAxis]) != (bv > p[vAxis]) ) {
            real au = numbers[start + uAxis];
            real u = au + (p[vAxis] - av) / (bv - av) * (numbers[stop + uAxis] - au);
            if ( p[uAxis] < u ) isInside = !isInside;
        }
    }
    return isInside;
}

// nearest: squared distance, and a number with the sign of the side
void measureFace(GeometryRecord g, int face, rvec3 p, inout rvec2 nearest)
{
    int first = integers[g.integer + 1 + 2 * face];
    int end = integers[g.integer + 2 + 2 * face];
    if ( first >= end ) return;
    rvec3 normal = readNumbers3(g.number + 1 + 3 * face);
    real height = dot(p - readNumbers3(polyhedralCorner(g, first)), normal);
    if ( height * height >= nearest.x ) return;
    if ( projectsInsideFace(g, first, end, normal, p - height * normal) ) {
        nearest = rvec2(height * height, height);
        return;
    }
    int nextTable = g.integer + integers[g.integer];
    for ( int i = first; i < end; i++ ) {
        int start = polyhedralCorner(g, i);
        int stop = polyhedralCorner(g, integers[nextTable + i]);
        rvec3 edge = readNumbers3(stop) - readNumbers3(start);
        rvec3 offset = p - readNumbers3(start);
        real projection = dot(offset, edge);
        real squaredLength = dot(edge, edge);
        int pseudonormal = start + 3;
        if ( projection <= real(0) ) pseudonormal = start + 6;
        else if ( projection >= squaredLength ) {
            offset = p - readNumbers3(stop);
            pseudonormal = stop + 6;
        }
        else offset -= projection / squaredLength * edge;
        real squared = dot(offset, offset);
        if ( squared < nearest.x ) nearest = rvec2(squared, dot(offset, readNumbers3(pseudonormal)));
    }
}

real polyhedralDistanceSignedDistance(GeometryRecord g, rvec3 p)
{
    rvec2 nearest = rvec2(REAL_MAX, 0);
    int stack[HIERARCHY_STACK_SIZE];
    real squares[HIERARCHY_STACK_SIZE];
    int stackSize = 1;
    stack[0] = g.node;
    squares[0] = real(0);
    while ( stackSize > 0 ) {
        stackSize--;
        if ( squares[stackSize] >= nearest.x ) continue;
        int node = stack[stackSize];
        int first = hierarchyNodes[node].leftOrFirst;
        int count = hierarchyNodes[node].count;
        for ( int i = first; i < first + count; i++ ) measureFace(g, i, p, nearest);
        if ( count == 0 && stackSize + 2 <= HIERARCHY_STACK_SIZE ) {
            // The nearest child is taken first: it goes last
            real left = squaredDistanceToNode(p, first);
            real right = squaredDistanceToNode(p, first + 1);
            int far = left <= right ? first + 1 : first;
            stack[stackSize] = far;
            squares[stackSize++] = max(left, right);
            stack[stackSize] = 2 * first + 1 - far;
            squares[stackSize++] = min(left, right);
        }
    }
    real distance = sqrt(nearest.x);
    return nearest.y < real(0) ? -distance : distance;
}

int polyhedralDistanceNearestElement(GeometryRecord g, rvec3 p)
{
    return 0;
}

// The normal of the nearest face; at an edge, that of the face that the ray
// crosses less tangentially. The faces are planes: no texture coordinates.
void polyhedralDistanceSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit,
    inout SurfaceDetail detail)
{
    rvec3 p = o + hit.t * d;
    // The faces that are as near as the surface, with the error of a coordinate
    real reach = abs(polyhedralDistanceSignedDistance(g, p));
    reach += real(1.0e-6LF) * reach + POLYHEDRAL_COORDINATE_ERROR * length(p);
    real mostDirect = real(-1.0);
    int stack[HIERARCHY_STACK_SIZE];
    int stackSize = 1;
    stack[0] = g.node;
    while ( stackSize > 0 ) {
        int node = stack[--stackSize];
        if ( squaredDistanceToNode(p, node) > reach * reach ) continue;
        int first = hierarchyNodes[node].leftOrFirst;
        int count = hierarchyNodes[node].count;
        for ( int i = first; i < first + count; i++ ) {
            rvec3 normal = readNumbers3(g.number + 1 + 3 * i);
            real direct = abs(dot(normal, d));
            if ( direct <= mostDirect ) continue;
            rvec2 nearest = rvec2(REAL_MAX, 0);
            measureFace(g, i, p, nearest);
            if ( nearest.x <= reach * reach ) {
                mostDirect = direct;
                detail.normal = normal;
            }
        }
        if ( count == 0 && stackSize + 2 <= HIERARCHY_STACK_SIZE ) {
            stack[stackSize++] = first;
            stack[stackSize++] = first + 1;
        }
    }
}

#endif
