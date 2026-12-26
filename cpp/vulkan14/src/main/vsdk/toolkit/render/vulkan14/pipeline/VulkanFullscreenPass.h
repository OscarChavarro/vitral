#ifndef __VULKAN_FULLSCREEN_PASS__
#define __VULKAN_FULLSCREEN_PASS__

#include <cstdint>
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/descriptorSets/VulkanDescriptorSetBindings.h"

/**
Graphics pipeline that draws one triangle covering the viewport and samples
one image (binding 0 of set 0, combined image sampler, fragment stage): the
usual last pass that tone maps or post processes an offscreen image into the
presentation image. The vertex shader generates the triangle from
`gl_VertexIndex` (no vertex buffers); the fragment shader may receive up to
`pushConstantSize` bytes of push constants.

Set 0 is a push descriptor set: `cmdDraw` records the input image in the
command buffer, so there is no descriptor pool and `setInput` does not touch
the device.

It renders inside an active dynamic rendering scope (`vkCmdBeginRendering`)
whose attachments have the formats given to `create`.
*/
class VulkanFullscreenPass {
  public:
    VulkanFullscreenPass();

    /**
    @param vertexShader, fragmentShader modules owned by the caller (they
    can be destroyed after this call)
    */
    bool create(VkDevice device, VkShaderModule vertexShader,
        VkShaderModule fragmentShader, VkFormat colorFormat,
        VkFormat depthFormat, uint32_t pushConstantSize = 0);
    void destroy();

    /**
    Image read by the fragment shader from the next `cmdDraw` on; call it
    again after a resize
    */
    void setInput(const VkDescriptorImageInfo &image);

    void cmdDraw(VkCommandBuffer cmd, const VkExtent2D &extent,
        const void *pushConstants = nullptr) const;
    /** The same over a part of the image: the triangle covers only `area` */
    void cmdDraw(VkCommandBuffer cmd, const VkRect2D &area,
        const void *pushConstants = nullptr) const;

    VkPipeline getPipeline() const;

  private:
    VkDevice vkDevice;
    uint32_t pushConstantSize;
    VulkanDescriptorSetBindings bindings;
    VkDescriptorSetLayout descriptorSetLayout;
    VkDescriptorImageInfo input;
    VkPipelineLayout pipelineLayout;
    VkPipeline pipeline;
};

#endif
