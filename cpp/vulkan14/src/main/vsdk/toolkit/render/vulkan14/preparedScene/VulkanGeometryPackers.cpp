#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPackers.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanArrowPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanBicubicPatchPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanBlobPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanBoxPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanConePacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanFunctionalExplicitSurfacePacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanHeightFieldPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanInfinitePlanePacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolygon2DPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolygonMeshPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolyhedralDistancePacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolyhedralSolidPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolynomialSurfacePacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPrismPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanQuadMeshPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanQuadricSurfacePacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanSpherePacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanSubdividedPatchPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanTorusPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanTriangleMeshPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanTriangleStripMeshPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanTubePacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanVoxelDistancePacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanVoxelVolumePacker.h"

int
VulkanGeometryPackers::pack(const Geometry &geometry, VulkanGeometryTables &tables)
{
    const VulkanSpherePacker sphere;
    const VulkanInfinitePlanePacker infinitePlane;
    const VulkanBoxPacker box;
    const VulkanTriangleMeshPacker triangleMesh;
    const VulkanConePacker cone;
    const VulkanTubePacker tube;
    const VulkanQuadricSurfacePacker quadricSurface;
    const VulkanPrismPacker prism;
    const VulkanTorusPacker torus;
    const VulkanArrowPacker arrow;
    const VulkanBicubicPatchPacker bicubicPatch;
    const VulkanPolygon2DPacker polygon2D;
    const VulkanPolygonMeshPacker polygonMesh;
    const VulkanPolyhedralSolidPacker polyhedralSolid;
    const VulkanQuadMeshPacker quadMesh;
    const VulkanSubdividedPatchPacker subdividedPatch;
    const VulkanTriangleStripMeshPacker triangleStripMesh;
    const VulkanPolynomialSurfacePacker polynomialSurface;
    const VulkanBlobPacker blob;
    const VulkanHeightFieldPacker heightField;
    const VulkanVoxelVolumePacker voxelVolume;
    const VulkanFunctionalExplicitSurfacePacker functionalExplicitSurface;
    const VulkanGeometryPacker *const packers[] = {
        &sphere, &infinitePlane, &box, &triangleMesh, &cone,
        &tube, &quadricSurface, &prism, &torus, &arrow,
        &bicubicPatch, &polygon2D, &polygonMesh, &polyhedralSolid, &quadMesh,
        &subdividedPatch, &triangleStripMesh, &polynomialSurface, &blob, &heightField,
        &voxelVolume, &functionalExplicitSurface};

    const int record = static_cast<int>(tables.getGeometries().size());
    for (unsigned int i = 0; i < sizeof(packers) / sizeof(packers[0]); i++) {
        if (packers[i]->pack(geometry, tables)) {
            return record;
        }
        tables.removeGeometriesFrom(record);
    }
    return -1;
}

int
VulkanGeometryPackers::packSignedDistance(const Geometry &geometry, VulkanGeometryTables &tables)
{
    if (geometry.getSignedDistanceQuality() == SignedDistanceQuality::Unsupported) {
        return -1;
    }
    const int record = static_cast<int>(tables.getGeometries().size());
    if (VulkanVoxelDistancePacker().pack(geometry, tables) ||
        VulkanPolyhedralDistancePacker().pack(geometry, tables)) {
        return record;
    }
    tables.removeGeometriesFrom(record);
    return pack(geometry, tables);
}
