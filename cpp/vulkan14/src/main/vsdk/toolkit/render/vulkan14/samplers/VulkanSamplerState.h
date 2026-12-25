#ifndef __VULKAN_SAMPLER_STATE__
#define __VULKAN_SAMPLER_STATE__

#include <cstring>
#include <vulkan/vulkan_core.h>

class VulkanSamplerState {
  public:
    VkSamplerCreateInfo createInfo;

    VulkanSamplerState() { memset(this, 0, sizeof(VulkanSamplerState)); }

    bool
    operator==(const VulkanSamplerState &other) const
    {
        return other.createInfo.flags == createInfo.flags &&
               other.createInfo.magFilter == createInfo.magFilter &&
               other.createInfo.minFilter == createInfo.minFilter &&
               other.createInfo.mipmapMode == createInfo.mipmapMode &&
               other.createInfo.addressModeU == createInfo.addressModeU &&
               other.createInfo.addressModeV == createInfo.addressModeV &&
               other.createInfo.addressModeW == createInfo.addressModeW &&
               other.createInfo.mipLodBias == createInfo.mipLodBias &&
               other.createInfo.anisotropyEnable ==
                   createInfo.anisotropyEnable &&
               other.createInfo.maxAnisotropy == createInfo.maxAnisotropy &&
               other.createInfo.compareEnable == createInfo.compareEnable &&
               other.createInfo.compareOp == createInfo.compareOp &&
               other.createInfo.minLod == createInfo.minLod &&
               other.createInfo.maxLod == createInfo.maxLod &&
               other.createInfo.borderColor == createInfo.borderColor &&
               other.createInfo.unnormalizedCoordinates ==
                   createInfo.unnormalizedCoordinates;
    }
};

#endif
