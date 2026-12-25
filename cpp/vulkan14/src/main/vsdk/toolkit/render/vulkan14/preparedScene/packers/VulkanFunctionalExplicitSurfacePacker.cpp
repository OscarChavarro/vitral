#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanFunctionalExplicitSurfacePacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanTriangleMeshPacker.h"

bool
VulkanFunctionalExplicitSurfacePacker::pack(
    const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const FunctionalExplicitSurface *surface =
        dynamic_cast<const FunctionalExplicitSurface *>(&geometry);
    if (surface == nullptr || surface->getInternalTriangleMesh() == nullptr) {
        return false;
    }
    return VulkanTriangleMeshPacker().pack(*surface->getInternalTriangleMesh(), tables);
}
