#ifndef __VULKAN_COMPUTE_ACCELERATION_STRUCTURE__
#define __VULKAN_COMPUTE_ACCELERATION_STRUCTURE__

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/render/vulkan14/computeRayTracing/VulkanBvhNode.h"
#include "vsdk/toolkit/render/vulkan14/computeRayTracing/VulkanComputeInstance.h"
#include "vsdk/toolkit/render/vulkan14/computeRayTracing/VulkanComputeTraversalCounters.h"
#include "vsdk/toolkit/render/vulkan14/computeRayTracing/VulkanComputeTriangle.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"
#include "vsdk/toolkit/render/vulkan14/topLevelAccelerationStructure/VulkanTlasInstance.h"

class VulkanResourceAllocator;

/**
Two level acceleration structure for ray tracing in a compute shader, the
software counterpart of `VulkanRaytracingBuilderKhr` +
`VulkanTopLevelAccelerationStructureBuilder` for devices without
`VK_KHR_acceleration_structure` / `VK_KHR_ray_tracing_pipeline` (NVIDIA
Pascal, MoltenVK). Only core Vulkan 1.4 is used: storage buffers, no buffer
device addresses, no 64 bit integers.

The hierarchies are built on the host by vitral, the single builder
(`BinnedSahHierarchy`, binned SAH of [WALD2007], double precision), and
flattened to `VulkanBvhNode` (`flatten`): the format is the flat binary tree
contract of vitral `doc/flatBinaryTreeContract.md`.

- Bottom level: one `BinnedSahHierarchy` per triangle mesh over its padded
  triangle boxes (`addTriangleMesh`, object space), built once.
- Top level: a `BinnedSahInstanceHierarchy` over the instances
  (`VulkanTlasInstance`, the same input as the hardware TLAS: mesh box and
  object to world matrix, one instance per leaf), rebuilt on the host and
  recorded into the command buffer by `cmdUpdateInstances` whenever the
  transforms change. Its double precision inverses become the
  `worldToObject` rows of the instance records.

Device buffers (`std430`, see `computeAccelerationStructure.glsl`, which
contains the matching traversal functions):

| Buffer | Record |
|---|---|
| `getBlasNodeBuffer` | `VulkanBvhNode`, every mesh hierarchy, absolute indices |
| `getTriangleBuffer` | `VulkanComputeTriangle`, in leaf order |
| `getTlasNodeBuffer` | `VulkanBvhNode` over instances |
| `getInstanceBuffer` | `VulkanComputeInstance`, in leaf order |
| `getCounterBuffer` | `VulkanComputeTraversalCounters`, host visible, read write |

Usage: `init`, `addTriangleMesh` per mesh (its index is the `blasId` of
the instances), `build(instances)`, then bind the buffers as storage
buffers; per frame, `cmdUpdateInstances` before the dispatch when the
instances moved. Counters (only written by a shader compiled with them
enabled): `cmdResetCounters` before the dispatch,
`cmdMakeCountersAvailable` after it, `readCounters` once the work is
complete.
*/
class VulkanComputeAccelerationStructure {
  public:
    VulkanComputeAccelerationStructure();

    void init(VkDevice device, uint32_t queueFamilyIndex,
        VulkanResourceAllocator *allocator);

    /**
    Builds the bottom level hierarchy of an indexed triangle mesh.
    @param positions first float of the first vertex position (x, y, z)
    @param vertexStride bytes between two consecutive positions
    @param vertexCount number of vertices
    @param indices three vertex indices per triangle
    @param indexCount number of indices (a multiple of three)
    @return index of the mesh (`VulkanTlasInstance::blasId`)
    */
    uint32_t addTriangleMesh(const float *positions, uint32_t vertexStride,
        uint32_t vertexCount, const uint32_t *indices, uint32_t indexCount);

    /**
    Creates and fills the device buffers (bottom level data and the first
    top level). The instance count is fixed from here on.
    @return false when an instance refers to an unknown mesh
    */
    bool build(const java::ArrayList<VulkanTlasInstance> &instances);

    /**
    Rebuilds the top level for the new instance transforms and records its
    upload (`vkCmdUpdateBuffer`) with the barriers against the compute
    shader reads of previous and next dispatches.
    @param instances same count and meshes as in `build`
    */
    void cmdUpdateInstances(VkCommandBuffer cmd,
        const java::ArrayList<VulkanTlasInstance> &instances);

    VkDescriptorBufferInfo getBlasNodeBuffer() const;
    VkDescriptorBufferInfo getTriangleBuffer() const;
    VkDescriptorBufferInfo getTlasNodeBuffer() const;
    VkDescriptorBufferInfo getInstanceBuffer() const;
    VkDescriptorBufferInfo getCounterBuffer() const;

    /** Zeroes the counters, ordered after the shader accesses of previous
    dispatches and before those of the next one */
    void cmdResetCounters(VkCommandBuffer cmd);
    /** Makes the shader writes of the counters visible to the host */
    void cmdMakeCountersAvailable(VkCommandBuffer cmd);
    /** Reads the counters; the command buffers that wrote them must be
    complete */
    void readCounters(VulkanComputeTraversalCounters &outCounters) const;

    /**
    Copies a hierarchy of the single builder to device nodes: boxes rounded
    outward to float (empty boxes stay empty), inner node children shifted
    by `nodeOffset`, leaf ranges by `entryOffset` (an empty hierarchy, a
    single node with an empty box, is copied as is).
    */
    static void flatten(const BinnedSahHierarchy &hierarchy, int nodeOffset,
        int entryOffset, java::ArrayList<VulkanBvhNode> &outNodes);
    /** Largest float not above `value` */
    static float roundDown(double value);
    /** Smallest float not below `value` */
    static float roundUp(double value);

    uint32_t getMeshCount() const;
    uint32_t getTriangleCount() const;
    uint32_t getBlasNodeCount() const;
    uint32_t getInstanceCount() const;
    /** Depth of the deepest bottom level hierarchy */
    int getMaximumBlasDepth() const;
    /** Bytes of the device buffers */
    VkDeviceSize getDeviceMemorySize() const;
    /** One line summary: meshes, triangles, nodes, depth and memory */
    void printStatistics() const;

    void destroy();

  private:
    void buildTopLevel(const java::ArrayList<VulkanTlasInstance> &instances);
    static void cmdUpdate(VkCommandBuffer cmd, VkBuffer buffer,
        VkDeviceSize size, const void *data);
    static VkDescriptorBufferInfo describe(const VulkanBufferResource &buffer,
        VkDeviceSize size);

    VkDevice vkDevice;
    uint32_t queueFamilyIndex;
    VulkanResourceAllocator *resourceAllocator;

    java::ArrayList<VulkanBvhNode> blasNodes;
    java::ArrayList<VulkanComputeTriangle> triangles;
    java::ArrayList<int> meshRoots;
    /** Six doubles per mesh: object box of its hierarchy root */
    java::ArrayList<double> meshBoxes;
    int maximumBlasDepth;

    java::ArrayList<VulkanBvhNode> tlasNodes;
    java::ArrayList<VulkanComputeInstance> instanceRecords;
    uint32_t instanceCount;

    VulkanBufferResource blasNodeBuffer;
    VulkanBufferResource triangleBuffer;
    VulkanBufferResource tlasNodeBuffer;
    VulkanBufferResource instanceBuffer;
    VulkanBufferResource counterBuffer;
    bool built;
};

#endif
