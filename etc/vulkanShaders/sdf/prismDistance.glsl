#ifndef PRISM_DISTANCE_GLSL
#define PRISM_DISTANCE_GLSL

#include "geometry/prism.glsl"
#include "sdf/planarDistance.glsl"

real prismDistanceToWalls(GeometryRecord g, rvec2 p, out int wall)
{
    int count = integers[g.integer];
    real best = REAL_MAX;
    wall = PRISM_FIRST_WALL;
    rvec2 a = prismVertex(g.number, 0);
    for ( int i = 0; i < count; i++ ) {
        rvec2 b = prismVertex(g.number, i + 1 == count ? 0 : i + 1);
        real distance = distanceToSegment(p, a, b);
        if ( distance < best ) {
            best = distance;
            wall = PRISM_FIRST_WALL + i;
        }
        a = b;
    }
    return best;
}

real prismSignedDistance(GeometryRecord g, rvec3 p)
{
    int wall;
    real toWalls = prismDistanceToWalls(g, p.xy, wall);
    return sweptDistance(prismClassifyBase(g, p.xy) > 0 ? -toWalls : toWalls, p.z, numbers[g.number]);
}

int prismNearestElement(GeometryRecord g, rvec3 p)
{
    int wall;
    real toWalls = prismDistanceToWalls(g, p.xy, wall);
    real toBottom = abs(p.z);
    real toTop = abs(p.z - numbers[g.number]);
    if ( min(toBottom, toTop) >= toWalls ) return wall;
    return toTop < toBottom ? PRISM_TOP : PRISM_BOTTOM;
}

#endif
