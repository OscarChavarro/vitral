#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinPlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSurfaceClaim.h"

SolidSurfaceClaim::SolidSurfaceClaim(const ArrayList<Vector3Dd> &outline, int slot, int order):
    slot(slot), order(order)
{
    contours.add(outline);
    normal = SolidSkinPlane::normalOf(outline);
}
