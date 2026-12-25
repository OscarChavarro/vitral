#ifndef __VULKAN_SAMPLER_STATE__
#define __VULKAN_SAMPLER_STATE__

#include <cstring>
#include <vulkan/vulkan_core.h>

class VulkanSamplerState {
  public:
    VkSamplerCreateInfo createInfo;

    VulkanSamplerState() { memset(this, 0, sizeof(VulkanSamplerState)); }

    bool
    equals(const VulkanSamplerState &other) const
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

    int
    hashCode() const
    {
        // The fields that tell the samplers of a program apart; `equals`
        // compares all of them
        unsigned int result = createInfo.magFilter;
        result = 31 * result + createInfo.minFilter;
        result = 31 * result + createInfo.mipmapMode;
        result = 31 * result + createInfo.addressModeU;
        result = 31 * result + createInfo.addressModeV;
        result = 31 * result + createInfo.addressModeW;
        result = 31 * result + createInfo.compareOp;
        result = 31 * result + createInfo.borderColor;
        return static_cast<int>(result);
    }
};

#endif
