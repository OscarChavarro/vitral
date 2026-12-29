//= References:                                                             =
//= [HANS2022] Hansson Soderlund, Herman, Evans, Alex and Akenine-Moller,   =
//=     Tomas. "Ray Tracing of Signed Distance Function Grids", Journal of  =
//=     Computer Graphics Techniques 11(3), 2022.                           =
//=     PDF: doc/references/[HANS2022]_*.pdf                                =

#ifndef __VULKAN_VOXEL_ACCELERATION_STRUCTURE__
#define __VULKAN_VOXEL_ACCELERATION_STRUCTURE__

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanBlasInput.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRaytracingBuilderKhr.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"
#include "vsdk/toolkit/render/vulkan14/topLevelAccelerationStructure/VulkanTlasInstance.h"

class VulkanGeometryTables;
class VulkanPreparedScene;
class VulkanSession;

/**
The cells with surface of the volumes of voxels, for the ray queries of
`sdf/voxelCells.glsl`: the sparse voxel set of [HANS2022], section 4.1.1. Each
volume has a structure with a box for each cell, in local coordinates, and each
body with that volume is an instance of it.

The primitive index is the position of the cell in the list of
`VulkanVoxelDistancePacker`, and the custom index of the instance is the body.

Departure from the paper: the distances are not copied to each cell. The shader
reads them from the grid, which the other methods need too.
*/
class VulkanVoxelAccelerationStructure final {
  private:
    /** Growth of a box: the hardware walks a single precision ray */
    static const double BOX_MARGIN;
    /** Position in a placement of the map from local to world coordinates */
    static const int FORWARD_MAP = 12;

    VulkanSession &session;
    VulkanRaytracingBuilderKhr builder;
    java::ArrayList<VulkanBufferResource> boxBuffers;

    static bool isVolume(const VulkanGeometryTables &tables, int body);
    static double getMargin(const VulkanGeometryTables &tables, int geometry);
    VulkanBlasInput addVolume(VkCommandBuffer cmd, const VulkanGeometryTables &tables, int geometry);
    static VulkanTlasInstance createInstance(const VulkanGeometryTables &tables, int body, uint32_t input);

  public:
    /** @param inSession with ray queries when `build` is called; it must outlive this object */
    explicit VulkanVoxelAccelerationStructure(VulkanSession &inSession);
    ~VulkanVoxelAccelerationStructure();
    VulkanVoxelAccelerationStructure(const VulkanVoxelAccelerationStructure &) = delete;
    VulkanVoxelAccelerationStructure &operator=(const VulkanVoxelAccelerationStructure &) = delete;

    /** @return true if a body or a leaf of a scene is a volume with signed distances */
    static bool hasVoxels(const VulkanPreparedScene &scene);

    /** Replaces the structure with that of a scene, which has voxels */
    bool build(const VulkanGeometryTables &tables);
    void destroy();
    VkAccelerationStructureKHR getHandle() const;
};

#endif
