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

    bool findDevice(const VulkanContextCreateInfo &info, bool withRayTracing, uint32_t &outDevice);

  public:
    VulkanSession();
    ~VulkanSession();

    /**
    Opens the best device that is not a software one.
    @param isRayTracingWanted enable the ray tracing extensions when a device
    has them; see `isRayTracingEnabled`
    @return false when there is no usable device
    */
    bool init(bool isRayTracingWanted);
    void destroy();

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
