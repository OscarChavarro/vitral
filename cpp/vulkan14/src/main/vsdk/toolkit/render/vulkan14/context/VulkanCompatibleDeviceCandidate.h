#ifndef __VULKAN_COMPATIBLE_DEVICE_CANDIDATE__
#define __VULKAN_COMPATIBLE_DEVICE_CANDIDATE__

#include <cstdint>

class VulkanCompatibleDeviceCandidate {
  public:
    /** Preference by device type, see VulkanContext::deviceTypeRank */
    int typeRank{0};
    uint32_t deviceIndex{0};
};

#endif
