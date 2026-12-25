#include "java/lang/Double.h"

#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanConePacker.h"

// Bits of the parts in `cone.glsl`
static const int SIDE = 2;
static const int BOTTOM = 4;
static const int TOP = 8;

void
VulkanConePacker::addShape(
    double bottomRadius, double topRadius, double height, VulkanGeometryTables &tables)
{
    tables.addNumber(bottomRadius);
    tables.addNumber((topRadius - bottomRadius) / height);
    tables.addNumber(height);
    tables.addNumber(topRadius);
}

bool
VulkanConePacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const Cone *cone = dynamic_cast<const Cone *>(&geometry);
    if (cone == nullptr) {
        return false;
    }
    const double bottomRadius = cone->getBottomRadius();
    const double topRadius = cone->getTopRadius();
    const double height = cone->getHeight();
    if (!(height > 0.0) || !(bottomRadius >= 0.0) || !(topRadius >= 0.0) ||
        !(bottomRadius + topRadius > 0.0) ||
        !java::Double::isFinite(bottomRadius + topRadius + height)) {
        return false;
    }
    tables.beginGeometry(VulkanGeometryType::CONE);
    addShape(bottomRadius, topRadius, height, tables);
    tables.addInteger((cone->hasSide() ? SIDE : 0) |
        (cone->hasBottom() || bottomRadius == 0.0 ? BOTTOM : 0) |
        (cone->hasTop() || topRadius == 0.0 ? TOP : 0));
    return true;
}
