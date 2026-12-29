#ifndef BLOB_DISTANCE_GLSL
#define BLOB_DISTANCE_GLSL

#include "common/intervalArithmetic.glsl"
#include "geometry/blob.glsl"
#include "sdf/lipschitzDistance.glsl"

real blobField(GeometryRecord g, rvec3 p)
{
    return numbers[g.number] - blobDensity(g, p).w;
}

rvec3 blobFieldGradient(GeometryRecord g, rvec3 p)
{
    return -blobDensity(g, p).xyz;
}

// The sums of `BlobSolid::lipschitzConstant` and `gradientLipschitzConstant`
rvec2 blobFieldBounds(GeometryRecord g, rvec3 center, real radius, real slope)
{
    rvec2 sum = rvec2(0);
    for ( int i = 0; i < integers[g.integer]; i++ ) {
        int number = g.number + 4 + BLOB_COMPONENT_SIZE * i;
        real reach = numbers[number + 3];
        real distance = length(center - readNumbers3(number));
        real nearest = max(real(0), distance - radius);
        if ( nearest >= reach ) continue;
        real scale = real(4.0) * abs(numbers[number + 4]) / (reach * reach);
        // Where the slope of a component has its maximum
        real steepest = min(distance + radius, max(nearest, reach * real(0.57735026918962576LF)));
        sum.x += scale * steepest * (real(1.0) - steepest * steepest / (reach * reach));
        real first = nearest * nearest / (reach * reach);
        real farthest = distance + radius;
        real last = min(real(1.0), farthest * farthest / (reach * reach));
        sum.y += scale * max(real(1.0) - first,
            max(abs(real(1.0) - real(3.0) * first), abs(real(1.0) - real(3.0) * last)));
    }
    return rvec2(min(sum.x, slope + radius * sum.y), sum.y);
}

DEFINE_FIELD_DISTANCE(blob)

int blobNearestElement(GeometryRecord g, rvec3 p)
{
    return 0;
}

// From the center of a component, and in `falloff` 1 - min(q, 1), with q the
// squared distance relative to its radius
IntervalVector blobFromComponent(int number, IntervalVector p, out rvec2 falloff)
{
    rvec3 center = readNumbers3(number);
    real reach = numbers[number + 3];
    IntervalVector v = IntervalVector(addToInterval(p.x, -center.x), addToInterval(p.y, -center.y),
        addToInterval(p.z, -center.z));
    rvec2 q = scaleInterval(addIntervals(addIntervals(squareInterval(v.x), squareInterval(v.y)),
        squareInterval(v.z)), real(1.0) / (reach * reach));
    // The factor was rounded too
    q = clamp(widenInterval(q.x, q.y), rvec2(0), rvec2(1.0));
    falloff = max(addToInterval(-q.yx, real(1.0)), rvec2(0));
    if ( q.x >= real(1.0) ) falloff = rvec2(0);
    return v;
}

rvec2 blobEncloseField(GeometryRecord g, IntervalVector p)
{
    rvec2 result = rvec2(numbers[g.number]);
    for ( int i = 0; i < integers[g.integer]; i++ ) {
        int number = g.number + 4 + BLOB_COMPONENT_SIZE * i;
        rvec2 falloff;
        blobFromComponent(number, p, falloff);
        if ( falloff.y > real(0) ) {
            result = addIntervals(result, scaleInterval(squareInterval(falloff), -numbers[number + 4]));
        }
    }
    return result;
}

IntervalVector blobEncloseGradient(GeometryRecord g, IntervalVector p)
{
    IntervalVector result = IntervalVector(rvec2(0), rvec2(0), rvec2(0));
    for ( int i = 0; i < integers[g.integer]; i++ ) {
        int number = g.number + 4 + BLOB_COMPONENT_SIZE * i;
        rvec2 falloff;
        IntervalVector v = blobFromComponent(number, p, falloff);
        if ( falloff.y <= real(0) ) continue;
        real reach = numbers[number + 3];
        rvec2 scale = scaleInterval(falloff, real(4.0) * numbers[number + 4] / (reach * reach));
        scale = widenInterval(scale.x, scale.y);
        result.x = addIntervals(result.x, multiplyIntervals(scale, v.x));
        result.y = addIntervals(result.y, multiplyIntervals(scale, v.y));
        result.z = addIntervals(result.z, multiplyIntervals(scale, v.z));
    }
    return result;
}

// `BlobSolid::sampleSegment`: the slope of each component is the product of its
// falloff and of a linear function, both with known limits in the segment
rvec3 blobSampleSegment(GeometryRecord g, rvec3 o, rvec3 d, real t, real size)
{
    rvec3 p = o + t * d;
    real squaredSpeed = dot(d, d);
    rvec3 result = rvec3(numbers[g.number], real(0), real(0));
    for ( int i = 0; i < integers[g.integer]; i++ ) {
        int number = g.number + 4 + BLOB_COMPONENT_SIZE * i;
        real strength = numbers[number + 4];
        real squaredReach = numbers[number + 3] * numbers[number + 3];
        rvec3 v = p - readNumbers3(number);
        real firstM = dot(v, d);
        real lastM = firstM + squaredSpeed * size;
        real firstQ = dot(v, v) / squaredReach;
        real lastQ = firstQ + size * (firstM + lastM) / squaredReach;
        real nearestQ = firstM < real(0) && lastM > real(0) ?
            max(real(0), firstQ - firstM * firstM / (squaredSpeed * squaredReach)) : min(firstQ, lastQ);
        if ( nearestQ >= real(1.0) ) continue;
        real largest = real(1.0) - nearestQ;
        real smallest = max(real(0), real(1.0) - max(firstQ, lastQ));
        real falloff = max(real(0), real(1.0) - firstQ);
        real scale = real(4.0) * strength / squaredReach;
        real low = scale * firstM * (firstM < real(0) ? largest : smallest);
        real high = scale * lastM * (lastM > real(0) ? largest : smallest);
        result += rvec3(-strength * falloff * falloff, min(low, high), max(low, high));
    }
    return result;
}

#endif
