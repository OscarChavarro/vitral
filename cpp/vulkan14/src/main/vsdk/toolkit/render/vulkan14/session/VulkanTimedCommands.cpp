#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/vulkan14/debug/VulkanError.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanTimedCommands.h"

const int VulkanTimedCommands::MAXIMUM_SUBMISSIONS;

VulkanTimedCommands::VulkanTimedCommands()
    : sessionRef(nullptr), fence(VK_NULL_HANDLE), timestamps(VK_NULL_HANDLE), secondsPerTick(0), timestampMask(0),
      numberOfSubmissions(0), waitingSeconds(0)
{
}

VulkanTimedCommands::~VulkanTimedCommands()
{
    destroy();
}

void
VulkanTimedCommands::init(VulkanSession *inSessionRef)
{
    sessionRef = inSessionRef;
    commandPool.init(sessionRef->getDevice(), sessionRef->getQueueFamilyIndex());
    VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    VULKAN14_CHECK(vkCreateFence(sessionRef->getDevice(), &fenceInfo, nullptr, &fence));
    VkQueryPoolCreateInfo timestampInfo{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    timestampInfo.queryType = VK_QUERY_TYPE_TIMESTAMP;
    timestampInfo.queryCount = 2 * MAXIMUM_SUBMISSIONS;
    VULKAN14_CHECK(vkCreateQueryPool(sessionRef->getDevice(), &timestampInfo, nullptr, &timestamps));

    const VulkanContextPhysicalDeviceInfo &info = sessionRef->getDeviceInfo();
    const uint32_t validBits = info.queueProperties.get(sessionRef->getQueueFamilyIndex()).timestampValidBits;
    if (validBits > 0) {
        secondsPerTick = 1.0e-9 * static_cast<double>(info.properties10.limits.timestampPeriod);
        timestampMask = validBits >= 64 ? ~static_cast<uint64_t>(0) : (static_cast<uint64_t>(1) << validBits) - 1;
    }
}

void
VulkanTimedCommands::destroy()
{
    if (sessionRef == nullptr) {
        return;
    }
    vkDestroyFence(sessionRef->getDevice(), fence, nullptr);
    vkDestroyQueryPool(sessionRef->getDevice(), timestamps, nullptr);
    commandPool.deinit();
    sessionRef = nullptr;
}

long int
VulkanTimedCommands::getRowsPerSubmission(long int size, long int wished)
{
    return java::Math::max(wished, (size + MAXIMUM_SUBMISSIONS - 1) / MAXIMUM_SUBMISSIONS);
}

void
VulkanTimedCommands::start()
{
    numberOfSubmissions = 0;
    VULKAN14_CHECK(vkResetFences(sessionRef->getDevice(), 1, &fence));
    // The command buffers are freed: `begin` makes new ones
    commandPool.deinit();
    commandPool.init(sessionRef->getDevice(), sessionRef->getQueueFamilyIndex());
}

VkCommandBuffer
VulkanTimedCommands::begin()
{
    const VkCommandBuffer cmd = commandPool.createCommandBuffer();
    if (secondsPerTick > 0) {
        const uint32_t timestamp = 2 * static_cast<uint32_t>(numberOfSubmissions);
        vkCmdResetQueryPool(cmd, timestamps, timestamp, 2);
        vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, timestamps, timestamp);
    }
    return cmd;
}

void
VulkanTimedCommands::cmdBarrier(VkCommandBuffer cmd)
{
    VkMemoryBarrier2 barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    barrier.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;
    barrier.srcAccessMask = VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT |
        VK_PIPELINE_STAGE_2_HOST_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT |
        VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_HOST_READ_BIT;
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.memoryBarrierCount = 1;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cmd, &dependency);
}

void
VulkanTimedCommands::submit(VkCommandBuffer cmd, bool isLast)
{
    cmdBarrier(cmd);
    if (secondsPerTick > 0) {
        vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, timestamps,
            2 * static_cast<uint32_t>(numberOfSubmissions) + 1);
    }
    VULKAN14_CHECK(vkEndCommandBuffer(cmd));
    VkSubmitInfo submission{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submission.commandBufferCount = 1;
    submission.pCommandBuffers = &cmd;
    VULKAN14_CHECK(vkQueueSubmit(sessionRef->getQueue(), 1, &submission, isLast ? fence : VK_NULL_HANDLE));
    numberOfSubmissions++;
}

double
VulkanTimedCommands::wait()
{
    const int count = numberOfSubmissions;
    if (count == 0) {
        return 0;
    }
    numberOfSubmissions = 0;
    const VkDevice device = sessionRef->getDevice();
    const long long before = java::System::nanoTime();
    VULKAN14_CHECK(vkWaitForFences(device, 1, &fence, VK_TRUE, ~static_cast<uint64_t>(0)));
    waitingSeconds += 1.0e-9 * static_cast<double>(java::System::nanoTime() - before);
    if (secondsPerTick <= 0) {
        return 0;
    }
    uint64_t ticks[2 * MAXIMUM_SUBMISSIONS];
    VULKAN14_CHECK(vkGetQueryPoolResults(device, timestamps, 0, 2 * static_cast<uint32_t>(count), sizeof(ticks),
        ticks, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT));
    double seconds = 0;
    for (int i = 0; i < count; i++) {
        seconds += secondsPerTick * static_cast<double>((ticks[2 * i + 1] - ticks[2 * i]) & timestampMask);
    }
    return seconds;
}

bool
VulkanTimedCommands::hasClock() const
{
    return secondsPerTick > 0;
}

double
VulkanTimedCommands::getWaitingSeconds() const
{
    return waitingSeconds;
}
