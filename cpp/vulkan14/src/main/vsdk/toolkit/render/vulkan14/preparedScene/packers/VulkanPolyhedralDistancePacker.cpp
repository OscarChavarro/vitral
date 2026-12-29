#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralDistanceField.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolyhedralDistancePacker.h"

bool
VulkanPolyhedralDistancePacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const PolyhedralBoundedSolid *solid = dynamic_cast<const PolyhedralBoundedSolid *>(&geometry);
    const PolyhedralDistanceField *field = solid != nullptr ? solid->getDistanceField() : nullptr;
    if (field == nullptr || !field->isClosed()) {
        return false;
    }
    const int record = tables.beginGeometry(VulkanGeometryType::POLYHEDRAL_DISTANCE);
    // The leaves of the hierarchy are ranges of the faces in this order
    tables.setHierarchy(record, tables.addHierarchy(field->getHierarchy(), 0));
    const java::ArrayList<int> &order = field->getHierarchy().getPrimitiveOrder();
    const java::ArrayList<PolyhedralDistanceField::Corner> &corners = field->getCorners();
    tables.addInteger(1 + 2 * static_cast<int>(order.size()));
    tables.addNumber(1.0 + 3.0 * order.size());
    for (long int i = 0; i < order.size(); i++) {
        const PolyhedralDistanceField::Face &face = field->getFaces().get(order.get(i));
        tables.addInteger(face.first);
        tables.addInteger(face.end);
        tables.addVector(face.normal);
    }
    for (long int i = 0; i < corners.size(); i++) {
        const PolyhedralDistanceField::Corner &corner = corners.get(i);
        tables.addInteger(corner.next);
        tables.addVector(corner.position);
        tables.addVector(corner.edgeNormal);
        tables.addVector(corner.vertexNormal);
    }
    return true;
}
