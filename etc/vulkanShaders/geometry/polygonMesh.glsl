#ifndef POLYGON_MESH_GLSL
#define POLYGON_MESH_GLSL

#include "geometry/geometryTables.glsl"

// Planar polygons of any number of sides, convex or not, with holes:
// `PolygonMesh`, `ExtrusionSurface`, `PolyhedralBoundedSolid` and `Polygon2D`.
//
// integers: number of faces n, POLYGON_NORMALS and POLYGON_COORDINATES bits
//     of the attributes that the vertices have; then the face of each position
//     of the leaves of the hierarchy; then for each face: place of its loops
//     (from the first integer of the geometry), number of loops, coordinate
//     that its projection drops. Loop: rule, first number of its vertices (from
//     the first one of the geometry), number of vertices
// numbers: for each face: normal, a point of its plane, tolerance; then the
//     vertices: position from the point of the face, normal, u, v
// element: the face
//
// Loops are read in order, and each one that contains the point applies its
// rule: POLYGON_EMPTY and POLYGON_FULL give the new state, and POLYGON_PARITY
// changes it.

const int POLYGON_HEADER_SIZE = 2;
const int POLYGON_FACE_INTEGERS = 3;
const int POLYGON_FACE_NUMBERS = 7;
const int POLYGON_LOOP_SIZE = 3;
const int POLYGON_VERTEX_SIZE = 8;
const int POLYGON_NORMALS = 1;
const int POLYGON_COORDINATES = 2;
const int POLYGON_EMPTY = 0;
const int POLYGON_FULL = 1;
const int POLYGON_PARITY = 2;

// p: on the plane of the face, from its point
bool polygonContains(GeometryRecord g, int face, rvec3 p, real tolerance)
{
    int data = g.integer + POLYGON_HEADER_SIZE + integers[g.integer] + POLYGON_FACE_INTEGERS * face;
    int loop = g.integer + integers[data];
    int loopEnd = loop + POLYGON_LOOP_SIZE * integers[data + 1];
    int dropped = integers[data + 2];
    int x = dropped == 0 ? 1 : 0;
    int y = dropped == 2 ? 1 : 2;
    rvec2 q = rvec2(p[x], p[y]);
    real squaredTolerance = tolerance * tolerance;
    bool inside = false;
    for ( ; loop < loopEnd; loop += POLYGON_LOOP_SIZE ) {
        int vertex = g.number + integers[loop + 1];
        int count = integers[loop + 2];
        int last = vertex + POLYGON_VERTEX_SIZE * (count - 1);
        rvec2 b = rvec2(numbers[last + x], numbers[last + y]);
        bool insideLoop = false;
        for ( int i = 0; i < count; i++, vertex += POLYGON_VERTEX_SIZE ) {
            rvec2 a = rvec2(numbers[vertex + x], numbers[vertex + y]);
            rvec2 edge = b - a;
            rvec2 r = q - a;
            // On the border: included, so that neighbouring faces leave no gap
            real squaredLength = dot(edge, edge);
            real s = squaredLength > real(0) ? clamp(dot(r, edge) / squaredLength, real(0), real(1)) : real(0);
            rvec2 away = r - s * edge;
            if ( dot(away, away) <= squaredTolerance ) return true;
            if ( (a.y > q.y) != (b.y > q.y) && r.x < edge.x * r.y / edge.y ) insideLoop = !insideLoop;
            b = a;
        }
        if ( insideLoop ) {
            int rule = integers[loop];
            inside = rule == POLYGON_PARITY ? !inside : rule == POLYGON_FULL;
        }
    }
    return inside;
}

bool polygonIntersect(GeometryRecord g, int face, rvec3 o, rvec3 d, real tMin, real tMax, out real t)
{
    int data = g.number + POLYGON_FACE_NUMBERS * face;
    rvec3 normal = readNumbers3(data);
    real denominator = dot(normal, d);
    t = real(0);
    if ( denominator == real(0) ) return false;
    rvec3 s = readNumbers3(data + 3) - o;
    t = dot(normal, s) / denominator;
    if ( !(t > tMin && t <= tMax) ) return false;
    // The rounding of the hit point is added to the tolerance of the class
    return polygonContains(g, face, t * d - s,
        numbers[data + 6] + real(2.0) * REAL_EPSILON * (t + abs(s.x) + abs(s.y) + abs(s.z)));
}

