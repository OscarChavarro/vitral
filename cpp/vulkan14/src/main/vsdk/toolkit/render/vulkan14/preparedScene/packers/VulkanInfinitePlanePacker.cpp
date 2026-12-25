#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanInfinitePlanePacker.h"

bool
VulkanInfinitePlanePacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const PlanarHalfSpace *halfSpace = dynamic_cast<const PlanarHalfSpace *>(&geometry);
    const InfinitePlane *plane = dynamic_cast<const InfinitePlane *>(&geometry);
    if (halfSpace == nullptr && plane == nullptr) {
        return false;
    }
    tables.beginGeometry(VulkanGeometryType::INFINITE_PLANE);
    tables.addNumber(plane != nullptr ? plane->getA() : halfSpace->getA());
    tables.addNumber(plane != nullptr ? plane->getB() : halfSpace->getB());
    tables.addNumber(plane != nullptr ? plane->getC() : halfSpace->getC());
    tables.addNumber(plane != nullptr ? plane->getD() : halfSpace->getD());
    return true;
}
