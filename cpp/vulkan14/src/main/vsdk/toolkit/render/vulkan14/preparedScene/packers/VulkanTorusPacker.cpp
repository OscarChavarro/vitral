#include "java/lang/Double.h"

#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanTorusPacker.h"

bool
VulkanTorusPacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const Torus *torus = dynamic_cast<const Torus *>(&geometry);
    if (torus == nullptr || !(torus->getMajorRadius() > 0.0) || !(torus->getMinorRadius() > 0.0) ||
        !java::Double::isFinite(torus->getMajorRadius() + torus->getMinorRadius())) {
        return false;
    }
    tables.beginGeometry(VulkanGeometryType::TORUS);
    tables.addNumber(torus->getMajorRadius());
    tables.addNumber(torus->getMinorRadius());
    return true;
}
