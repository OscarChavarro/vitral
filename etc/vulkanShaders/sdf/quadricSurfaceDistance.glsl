#ifndef QUADRIC_SURFACE_DISTANCE_GLSL
#define QUADRIC_SURFACE_DISTANCE_GLSL

#include "common/intervalArithmetic.glsl"
#include "geometry/quadricSurface.glsl"

real quadricSurfaceField(GeometryRecord g, rvec3 p)
{
    return quadricValue(g.number, p - readNumbers3(g.number + 10));
}

rvec3 quadricSurfaceFieldGradient(GeometryRecord g, rvec3 p)
{
    return quadricGradient(g.number, p - readNumbers3(g.number + 10));
}

// Bound of the norm of the constant matrix of second derivatives
real quadricCurvature(int n)
{
    rvec3 square = abs(readNumbers3(n));
    rvec3 mixed = abs(readNumbers3(n + 3));
    rvec3 rows = real(2.0) * square + rvec3(mixed.x + mixed.y, mixed.x + mixed.z, mixed.y + mixed.z);
    return min(max(rows.x, max(rows.y, rows.z)),
        sqrt(real(4.0) * dot(square, square) + real(2.0) * dot(mixed, mixed)));
}

rvec2 quadricSurfaceFieldBounds(GeometryRecord g, rvec3 center, real radius, real slope)
{
    real curvature = quadricCurvature(g.number);
    return rvec2(slope + radius * curvature, curvature);
}

// The r where |f| = |gradient| r + H r^2 / 2: the field is its own Taylor
// expansion of second order
real quadricSurfaceSignedDistance(GeometryRecord g, rvec3 p)
{
    real value = quadricSurfaceField(g, p);
    if ( value == real(0) ) return real(0);
    real slope = length(quadricSurfaceFieldGradient(g, p));
    return real(2.0) * value /
        (slope + sqrt(slope * slope + real(2.0) * quadricCurvature(g.number) * abs(value)));
}

int quadricSurfaceNearestElement(GeometryRecord g, rvec3 p)
{
    return 0;
}

IntervalVector quadricFromCenter(int n, IntervalVector p)
{
    rvec3 center = readNumbers3(n + 10);
    return IntervalVector(addToInterval(p.x, -center.x), addToInterval(p.y, -center.y),
        addToInterval(p.z, -center.z));
}

rvec2 quadricSurfaceEncloseField(GeometryRecord g, IntervalVector p)
{
    IntervalVector q = quadricFromCenter(g.number, p);
    rvec3 square = readNumbers3(g.number);
    rvec3 mixed = readNumbers3(g.number + 3);
    rvec3 linear = readNumbers3(g.number + 6);
    rvec2 value = addToInterval(scaleInterval(squareInterval(q.x), square.x), numbers[g.number + 9]);
    value = addIntervals(value, scaleInterval(squareInterval(q.y), square.y));
    value = addIntervals(value, scaleInterval(squareInterval(q.z), square.z));
    value = addIntervals(value, scaleInterval(multiplyIntervals(q.x, q.y), mixed.x));
    value = addIntervals(value, scaleInterval(multiplyIntervals(q.x, q.z), mixed.y));
    value = addIntervals(value, scaleInterval(multiplyIntervals(q.y, q.z), mixed.z));
    value = addIntervals(value, scaleInterval(q.x, linear.x));
    value = addIntervals(value, scaleInterval(q.y, linear.y));
    return addIntervals(value, scaleInterval(q.z, linear.z));
}

rvec2 quadricEncloseSlope(rvec2 a, real byA, rvec2 b, real byB, rvec2 c, real byC, real constant)
{
    return addToInterval(addIntervals(addIntervals(scaleInterval(a, byA), scaleInterval(b, byB)),
        scaleInterval(c, byC)), constant);
}

IntervalVector quadricSurfaceEncloseGradient(GeometryRecord g, IntervalVector p)
{
    IntervalVector q = quadricFromCenter(g.number, p);
    rvec3 square = real(2.0) * readNumbers3(g.number);
    rvec3 mixed = readNumbers3(g.number + 3);
    rvec3 linear = readNumbers3(g.number + 6);
    return IntervalVector(quadricEncloseSlope(q.x, square.x, q.y, mixed.x, q.z, mixed.y, linear.x),
        quadricEncloseSlope(q.y, square.y, q.x, mixed.x, q.z, mixed.z, linear.y),
        quadricEncloseSlope(q.z, square.z, q.x, mixed.y, q.y, mixed.z, linear.z));
}

// The slope is linear along a ray
rvec3 quadricSurfaceSampleSegment(GeometryRecord g, rvec3 o, rvec3 d, real t, real size)
{
    rvec3 first = o + t * d;
    rvec2 slopes = rvec2(dot(quadricSurfaceFieldGradient(g, first), d),
        dot(quadricSurfaceFieldGradient(g, o + (t + size) * d), d));
    return rvec3(quadricSurfaceField(g, first), min(slopes.x, slopes.y), max(slopes.x, slopes.y));
}

#endif
