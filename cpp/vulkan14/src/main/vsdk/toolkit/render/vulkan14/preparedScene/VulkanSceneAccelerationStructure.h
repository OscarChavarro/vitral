#ifndef __VULKAN_SCENE_ACCELERATION_STRUCTURE__
#define __VULKAN_SCENE_ACCELERATION_STRUCTURE__

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanBlasInput.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRaytracingBuilderKhr.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"
#include "vsdk/toolkit/render/vulkan14/topLevelAccelerationStructure/VulkanTlasInstance.h"

class PreparedSimpleScene;
class VulkanGeometryTables;
class VulkanSession;

/**
The bounded bodies of a scene in the acceleration structure of the ray
tracing hardware: one instance for each body that is a triangle mesh (the
bodies with one geometry share its triangles), and one box for each other
body, whose intersection shader runs its geometry module.

The indices and masks that the shaders find there are documented in
`integrators/simpleRaytracer/hardwareRays.glsl`.
*/
class VulkanSceneAccelerationStructure {
  private:
    static const uint32_t MASK_OPAQUE = 1;
    static const uint32_t MASK_TRANSMISSIVE = 2;
    static const uint32_t MESH_HIT_GROUP = 0;
    static const uint32_t SOLID_HIT_GROUP = 1;

    VulkanSession &session;
    VulkanRaytracingBuilderKhr builder;
    java::ArrayList<VulkanBufferResource> inputBuffers;
    java::ArrayList<VulkanBlasInput> inputs;
    java::ArrayList<VulkanTlasInstance> instances;

    void addMesh(VkCommandBuffer cmd, const VulkanGeometryTables &tables, int geometry);
    void addMeshInstance(
        const VulkanGeometryTables &tables, int body, uint32_t meshInput, uint32_t mask);
    void addSolids(VkCommandBuffer cmd, const PreparedSimpleScene &scene,
        const java::ArrayList<int> &bodies, uint32_t mask);
    static bool isMesh(const VulkanGeometryTables &tables, int body);
    static bool isTransmissive(const PreparedSimpleScene &scene, int body);

  public:
    /** @param inSession with ray tracing; it must outlive this object */
    explicit VulkanSceneAccelerationStructure(VulkanSession &inSession);
    ~VulkanSceneAccelerationStructure();

    /** Builds the structure of the scene of `tables`, which has no
    unsupported bodies */
    bool build(const PreparedSimpleScene &scene, const VulkanGeometryTables &tables);
    void destroy();

    /** @return VK_NULL_HANDLE for a scene without bounded bodies */
    VkAccelerationStructureKHR getHandle() const;
};

#endif
