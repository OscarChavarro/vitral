#ifndef __VULKAN_PARAMETRIC_SCENE_RENDERER__
#define __VULKAN_PARAMETRIC_SCENE_RENDERER__

#include "java/util/ArrayList.h"

#include "model/ComputeInfinitePlane.h"
#include "model/ComputeMaterial.h"
#include "model/ComputeSphere.h"
#include "model/Scene.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"

class VulkanResourceAllocator;

/**
Device side copy of the parametric geometries of the scene
(`Scene::parametricGeometries`): one storage buffer per vitral geometry
type (`Sphere`, `InfinitePlane`) with its parameters, as the vitral object
holds them in its local coordinates, and the inverse placement of its
instance; and the material of each geometry (the first material of the
model of its instance). The placements are rewritten every frame from the
instance transforms, so the geometries follow the animation.
*/
class VulkanParametricSceneRenderer {
  public:
    VulkanParametricSceneRenderer();

    /** Geometry types with a parametric shader module */
    static bool isSupported(const Geometry *geometry);

    void init(VkDevice device, uint32_t queueFamilyIndex,
        VulkanResourceAllocator *allocator);
    /** Uploads everything; call it once, after the scene is complete */
    bool createBuffers(const Scene &scene);
    /** Records the update of the world records from the instance transforms */
    void cmdUpdatePrimitives(VkCommandBuffer cmd, const Scene &scene);
    void destroy();

    uint32_t getSphereCount() const;
    uint32_t getInfinitePlaneCount() const;
    VkDescriptorBufferInfo getMaterialBuffer() const;
    VkDescriptorBufferInfo getSphereBuffer() const;
    VkDescriptorBufferInfo getInfinitePlaneBuffer() const;

  private:
    static VkDescriptorBufferInfo describe(const VulkanBufferResource &buffer);
    static WaveFrontMaterial materialOf(const Scene &scene, uint32_t instanceIndex);
    static uint32_t hitGroupOf(const Scene &scene, uint32_t instanceIndex);
    /** Records of the current instance transforms; materials follow the
    records: spheres first, then infinite planes */
    void buildRecords(const Scene &scene);

    VkDevice vkDevice;
    uint32_t queueFamilyIndex;
    VulkanResourceAllocator *resourceAllocator;

    java::ArrayList<ComputeMaterial> materials;
    java::ArrayList<ComputeSphere> spheres;
    java::ArrayList<ComputeInfinitePlane> infinitePlanes;
    uint32_t sphereCount;
    uint32_t infinitePlaneCount;
    bool created;

    VulkanBufferResource materialBuffer;
    VulkanBufferResource sphereBuffer;
    VulkanBufferResource infinitePlaneBuffer;
};

#endif
