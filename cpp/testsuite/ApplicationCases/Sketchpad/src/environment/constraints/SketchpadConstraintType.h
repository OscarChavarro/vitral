#ifndef __SKETCHPAD_CONSTRAINT_TYPE__
#define __SKETCHPAD_CONSTRAINT_TYPE__

/**
Atomic constraints: the 17 of appendix A of the thesis (SUTHERLAND_1963) and
those of the 3D drawings (a synthesis of this program, not attributed to
Johnson). See `SketchpadConstraintCatalog`.
*/
class SketchpadConstraintType {
  public:
    enum Value {
        INSTANCE_POINT = 0,
        COLLINEAR,
        EQUAL_DISTANCE,
        ERECT,
        HORIZONTAL_OR_VERTICAL,
        PARALLEL_TO_THING,
        LENGTH_RATIO,
        SIZE_RATIO,
        SCALAR_DISTANCE,
        SCALAR_SIZE,
        NATURAL_SIZE,
        MIDPOINT,
        ABSOLUTE_SIZE,
        PARALLEL_OR_PERPENDICULAR,
        NUMBER_GAP,
        FIXED_DISTANCE,
        DISTANCE_CHANGE,
        INSTANCE_POINT3,
        FIXED_DISTANCE3,
        EQUAL_LENGTH3,
        POINT_ON_LINE3,
        POINT_ON_PLANE3,
        PARALLEL_OR_PERPENDICULAR3,
        AXIS_ALIGNED3,
        SCALAR_DISTANCE3,
        COUNT
    };
};

#endif
