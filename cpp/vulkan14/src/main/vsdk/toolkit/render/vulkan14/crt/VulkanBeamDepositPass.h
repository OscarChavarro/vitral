#ifndef __VULKAN_BEAM_DEPOSIT_PASS__
#define __VULKAN_BEAM_DEPOSIT_PASS__

#include <cstdint>
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/media/crt/CrtBeamParameters.h"

class VulkanSpirvReader;

/**
Raster pass `beamDeposit.vert` / `.frag`: every `BeamSegment` of a display
file is one instance (a quad around the traced part of the segment), drawn
with additive blending into the two phosphor images at once (stored and
frame, two color attachments of one dynamic rendering scope, loaded and
stored, layout GENERAL). One draw per `BeamDraw`; the time window goes in
the push constants.
*/
class VulkanBeamDepositPass {
  private:
    VkDevice vkDevice;
    VkPipelineLayout pipelineLayout;
    VkPipeline pipeline;

  public:
    static const VkFormat PHOSPHOR_FORMAT = VK_FORMAT_R16G16B16A16_SFLOAT;

    VulkanBeamDepositPass();
    bool create(VkDevice device, const VulkanSpirvReader &spirvReader);
    void cmdBeginRendering(VkCommandBuffer cmd, VkImageView storedImage,
        VkImageView frameImage, const VkExtent2D &extent) const;
    void cmdDraw(VkCommandBuffer cmd, VkBuffer segments, uint32_t first,
        uint32_t count, const CrtBeamParameters &pushConstants) const;
    void cmdEndRendering(VkCommandBuffer cmd) const;
    void destroy();
};

#endif
