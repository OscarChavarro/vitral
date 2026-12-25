#ifndef __VULKAN_SCENE_RENDERER__
#define __VULKAN_SCENE_RENDERER__

#include "java/util/ArrayList.h"

#include "model/ObjDesc.h"
#include "model/ObjSceneData.h"
#include "model/Scene.h"
#include "render/scene/VulkanObjectBuffers.h"
#include "vsdk/toolkit/render/vulkan14/bottomLevelAccelerationStructure/VulkanBlasInput.h"
#include "vsdk/toolkit/render/vulkan14/descriptorSets/VulkanDescriptorSetBindings.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanTextureResource.h"

class VulkanResourceAllocator;

/**
Device side copy of the application scene: one set of buffers per OBJ model
(vertices, indices, materials, material indices), the object descriptor
table read by the shaders through buffer device addresses and the scene
descriptor set (`SceneBindings`). The camera is not here: it travels in the
push constants of the ray tracing pass.
*/
class VulkanSceneRenderer {
  public:
    VulkanSceneRenderer();

    void init(VkDevice device, uint32_t queueFamilyIndex,
        VulkanResourceAllocator *allocator);
    /** Uploads the buffers of the model just added to `scene` */
    void uploadModel(const Scene &scene, ObjSceneData &loaded);
    /**
    Creates the object descriptor table and the scene descriptor set; call
    it once, after the last `uploadModel`.
    */
    void createDescriptorSet();
    void toBlasInputs(
        const Scene &scene, java::ArrayList<VulkanBlasInput> &outInputs) const;
    void destroy();

    VkDescriptorSetLayout getDescriptorSetLayout() const;
    VkDescriptorSet getDescriptorSet() const;

  private:
    void createDefaultTexture(VkCommandBuffer cmd);

    VkDevice vkDevice;
    uint32_t queueFamilyIndex;
    VulkanResourceAllocator *resourceAllocator;

    java::ArrayList<VulkanObjectBuffers> objectBuffers;
    java::ArrayList<ObjDesc> objDescs;
    java::ArrayList<VulkanTextureResource> textures;
    VulkanBufferResource objDescBuffer;

    VulkanDescriptorSetBindings bindings;
    VkDescriptorPool descriptorPool;
    VkDescriptorSetLayout descriptorSetLayout;
    VkDescriptorSet descriptorSet;
};

#endif
