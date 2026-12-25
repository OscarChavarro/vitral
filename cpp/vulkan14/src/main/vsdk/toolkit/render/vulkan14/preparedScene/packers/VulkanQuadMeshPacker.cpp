#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanQuadMeshPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanTriangleMeshPacker.h"

bool
VulkanQuadMeshPacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const QuadMesh *mesh = dynamic_cast<const QuadMesh *>(&geometry);
    if (mesh == nullptr) {
        return false;
    }
    const TriangleMeshGroup *triangles = mesh->exportToTriangleMeshGroup();
    const bool isPacked = VulkanTriangleMeshPacker().pack(*triangles, tables);
    delete triangles;
    return isPacked;
}
