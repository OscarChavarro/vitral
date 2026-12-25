#ifndef __VULKAN_CONTEXT__
#define __VULKAN_CONTEXT__

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/context/VulkanContextQueueScore.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanContextCreateInfo.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanContextPhysicalDeviceInfo.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanContextQueue.h"

class VulkanContext {
  public:
    VulkanContext(VulkanContext const &) = delete;
    VulkanContext &operator=(VulkanContext const &) = delete;
    VulkanContext() = default;


    VkInstance vkInstance{VK_NULL_HANDLE};
    VkDevice vkDevice{VK_NULL_HANDLE};
    VkPhysicalDevice vkPhysicalDevice{VK_NULL_HANDLE};
    VulkanContextPhysicalDeviceInfo contextPhysicalDeviceInfo;
    VulkanContextQueue contextQueueGraphicsComputeTransfer;

    operator VkDevice() const { return vkDevice; }

    void deinit();
    bool initInstance(const VulkanContextCreateInfo &info);
    bool initDevice(uint32_t deviceIndex, const VulkanContextCreateInfo &info);
    void getCompatibleDevices(
        const VulkanContextCreateInfo &info, java::ArrayList<uint32_t> &compatibleDevices);

    /** Number of physical devices of the instance */
    uint32_t getPhysicalDeviceCount() const;
    /** `deviceName` of the physical device with index `deviceIndex` */
    java::String getPhysicalDeviceName(uint32_t deviceIndex) const;
    /** True when the physical device `deviceIndex` lists extension `name` */
    bool deviceHasExtension(uint32_t deviceIndex, const char *name) const;
    static bool deviceHasExtension(VkPhysicalDevice physicalDevice, const char *name);
    /** True when the physical device `deviceIndex` runs on the CPU
    (VK_PHYSICAL_DEVICE_TYPE_CPU, e.g. Mesa llvmpipe / lavapipe) */
    bool isCpuDevice(uint32_t deviceIndex) const;
    /** Preference of a device type: discrete > integrated > virtual >
    other > cpu */
    static int deviceTypeRank(VkPhysicalDeviceType type);
    /** True when the instance was created with extension `name` */
    bool isInstanceExtensionEnabled(const char *name) const;
    /** True when the logical device was created with extension `name` */
    bool isDeviceExtensionEnabled(const char *name) const;
    /** Every extension the logical device was created with */
    const java::ArrayList<java::String> &getEnabledDeviceExtensions() const;

  private:
    static bool containsName(
        const java::ArrayList<java::String> &names, const char *name);

    java::ArrayList<java::String> enabledInstanceExtensions;
    java::ArrayList<java::String> enabledDeviceExtensions;

    void initQueueList(java::ArrayList<VulkanContextQueueScore> &list) const;
    VulkanContextQueueScore removeQueueListItem(
        java::ArrayList<VulkanContextQueueScore> &list, VkQueueFlags flags) const;
    static void initPhysicalInfo(
        VulkanContextPhysicalDeviceInfo &info, VkPhysicalDevice physicalDevice);
};

#endif
