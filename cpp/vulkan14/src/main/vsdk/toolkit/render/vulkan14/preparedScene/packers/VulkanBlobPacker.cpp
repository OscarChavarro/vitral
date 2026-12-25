#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanBlobPacker.h"

bool
VulkanBlobPacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const BlobSolid *blob = dynamic_cast<const BlobSolid *>(&geometry);
    // With a threshold of zero the surface would be the one of the spheres of
    // influence, where the field is zero without changing its sign
    if (blob == nullptr || !java::Double::isFinite(blob->getThreshold()) ||
        blob->getThreshold() == 0.0) {
        return false;
    }
    const int count = static_cast<int>(blob->getComponentCount());
    java::ArrayList<double> boxes;
    java::ArrayList<int> order;
    double minimum[3] = {0.0, 0.0, 0.0};
    double maximum[3] = {0.0, 0.0, 0.0};
    for (int i = 0; i < count; i++) {
        const BlobComponent &component = blob->getComponent(i);
        if (component.isDegenerate()) {
            return false;
        }
        const Vector3Dd &c = component.getCenter();
        const double center[3] = {c.x(), c.y(), c.z()};
        double box[6];
        for (int a = 0; a < 3; a++) {
            // Room for the single precision of the rays
            const double reach = component.getRadius() * (1.0 + 1.0e-6) +
                1.0e-6 * java::Math::abs(center[a]);
            box[a] = center[a] - reach;
            box[3 + a] = center[a] + reach;
            minimum[a] = i == 0 ? box[a] : java::Math::min(minimum[a], box[a]);
            maximum[a] = i == 0 ? box[3 + a] : java::Math::max(maximum[a], box[3 + a]);
        }
        for (int k = 0; k < 6; k++) {
            boxes.add(box[k]);
        }
        order.add(i);
    }

    const int record = tables.beginGeometry(VulkanGeometryType::BLOB);
    if (count > MAXIMUM_COMPONENTS_WITHOUT_HIERARCHY) {
        BinnedSahHierarchy hierarchy;
        hierarchy.build(boxes);
        order = hierarchy.getPrimitiveOrder();
        tables.setHierarchy(record, tables.addHierarchy(hierarchy, 0));
    }
    tables.addInteger(count);
    tables.addInteger(blob->getThreshold() < 0.0 ? 1 : 0);
    tables.addNumber(blob->getThreshold());
    for (int a = 0; a < 3; a++) {
        tables.addNumber(0.5 * (minimum[a] + maximum[a]));
    }
    for (int i = 0; i < count; i++) {
        const BlobComponent &component = blob->getComponent(order.get(i));
        tables.addVector(component.getCenter());
        tables.addNumber(component.getRadius());
        tables.addNumber(component.getStrength());
    }
    return true;
}
