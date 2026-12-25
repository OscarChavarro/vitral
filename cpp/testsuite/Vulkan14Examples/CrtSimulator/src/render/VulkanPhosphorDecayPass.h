#ifndef __VULKAN_PHOSPHOR_DECAY_PASS__
#define __VULKAN_PHOSPHOR_DECAY_PASS__

#include <vulkan/vulkan_core.h>

#include "render/PushConstantDecay.h"
#include "vsdk/toolkit/render/vulkan14/descriptorSets/VulkanDescriptorSetBindings.h"

class VulkanSpirvReader;

/**
Compute pass `phosphorDecay.comp` over the two phosphor images (storage
images in VK_IMAGE_LAYOUT_GENERAL, a push descriptor set): ages the phosphor
by one frame and applies erase / burn-in requests.
*/
class VulkanPhosphorDecayPass {
  public:
    static const uint32_t WORKGROUP_SIZE = 16;

    VulkanPhosphorDecayPass();
    bool create(VkDevice device, const VulkanSpirvReader &spirvReader);
    void cmdDispatch(VkCommandBuffer cmd, VkImageView storedImage,
        VkImageView frameImage, const PushConstantDecay &pushConstants) const;
    void destroy();

  private:
    VkDevice vkDevice;
    VulkanDescriptorSetBindings bindings;
    VkDescriptorSetLayout descriptorSetLayout;
    VkPipelineLayout pipelineLayout;
    VkPipeline pipeline;
};

#endif
