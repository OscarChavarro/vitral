#ifndef BOX_DISTANCE_GLSL
#define BOX_DISTANCE_GLSL

#include "geometry/box.glsl"

// The Euclidean distance, as `Box`. [REIN2011], section 3.3, uses the maximum
// metric instead, whose value around the edges is smaller: more steps.
real boxDistance(rvec3 minimum, rvec3 maximum, rvec3 p)
{
    rvec3 beyond = max(minimum - p, p - maximum);
    real farthest = max(beyond.x, max(beyond.y, beyond.z));
    return farthest <= real(0) ? farthest : length(max(beyond, rvec3(0)));
}

real boxSignedDistance(GeometryRecord g, rvec3 p)
{
    return boxDistance(readNumbers3(g.number), readNumbers3(g.number + 3), p);
}

// The face whose plane is nearest, in the order of `Box::classifyHitPlane`
int nearestBoxFace(rvec3 minimum, rvec3 maximum, rvec3 p, out real distance)
{
    rvec3 above = abs(p - maximum);
    rvec3 below = abs(p - minimum);
    int face = 0;
    distance = REAL_MAX;
    for ( int axis = 2; axis >= 0; axis-- ) {
        if ( above[axis] < distance ) {
            distance = above[axis];
            face = boxFace(axis, true);
        }
        if ( below[axis] < distance ) {
            distance = below[axis];
            face = boxFace(axis, false);
        }
    }
    return face;
}

int boxNearestElement(GeometryRecord g, rvec3 p)
{
    real distance;
    return nearestBoxFace(readNumbers3(g.number), readNumbers3(g.number + 3), p, distance);
}

#endif
