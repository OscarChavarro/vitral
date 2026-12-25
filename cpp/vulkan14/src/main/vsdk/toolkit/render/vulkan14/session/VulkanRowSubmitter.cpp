#include "vsdk/toolkit/processing/StopWatch.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanRowRecorder.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanRowSubmitter.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"

static void
submitRows(VulkanSession &session, VulkanRowRecorder &recorder, int firstRow, int rowCount)
{
    VkCommandBuffer cmd = session.getCommandPool().createCommandBuffer();
    recorder.cmdComputeRows(cmd, firstRow, rowCount);
    VkMemoryBarrier2 barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    barrier.srcStageMask = recorder.getShaderStage();
    barrier.srcAccessMask = VK_ACCESS_2_SHADER_WRITE_BIT;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.memoryBarrierCount = 1;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cmd, &dependency);
    session.submitAndWait(cmd);
}

void
VulkanRowSubmitter::computeRows(
    VulkanSession &session, VulkanRowRecorder &recorder, int firstRow, int lastRow)
{
    int rows = ROWS_PER_GROUP;
    for (int row = firstRow; row < lastRow;) {
        const int count = rows < lastRow - row ? rows : lastRow - row;
        StopWatch submission;
        submission.start();
        submitRows(session, recorder, row, count);
        const double time = submission.getElapsedRealTime();
        row += count;
        if (time < 0.5 * SUBMISSION_TIME) {
            rows *= 2;
        }
        else if (time > 2.0 * SUBMISSION_TIME && rows > ROWS_PER_GROUP) {
            rows /= 2;
        }
    }
}

unsigned int
VulkanRowSubmitter::getGroupCount(int pixels)
{
    return static_cast<unsigned int>(pixels + ROWS_PER_GROUP - 1) / ROWS_PER_GROUP;
}
