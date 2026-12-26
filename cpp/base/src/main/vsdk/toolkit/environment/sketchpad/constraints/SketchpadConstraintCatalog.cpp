#include <cstring>

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintCatalog.h"

typedef SketchpadConstraintType T;

static const char *const RATIOS = "1/3,1/2,1,2,3";

static const SketchpadConstraintDescriptor TABLE[] = {
    {T::INSTANCE_POINT, "instance_point", 043, 'T', "hih", 4, 2, 2, 1, "",
        "the point has in the instance the place of the reference point in its master"},
    {T::COLLINEAR, "collinear", 033, 'L', "ppp", 0, 1, 1, 1, "", "three points are on a line"},
    {T::EQUAL_DISTANCE, "equal_distance", 022, 'C', "ppp", 0, 1, 1, 1, "",
        "the first point is at the same distance of the other two"},
    {T::ERECT, "erect", 024, 'E', "4", 0, 1, 1, 2, "horizontal,vertical",
        "the thing is turned a multiple of 90 degrees"},
    {T::HORIZONTAL_OR_VERTICAL, "horizontal_or_vertical", 027, 'H', "pp", 0, 1, 1, 2, "horizontal,vertical",
        "two points have the same y (horizontal) or the same x (vertical)"},
    {T::PARALLEL_TO_THING, "parallel_to_thing", 030, 'I', "4pp", 0, 1, 1, 1, "",
        "the thing is parallel to the line of two points"},
    {T::LENGTH_RATIO, "length_ratio", 034, 'M', "pppp", 0, 1, 1, 5, RATIOS,
        "distance of points 1 and 2 = ratio x distance of points 3 and 4"},
    {T::SIZE_RATIO, "size_ratio", 042, 'S', "44", 0, 1, 1, 5, RATIOS,
        "size of the first thing = ratio x size of the second"},
    {T::SCALAR_DISTANCE, "scalar_distance", 023, 'D', "spp", 0, 1, 1, 1, "",
        "the number is the distance of two points, in inches"},
    {T::SCALAR_SIZE, "scalar_size", 021, 'B', "s4", 0, 1, 1, 1, "", "the number is the size of a thing, in inches"},
    {T::NATURAL_SIZE, "natural_size", 025, 'F', "i", 0, 1, 1, 1, "", "the instance has the size of its master"},
    {T::MIDPOINT, "midpoint", 047, 'X', "ppp", 0, 2, 2, 1, "", "the first point is the middle of the other two"},
    {T::ABSOLUTE_SIZE, "absolute_size", 06, '6', "4", 0, 1, 1, 6, "1/32,1/16,1/8,1/4,1/2,1",
        "the thing has a size in inches"},
    {T::PARALLEL_OR_PERPENDICULAR, "parallel_or_perpendicular", 037, 'P', "pppp", 0, 1, 1, 2,
        "parallel,perpendicular", "line of points 1 and 2 parallel or perpendicular to that of 3 and 4"},
    {T::NUMBER_GAP, "number_gap", 036, 'O', "p4", 0, 1, 1, 1, "",
        "the point leaves a gap for a number of five digits at the side of the thing"},
    {T::FIXED_DISTANCE, "fixed_distance", 046, 'W', "pp", 0, 1, 1, 1, "",
        "the distance of two points stays as in the last snapshot"},
    {T::DISTANCE_CHANGE, "distance_change", 050, 'Y', "spp", 6, 1, 1, 1, "",
        "the number is the change of a distance since the last snapshot"},
    {T::INSTANCE_POINT3, "instance_point3", 0, 'T', "qjq", 4, 3, 3, 1, "",
        "the 3D point has in the instance the place of the reference point in its master"},
    {T::FIXED_DISTANCE3, "fixed_distance3", 0, 'W', "qq", 0, 1, 1, 1, "",
        "the distance of two 3D points stays as in the last snapshot"},
    {T::EQUAL_LENGTH3, "equal_length3", 0, 'M', "qqqq", 0, 1, 1, 1, "",
        "distance of points 1 and 2 = distance of points 3 and 4"},
    {T::POINT_ON_LINE3, "point_on_line3", 0, 'L', "qqq", 0, 2, 3, 1, "", "the first point is on the line of the others"},
    {T::POINT_ON_PLANE3, "point_on_plane3", 0, 'N', "qqqq", 0, 1, 1, 1, "",
        "the first point is on the plane of the other three"},
    {T::PARALLEL_OR_PERPENDICULAR3, "parallel_or_perpendicular3", 0, 'P', "qqqq", 0, 2, 3, 2,
        "parallel,perpendicular", "line of points 1 and 2 parallel or perpendicular to that of 3 and 4"},
    {T::AXIS_ALIGNED3, "axis_aligned3", 0, 'H', "qq", 0, 1, 1, 3, "same_x,same_y,same_z",
        "two 3D points share a coordinate"},
    {T::SCALAR_DISTANCE3, "scalar_distance3", 0, 'D', "sqq", 0, 1, 1, 1, "",
        "the number is the distance of two 3D points"}
};

const SketchpadConstraintDescriptor &
SketchpadConstraintCatalog::get(int type)
{
    return TABLE[type];
}

int
SketchpadConstraintCatalog::find(const char *nameRef)
{
    for ( int i = 0; i < T::COUNT; i++ ) {
        const bool isGlyph = nameRef[0] == TABLE[i].glyph && nameRef[1] == '\0';
        if ( isGlyph || strcmp(TABLE[i].nameRef, nameRef) == 0 ) {
            return i;
        }
    }
    return -1;
}

int
SketchpadConstraintCatalog::getReferenceCount(int type)
{
    return static_cast<int>(strlen(TABLE[type].rolesRef));
}

bool
SketchpadConstraintCatalog::accepts(int type, int index, SketchpadEntityKind::Value kind)
{
    switch ( TABLE[type].rolesRef[index] ) {
      case 'p':
        return SketchpadEntityKind::isPoint(kind) || SketchpadEntityKind::isFourThing(kind);
      case 'h':
        return kind == SketchpadEntityKind::POINT;
      case 'i':
        return kind == SketchpadEntityKind::INSTANCE;
      case '4':
        return SketchpadEntityKind::isFourThing(kind);
      case 's':
        return kind == SketchpadEntityKind::SCALAR;
      case 'q':
        return kind == SketchpadEntityKind::POINT3;
      case 'j':
        return kind == SketchpadEntityKind::INSTANCE3;
      default:
        return false;
    }
}
