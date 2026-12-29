#ifndef SPHERE_DISTANCE_GLSL
#define SPHERE_DISTANCE_GLSL

#include "common/intervalArithmetic.glsl"
#include "geometry/sphere.glsl"

real sphereSignedDistance(GeometryRecord g, rvec3 p)
{
    return length(p) - numbers[g.number];
}

int sphereNearestElement(GeometryRecord g, rvec3 p)
{
    return 0;
}

real sphereField(GeometryRecord g, rvec3 p)
{
    real radius = numbers[g.number];
    return dot(p, p) - radius * radius;
}

rvec3 sphereFieldGradient(GeometryRecord g, rvec3 p)
{
    return real(2.0) * p;
}

rvec2 sphereFieldBounds(GeometryRecord g, rvec3 center, real radius, real slope)
{
    return rvec2(real(2.0) * (length(center) + radius), real(2.0));
}

rvec2 sphereEncloseField(GeometryRecord g, IntervalVector p)
{
    rvec2 squares = addIntervals(addIntervals(squareInterval(p.x), squareInterval(p.y)), squareInterval(p.z));
    return addIntervals(squares, -squareInterval(rvec2(numbers[g.number])).yx);
}

IntervalVector sphereEncloseGradient(GeometryRecord g, IntervalVector p)
{
    return IntervalVector(real(2.0) * p.x, real(2.0) * p.y, real(2.0) * p.z);
}

// The distance, whose slope is the cosine between the ray and the radius: it
// only grows along the ray ([GALI2020], section 4.1)
rvec3 sphereSampleSegment(GeometryRecord g, rvec3 o, rvec3 d, real t, real size)
{
    rvec3 first = o + t * d;
    rvec3 last = o + (t + size) * d;
    rvec2 distances = rvec2(length(first), length(last));
    real speed = length(d);
    return rvec3(distances.x - numbers[g.number], distances.x > real(0) ? dot(first, d) / distances.x : -speed,
        distances.y > real(0) ? dot(last, d) / distances.y : speed);
}

#endif
