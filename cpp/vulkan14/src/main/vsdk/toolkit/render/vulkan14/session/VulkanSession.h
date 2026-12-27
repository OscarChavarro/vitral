#ifndef __VULKAN_SESSION__
#define __VULKAN_SESSION__

#include "java/lang/String.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/command/VulkanCommandPool.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanContext.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanPortabilitySubset.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocatorDma.h"
#include "vsdk/toolkit/render/vulkan14/shader/VulkanSpirvReader.h"

/**
A device for programs that compute images without presenting them: instance,
logical device without a surface, memory, commands and shader files.

Nothing here is fatal: on a machine without a usable Vulkan 1.4 device `init`
returns false, and the caller goes on without it.
*/
class VulkanSession {
  private:
    VulkanContext context;
    VulkanPortabilitySubset portabilitySubset;
    VkPhysicalDeviceAccelerationStructureFeaturesKHR accelerationStructureFeatures;
    VkPhysicalDeviceRayTracingPipelineFeaturesKHR rayTracingPipelineFeatures;
    VkPhysicalDeviceRayQueryFeaturesKHR rayQueryFeatures;
    VulkanResourceAllocatorDma allocator;
    VulkanCommandPool commandPool;
    VulkanSpirvReader spirvReader;
    VkPipelineCache pipelineCache;
    java::String deviceName;
    bool initialized;
    bool rayTracingEnabled;
    java::String deviceSelector;
    VkDeviceSize memoryLimit;
    java::String problem;

    bool isSelected(uint32_t device) const;
    bool findDevice(const VulkanContextCreateInfo &info, bool withRayTracing, uint32_t &outDevice);

  public:
    VulkanSession();
    ~VulkanSession();

    /**
    The device that `init` opens: its index in the order of the Vulkan loader
    (the one of `vulkaninfo --summary`) or a part of its name, in upper or
    lower case. Empty, the default, takes the best one. A device that is
    chosen this way can be a software one.
    */
    void setDeviceSelector(const java::String &selector);
    /**
    Most bytes of the device that `hasMemoryFor` accepts; 0, the default, is
    what the device has free
    */
    void setMemoryLimit(VkDeviceSize bytes);

    /**
    Opens the best device that is not a software one, or the one of
    `setDeviceSelector`.
    @param isRayTracingWanted enable the ray tracing extensions when a device
    has them; see `isRayTracingEnabled`
    @return false, with `getProblem`, when there is no usable device
    */
    bool init(bool isRayTracingWanted);
    void destroy();
    /** Why `init` or `hasMemoryFor` returned false */
    const java::String &getProblem() const;

    /** The memory of the device that the resources of this session hold */
    const VulkanDeviceMemoryUsage &getMemoryUsage() const;
    /**
    The memory of the device that this session may hold in all, what it holds
    now included: the limit of `setMemoryLimit`, or less when the device has
    less. Other processes change it, where the driver tells what they use
    (VK_EXT_memory_budget); elsewhere it is the size of the device's memory.
    */
    VkDeviceSize getMemoryCapacity() const;
    /**
    Asked before creating resources of the device, with their size.
    @return false, with `getProblem`, when they do not fit
    */
    bool hasMemoryFor(VkDeviceSize bytes);

    bool isInitialized() const;
    bool isRayTracingEnabled() const;
    /**
    True when ray tracing is enabled and the device also has ray queries
    (`GL_EXT_ray_query`): a compute shader can then trace rays through an
    acceleration structure
    */
    bool isRayQueryEnabled() const;
    const java::String &getDeviceName() const;
    VkDevice getDevice() const;
    VkPhysicalDevice getPhysicalDevice() const;
    uint32_t getQueueFamilyIndex() const;
    VkQueue getQueue() const;
    const VulkanContextPhysicalDeviceInfo &getDeviceInfo() const;
    VulkanResourceAllocator *getAllocator();
    VulkanCommandPool &getCommandPool();
    VkPipelineCache getPipelineCache() const;

    /**
    Adds to the pipeline cache what `savePipelineCache` wrote, so that the
    driver does not compile again a shader that did not change.
    @return false when there is no such file, or it is of other device or driver
    */
    bool loadPipelineCache(const java::String &path);
    /**
    Writes the pipeline cache, whole or nothing: other processes may read the
    file meanwhile.
    @return false when the file cannot be written
    */
    bool savePipelineCache(const java::String &path) const;
    /** The directories of the compiled shaders are added by the program */
    VulkanSpirvReader &getSpirvReader();

    /** Submits, waits and releases the memory of the pending copies */
    void submitAndWait(VkCommandBuffer cmd);
};

#endif
