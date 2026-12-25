#ifndef BLOB_GLSL
#define BLOB_GLSL

#include "common/polynomial.glsl"
#include "geometry/geometryTables.glsl"

// `BlobSolid`: where the sum of the densities s (1 - d^2 / r^2)^2 of its
// components, each one inside its radius r, exceeds a threshold.
// numbers: threshold, center of the blob (3), then for each component its
//     center (3), radius r and strength s
// integers: number of components, 1 if every point far away is inside
// The hierarchy, if there is one, is over the spheres of the components.
//
// The set of components that reach a point of the ray changes only where the
// ray enters or leaves one of their spheres. Between two of these distances
// the density is a quartic, whose powers are taken from the beginning of the
// interval: the terms are then of the size of the density itself.

const int BLOB_COMPONENT_SIZE = 5;
const int BLOB_MAXIMUM_STEPS = 4096;

struct BlobInterval {
    int count;    // Of components that reach it
    real end;     // Where the next sphere begins or ends
    rvec4 low;    // Density: coefficients of the powers 0 to 3
    real quartic; // and 4
};

// Adds a component to the interval that begins at s
void addBlobComponent(GeometryRecord g, int component, rvec3 q, rvec3 d, real s, inout BlobInterval interval)
{
    int number = g.number + 4 + BLOB_COMPONENT_SIZE * component;
    rvec3 v = readNumbers3(number) - q;
    real radius = numbers[number + 3];
    real nearest = dot(v, d);
    rvec3 offset = v - nearest * d;
    real halfChord = radius * radius - dot(offset, offset);
    if ( halfChord <= real(0) ) return;
    halfChord = sqrt(halfChord);
    if ( nearest + halfChord <= s ) return;
    if ( nearest - halfChord > s ) {
        interval.end = min(interval.end, nearest - halfChord);
        return;
    }
    interval.end = min(interval.end, nearest + halfChord);
    interval.count++;
    // 1 - d^2 / r^2 = a + b w + c w^2, at the distance s + w
    real toCenter = nearest - s;
    real c = real(-1.0) / (radius * radius);
    real a = (toCenter - halfChord) * (toCenter + halfChord) * c;
    real b = real(-2.0) * toCenter * c;
    real strength = numbers[number + 4];
    interval.low += strength * rvec4(a * a, real(2.0) * a * b, b * b + real(2.0) * a * c, real(2.0) * b * c);
    interval.quartic += strength * c * c;
}

BlobInterval findBlobInterval(GeometryRecord g, rvec3 q, rvec3 d, rvec3 inverse, real s, real end)
{
    BlobInterval interval;
    interval.count = 0;
    interval.end = end;
    interval.low = rvec4(0);
    interval.quartic = real(0);
    if ( g.node < 0 ) {
        for ( int i = 0; i < integers[g.integer]; i++ ) addBlobComponent(g, i, q, d, s, interval);
        return interval;
    }
    int stack[HIERARCHY_STACK_SIZE];
    int stackSize = 0;
    stack[stackSize++] = g.node;
    while ( stackSize > 0 ) {
        int node = stack[--stackSize];
        if ( enterNode(node, q, inverse, s, interval.end) == REAL_MAX ) continue;
        int first = hierarchyNodes[node].leftOrFirst;
        int count = hierarchyNodes[node].count;
        for ( int i = first; i < first + count; i++ ) addBlobComponent(g, i, q, d, s, interval);
        if ( count == 0 && stackSize + 2 <= HIERARCHY_STACK_SIZE ) {
            stack[stackSize++] = first;
            stack[stackSize++] = first + 1;
        }
    }
    return interval;
}

// Whether the density minus the threshold keeps its sign in (0, size): so do
// then its coefficients in the basis of Bernstein, which enclose it
bool isBlobIntervalFlat(rvec4 low, real quartic, real size)
{
    real c1 = low.y * size / real(4.0);
    real c2 = low.z * size * size / real(6.0);
    real c3 = low.w * size * size * size / real(4.0);
    real b0 = low.x;
    real b1 = b0 + c1;
    real b2 = b0 + real(2.0) * c1 + c2;
    real b3 = b0 + real(3.0) * (c1 + c2) + c3;
    real b4 = b0 + real(4.0) * (c1 + c3) + real(6.0) * c2 + quartic * size * size * size * size;
    return min(min(b0, b1), min(b2, min(b3, b4))) > real(0) || max(max(b0, b1), max(b2, max(b3, b4))) < real(0);
}

