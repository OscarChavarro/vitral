#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanSpherePacker.h"

bool
VulkanSpherePacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const Sphere *sphere = dynamic_cast<const Sphere *>(&geometry);
    if (sphere == nullptr) {
        return false;
    }
    tables.beginGeometry(VulkanGeometryType::SPHERE);
    tables.addNumber(sphere->getRadius());
    return true;
}
