#include "java/lang/Double.h"

#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanArrowPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanConePacker.h"

bool
VulkanArrowPacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const Arrow *arrow = dynamic_cast<const Arrow *>(&geometry);
    if (arrow == nullptr || !(arrow->getBaseLength() > 0.0) || !(arrow->getHeadLength() > 0.0) ||
        !(arrow->getBaseRadius() > 0.0) || !(arrow->getHeadRadius() > 0.0) ||
        !java::Double::isFinite(arrow->getBaseLength() + arrow->getHeadLength() +
            arrow->getBaseRadius() + arrow->getHeadRadius())) {
        return false;
    }
    tables.beginGeometry(VulkanGeometryType::ARROW);
    VulkanConePacker::addShape(
        arrow->getBaseRadius(), arrow->getBaseRadius(), arrow->getBaseLength(), tables);
    VulkanConePacker::addShape(arrow->getHeadRadius(), 0.0, arrow->getHeadLength(), tables);
    return true;
}
