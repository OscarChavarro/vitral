#ifndef HEIGHT_FIELD_DISTANCE_GLSL
#define HEIGHT_FIELD_DISTANCE_GLSL

#include "geometry/heightField.glsl"
#include "sdf/boxDistance.glsl"

// Vertical distance to the surface at the nearest column of the box
real heightOverField(GeometryRecord g, rvec3 p, out int element)
{
    rvec2 column = clamp(rvec2(p.x, p.z), rvec2(numbers[g.number], numbers[g.number + 2]),
        rvec2(numbers[g.number + 3], numbers[g.number + 5]));
    ivec2 cell = clamp(ivec2(floor(column)), ivec2(0),
        ivec2(integers[g.integer], integers[g.integer + 1]) - 1);
    rvec2 inCell = column - rvec2(cell);
    bool isSecond = inCell.x + inCell.y > real(1.0);
    rvec3 triangle = fieldTriangle(g, cell, isSecond);
    element = fieldElement(g, cell, isSecond);
    return p.y - triangle.z - dot(isSecond ? inCell - real(1.0) : inCell, triangle.xy);
}

// The height divided by its Lipschitz constant ([HART1996a], theorem 1),
// intersected with the box (theorem 3), as `HeightFieldSolid`
real heightFieldSignedDistance(GeometryRecord g, rvec3 p)
{
    int element;
    real height = heightOverField(g, p, element);
    real slope = numbers[g.number + integers[g.integer + 3 + 2 * integers[g.integer + 2]]];
    return max(height / sqrt(real(1.0) + slope * slope), boxSignedDistance(g, p));
}

int heightFieldNearestElement(GeometryRecord g, rvec3 p)
{
    int element;
    real height = abs(heightOverField(g, p, element));
    real toFace;
    int face = nearestBoxFace(readNumbers3(g.number), readNumbers3(g.number + 3), p, toFace);
    return toFace < height ? face : element;
}

#endif