// Walks the ray from tMin: stops at the first crossing, which it returns in
// `first`, or adds all of them to the list. Returns whether tMin is inside.
bool walkBlob(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, bool addsCrossings, out real first)
{
    rvec3 v = readNumbers3(g.number + 1) - o;
    real origin = dot(v, d);
    rvec3 q = o + origin * d;
    rvec3 inverse = inverseDirection(d);
    real threshold = numbers[g.number];
    bool isFarInside = integers[g.integer + 1] != 0;
    bool startsInside = isFarInside;
    bool isInside = isFarInside;
    real s = tMin - origin;
    real last = tMax >= REAL_MAX ? REAL_MAX : tMax - origin;
    first = REAL_MAX;
    for ( int i = 0; i < BLOB_MAXIMUM_STEPS && s < last; i++ ) {
        BlobInterval interval = findBlobInterval(g, q, d, inverse, s, last);
        real size = interval.end - s;
        bool begins = interval.count == 0 ? isFarInside : interval.low.x > threshold;
        if ( i == 0 ) {
            startsInside = begins;
            isInside = begins;
        }
        else if ( begins != isInside ) {
            // The crossing is where two intervals meet, and the rounding took
            // it out of both
            isInside = begins;
            if ( addsCrossings ) addCrossing(max(s + origin, tMin), 0, isInside);
            else {
                first = s + origin;
                return startsInside;
            }
        }
        interval.low.x -= threshold;
        if ( interval.count > 0 && !isBlobIntervalFlat(interval.low, interval.quartic, size) ) {
            // With the sign of the field: negative inside
            for ( int k = 0; k < 4; k++ ) polynomialCoefficients[k] = -interval.low[k];
            polynomialCoefficients[4] = -interval.quartic;
            findPolynomialRoots(4, real(0), size, REAL_EPSILON * size, addsCrossings ? POLYNOMIAL_SIZE : 1);
            for ( int k = 0; k < polynomialRootCount; k++ ) {
                isInside = !isInside;
                real t = s + polynomialRoots[k] + origin;
                if ( addsCrossings ) addCrossing(max(t, tMin), 0, isInside);
                else {
                    first = t;
                    return startsInside;
                }
            }
        }
        s = interval.end;
    }
    return startsInside;
}

bool blobIntersectClosest(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    real t;
    walkBlob(g, o, d, tMin, tMax, false, t);
    if ( !(t > tMin && t < tMax) ) return false;
    hit.t = t;
    hit.element = 0;
    return true;
}

bool blobIntersectAny(GeometryRecord g, rvec3 o, rvec3 d, real tMin, real tMax)
{
    GeometryHit hit;
    return blobIntersectClosest(g, o, d, tMin, tMax, hit);
}

bool blobCollectCrossings(GeometryRecord g, rvec3 o, rvec3 d, real tMin)
{
    real first;
    return walkBlob(g, o, d, tMin, REAL_MAX, true, first);
}

// Gradient of the density, and the density in w
void addBlobDensity(GeometryRecord g, int component, rvec3 p, inout rvec4 density)
{
    int number = g.number + 4 + BLOB_COMPONENT_SIZE * component;
    rvec3 v = p - readNumbers3(number);
    real radius = numbers[number + 3];
    real falloff = real(1.0) - dot(v, v) / (radius * radius);
    if ( falloff <= real(0) ) return;
    real scaled = numbers[number + 4] * falloff;
    density += rvec4(real(-4.0) * scaled / (radius * radius) * v, scaled * falloff);
}

rvec4 blobDensity(GeometryRecord g, rvec3 p)
{
    rvec4 density = rvec4(0);
    if ( g.node < 0 ) {
        for ( int i = 0; i < integers[g.integer]; i++ ) addBlobDensity(g, i, p, density);
        return density;
    }
    int stack[HIERARCHY_STACK_SIZE];
    int stackSize = 0;
    stack[stackSize++] = g.node;
    while ( stackSize > 0 ) {
        int node = stack[--stackSize];
        if ( any(lessThan(p, rvec3(hierarchyNodes[node].minimum))) ||
             any(greaterThan(p, rvec3(hierarchyNodes[node].maximum))) ) continue;
        int first = hierarchyNodes[node].leftOrFirst;
        int count = hierarchyNodes[node].count;
        for ( int i = first; i < first + count; i++ ) addBlobDensity(g, i, p, density);
        if ( count == 0 && stackSize + 2 <= HIERARCHY_STACK_SIZE ) {
            stack[stackSize++] = first;
            stack[stackSize++] = first + 1;
        }
    }
    return density;
}

int blobClassify(GeometryRecord g, rvec3 p)
{
    return classifySign(numbers[g.number] - blobDensity(g, p).w);
}

void blobSurfaceDetail(GeometryRecord g, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    // `ImplicitSolid` gives neither tangent nor texture coordinates
    rvec3 gradient = -blobDensity(g, o + hit.t * d).xyz;
    real size = length(gradient);
    detail.normal = size > real(0) ? gradient / size : rvec3(0);
}

#endif
