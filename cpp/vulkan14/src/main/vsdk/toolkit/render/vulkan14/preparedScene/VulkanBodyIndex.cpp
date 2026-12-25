#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanBodyIndex.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"

void
VulkanBodyIndex::addBounded(int body, const double *box)
{
    bounded.add(body);
    for (int k = 0; k < 6; k++) {
        boxes.add(box[k]);
    }
}

void
VulkanBodyIndex::addUnbounded(int body)
{
    unbounded.add(body);
}

void
VulkanBodyIndex::write(VulkanGeometryTables &tables, int numberOfBodies) const
{
    tables.setInteger(0, numberOfBodies);
    tables.setInteger(1, -1);
    if (bounded.size() > 0) {
        BinnedSahHierarchy hierarchy;
        hierarchy.build(boxes, 1);
        hierarchy.renumberPrimitives(bounded);
        const int firstEntry = static_cast<int>(tables.getIntegers().size());
        const java::ArrayList<int> &order = hierarchy.getPrimitiveOrder();
        for (long int i = 0; i < order.size(); i++) {
            tables.addInteger(order.get(i));
        }
        tables.setInteger(1, tables.addHierarchy(hierarchy, firstEntry));
    }
    tables.setInteger(2, static_cast<int>(tables.getIntegers().size()));
    tables.setInteger(3, static_cast<int>(unbounded.size()));
    for (long int i = 0; i < unbounded.size(); i++) {
        tables.addInteger(unbounded.get(i));
    }
}
