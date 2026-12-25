#ifndef __VULKAN_ROW_RECORDER__
#define __VULKAN_ROW_RECORDER__

#include <vulkan/vulkan_core.h>

/** Who records the commands that compute some rows of an image, for
`VulkanRowSubmitter` */
class VulkanRowRecorder {
  public:
    virtual ~VulkanRowRecorder() {}

    virtual void cmdComputeRows(VkCommandBuffer cmd, int firstRow, int rowCount) = 0;
    /** The stage of the shaders of `cmdComputeRows` */
    virtual VkPipelineStageFlags2 getShaderStage() const = 0;
};

#endif
