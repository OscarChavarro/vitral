#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanBoxPacker.h"

bool
VulkanBoxPacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const Box *box = dynamic_cast<const Box *>(&geometry);
    if (box == nullptr) {
        return false;
    }
    GeometryBounds bounds;
    box->getBounds(bounds);
    if (bounds.getKind() != GeometryBounds::Kind::Finite) {
        return false;
    }
    tables.beginGeometry(VulkanGeometryType::BOX);
    tables.addVector(bounds.getMinimum());
    tables.addVector(bounds.getMaximum());
    return true;
}
