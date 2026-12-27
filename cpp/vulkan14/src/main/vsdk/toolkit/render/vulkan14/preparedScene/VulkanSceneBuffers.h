#ifndef __VULKAN_SCENE_BUFFERS__
#define __VULKAN_SCENE_BUFFERS__

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"

class VulkanDescriptorSetBindings;
class VulkanGeometryTables;
class VulkanResourceAllocator;

/**
The device copy of `VulkanGeometryTables`: the storage buffers of bindings 0
to 4 of `geometryTables.glsl`.
*/
class VulkanSceneBuffers {
  public:
    static const uint32_t BINDING_COUNT = 5;

  private:
    VulkanResourceAllocator *resourceAllocator;
    VulkanBufferResource buffers[BINDING_COUNT];
    VkDescriptorBufferInfo descriptors[BINDING_COUNT];
    VkDeviceSize sizeInBytes;

    template <class T>
    void upload(VkCommandBuffer cmd, uint32_t binding, const java::ArrayList<T> &values);

  public:
    VulkanSceneBuffers();

    void init(VulkanResourceAllocator *allocator);
    /**
    Creates the buffers and records their copy.
    @param isDoublePrecision whether the shaders are the DOUBLE_PRECISION
    variant
    */
    void upload(VkCommandBuffer cmd, const VulkanGeometryTables &tables, bool isDoublePrecision);
    void destroy();
    /** @return the bytes of the device that `upload` takes */
    static VkDeviceSize getRequiredBytes(const VulkanGeometryTables &tables, bool isDoublePrecision);

    static void addBindings(VulkanDescriptorSetBindings &bindings, VkShaderStageFlags stages);
    const VkDescriptorBufferInfo &getDescriptor(uint32_t binding) const;
    VkDeviceSize getSizeInBytes() const;
};

#endif