bool polygonMeshTraverse(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, bool anyHit,
    inout GeometryHit hit)
{
    int stack[HIERARCHY_STACK_SIZE];
    int stackSize = 0;
    int node = g.node;
    rvec3 inverse = inverseDirection(d);
    real best = tMax;
    bool found = false;
    if ( integers[g.integer] == 0 || enterNode(node, o, inverse, tMin, best) == REAL_MAX ) return false;
    while ( true ) {
        int count = hierarchyNodes[node].count;
        int first = hierarchyNodes[node].leftOrFirst;
        if ( count > 0 ) {
            for ( int i = first; i < first + count; i++ ) {
                int face = integers[g.integer + POLYGON_HEADER_SIZE + i];
                real t;
                if ( !polygonIntersect(g, face, o, d, tMin, best, t) ) continue;
                if ( t < best || (found && face < hit.element) ) {
                    if ( anyHit ) return true;
                    found = true;
                    best = t;
                    hit.t = t;
                    hit.element = face;
                }
            }
        }
        else {
            real a = enterNode(first, o, inverse, tMin, best);
            real b = enterNode(first + 1, o, inverse, tMin, best);
            int near = b < a ? first + 1 : first;
            if ( min(a, b) < REAL_MAX ) {
                if ( max(a, b) < REAL_MAX && stackSize < HIERARCHY_STACK_SIZE ) stack[stackSize++] = 2 * first + 1 - near;
                node = near;
                continue;
            }
        }
        do {
            if ( stackSize == 0 ) return found;
            node = stack[--stackSize];
        } while ( enterNode(node, o, inverse, tMin, best) == REAL_MAX );
    }
    return found;
}

bool polygonMeshIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    return polygonMeshTraverse(g, o, d, tMin, tMax, false, hit);
}

bool polygonMeshIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    GeometryHit hit;
    return polygonMeshTraverse(g, o, d, tMin, tMax, true, hit);
}

// Normal and texture coordinates of a vertex, each one with a weight
void addPolygonVertex(int vertex, real weight, inout rvec3 normal, inout rvec2 coordinates)
{
    normal += weight * readNumbers3(vertex + 3);
    coordinates += weight * rvec2(numbers[vertex + 6], numbers[vertex + 7]);
}

// Mean value coordinates [HORM2006] of p on the only loop of a face: the
// weight of vertex i is (tan(a/2) + tan(b/2)) / r, with a and b the signed
// angles that its two edges span from p, and r its distance to p
void interpolatePolygon(int vertices, int count, rvec3 p, rvec3 faceNormal, out rvec3 normal, out rvec2 coordinates)
{
    normal = rvec3(0);
    coordinates = rvec2(0);
    real total = real(0);
    int current = vertices + POLYGON_VERTEX_SIZE * (count - 1);
    rvec3 a = readNumbers3(current) - p;
    real ra = length(a);
    real previousTangent = real(0);
    // Edge i goes from vertex i - 1 (a) to vertex i (b)
    for ( int i = 0; i <= count; i++ ) {
        int next = vertices + POLYGON_VERTEX_SIZE * (i % count);
        rvec3 b = readNumbers3(next) - p;
        real rb = length(b);
        real product = ra * rb;
        real twiceArea = dot(cross(a, b), faceNormal);
        real cosine = dot(a, b);
        if ( product == real(0) || (cosine < real(0) && abs(twiceArea) <= real(4.0) * REAL_EPSILON * product) ) {
            // On the edge, or on one of its vertices
            real size = ra + rb;
            normal = rvec3(0);
            coordinates = rvec2(0);
            addPolygonVertex(current, size > real(0) ? rb / size : real(1.0), normal, coordinates);
            addPolygonVertex(next, size > real(0) ? ra / size : real(0), normal, coordinates);
            return;
        }
        real tangent = cosine > real(0) ? twiceArea / (product + cosine) : (product - cosine) / twiceArea;
        if ( i > 0 ) {
            real weight = (previousTangent + tangent) / ra;
            addPolygonVertex(current, weight, normal, coordinates);
            total += weight;
        }
        previousTangent = tangent;
        current = next;
        a = b;
        ra = rb;
    }
    normal /= total;
    coordinates /= total;
}

void polygonMeshSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    int data = g.number + POLYGON_FACE_NUMBERS * hit.element;
    int attributes = integers[g.integer + 1];
    detail.normal = readNumbers3(data);
    if ( attributes == 0 ) return;
    int loop = g.integer + integers[g.integer + POLYGON_HEADER_SIZE + integers[g.integer] +
        POLYGON_FACE_INTEGERS * hit.element];
    rvec3 normal;
    rvec2 coordinates;
    interpolatePolygon(g.number + integers[loop + 1], integers[loop + 2],
        hit.t * d - (readNumbers3(data + 3) - o), detail.normal, normal, coordinates);
    if ( (attributes & POLYGON_NORMALS) != 0 && dot(normal, normal) > real(0) ) detail.normal = normalize(normal);
    if ( (attributes & POLYGON_COORDINATES) != 0 ) {
        detail.u = coordinates.x;
        detail.v = coordinates.y;
    }
}

#endif
