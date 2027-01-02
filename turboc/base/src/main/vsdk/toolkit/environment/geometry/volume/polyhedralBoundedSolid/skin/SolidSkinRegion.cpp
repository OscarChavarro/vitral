#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinRegion.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/_PlanarContours.h"

double
SolidSkinRegion::getArea() const
{
    return _PlanarContours::areaOf(contours);
}
