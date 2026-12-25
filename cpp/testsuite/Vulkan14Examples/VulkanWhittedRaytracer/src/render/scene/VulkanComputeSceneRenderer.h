#ifndef __VULKAN_COMPUTE_SCENE_RENDERER__
#define __VULKAN_COMPUTE_SCENE_RENDERER__

#include "java/util/ArrayList.h"

#include "model/ComputeMaterial.h"
#include "model/ComputeVertex.h"
#include "model/ObjSceneData.h"
#include "model/Scene.h"
#include "vsdk/toolkit/render/vulkan14/computeRayTracing/VulkanComputeAccelerationStructure.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"

class VulkanResourceAllocator;

/**
Device side copy of the application scene for the gpu-compute backend, the
counterpart of `VulkanSceneRenderer` without buffer device addresses or
acceleration structure extensions: the shading data of every model in shared
storage buffers (vertices, triangles with global vertex / material indices,
materials, first triangle per model), the software acceleration structure
(`VulkanComputeAccelerationStructure`, one bottom level per model, instances
from `VulkanObjectInstanceRenderer` as in the rtx backend). The camera
travels in the push constants of the compute pass.
*/
class VulkanComputeSceneRenderer {
  public:
    VulkanComputeSceneRenderer();

    void init(VkDevice device, uint32_t queueFamilyIndex,
        VulkanResourceAllocator *allocator);
    /** Keeps the shading data of the model just added to the scene and
    builds its bottom level hierarchy */
    void addModel(const ObjSceneData &loaded);
    /** Uploads everything; call it once, after the last `addModel` */
    bool createBuffers(const Scene &scene);
    /** The instance transforms of the scene changed */
    void markInstancesDirty();
    /** Records the top level update when the instances changed */
    void cmdUpdateInstances(VkCommandBuffer cmd, const Scene &scene);
    /** Sizes of the acceleration structure and shading buffers */
    void printStatistics() const;
    /** Traversal counters of the acceleration structure, see
    `VulkanComputeAccelerationStructure` */
    void cmdResetCounters(VkCommandBuffer cmd);
    void cmdMakeCountersAvailable(VkCommandBuffer cmd);
    void readCounters(VulkanComputeTraversalCounters &outCounters) const;
    void destroy();

    const VulkanComputeAccelerationStructure &getAccelerationStructure() const;
    VkDescriptorBufferInfo getVertexBuffer() const;
    VkDescriptorBufferInfo getTriangleBuffer() const;
    VkDescriptorBufferInfo getMaterialBuffer() const;
    VkDescriptorBufferInfo getMeshBuffer() const;

  private:
    static VkDescriptorBufferInfo describe(const VulkanBufferResource &buffer);
    VkDeviceSize shadingMemorySize() const;

    VkDevice vkDevice;
    uint32_t queueFamilyIndex;
    VulkanResourceAllocator *resourceAllocator;

    java::ArrayList<ComputeVertex> vertices;
    /** Four integers per triangle: global vertex indices, material index */
    java::ArrayList<int32_t> triangles;
    java::ArrayList<ComputeMaterial> materials;
    /** Four integers per model: first triangle, triangle count, unused */
    java::ArrayList<int32_t> meshes;
    VulkanComputeAccelerationStructure accelerationStructure;
    bool instancesDirty;
    bool created;

    VulkanBufferResource vertexBuffer;
    VulkanBufferResource triangleBuffer;
    VulkanBufferResource materialBuffer;
    VulkanBufferResource meshBuffer;
};

#endif
