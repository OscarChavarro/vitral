#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPrismPacker.h"

bool
VulkanPrismPacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const Prism *prism = dynamic_cast<const Prism *>(&geometry);
    if (prism == nullptr || !prism->hasValidParameters()) {
        return false;
    }
    GeometryBounds bounds;
    prism->getBounds(bounds);
    const java::ArrayList<Vector2Dd> &base = prism->getBase();
    tables.beginGeometry(VulkanGeometryType::PRISM);
    tables.addNumber(prism->getHeight());
    tables.addNumber(bounds.getMinimum().x());
    tables.addNumber(bounds.getMinimum().y());
    tables.addNumber(bounds.getMaximum().x());
    tables.addNumber(bounds.getMaximum().y());
    for (long int i = 0; i < base.size(); i++) {
        tables.addNumber(base.get(i).x());
        tables.addNumber(base.get(i).y());
    }
    tables.addInteger(static_cast<int>(base.size()));
    return true;
}
