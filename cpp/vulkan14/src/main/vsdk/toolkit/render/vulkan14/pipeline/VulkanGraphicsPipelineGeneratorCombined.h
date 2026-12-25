#ifndef __VULKAN_GRAPHICS_PIPELINE_GENERATOR_COMBINED__
#define __VULKAN_GRAPHICS_PIPELINE_GENERATOR_COMBINED__

#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanGraphicsPipelineGenerator.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanGraphicsPipelineState.h"

class VulkanGraphicsPipelineGeneratorCombined : public VulkanGraphicsPipelineState,
                                          public VulkanGraphicsPipelineGenerator {
  public:
    VulkanGraphicsPipelineGeneratorCombined(
        VkDevice device_, const VkPipelineLayout &layout)
        : VulkanGraphicsPipelineState(),
          VulkanGraphicsPipelineGenerator(device_, layout, *this)
    {
    }
};

#endif
