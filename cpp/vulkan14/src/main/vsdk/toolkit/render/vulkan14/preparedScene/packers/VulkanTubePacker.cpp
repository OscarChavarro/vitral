#include "java/lang/Double.h"

#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanTubePacker.h"

bool
VulkanTubePacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const Tube *tube = dynamic_cast<const Tube *>(&geometry);
    if (tube == nullptr) {
        return false;
    }
    const double internalRadius = tube->getInternalRadius();
    const double externalRadius = tube->getExternalRadius();
    const double height = tube->getHeight();
    if (!(internalRadius >= 0.0) || !(externalRadius > internalRadius) || !(height >= 0.0) ||
        !java::Double::isFinite(externalRadius + height)) {
        return false;
    }
    tables.beginGeometry(VulkanGeometryType::TUBE);
    tables.addNumber(internalRadius);
    tables.addNumber(externalRadius);
    tables.addNumber(height);
    return true;
}
