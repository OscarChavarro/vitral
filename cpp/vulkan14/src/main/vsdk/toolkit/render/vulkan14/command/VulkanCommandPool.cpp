
#include "vsdk/toolkit/render/vulkan14/command/VulkanCommandPool.h"
#include "vsdk/toolkit/render/vulkan14/debug/VulkanError.h"
void
VulkanCommandPool::init(VkDevice device, uint32_t familyIndex,
    VkCommandPoolCreateFlags flags, VkQueue defaultQueue)
{
    vkDevice = device;
    VkCommandPoolCreateInfo info = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    info.flags = flags;
    info.queueFamilyIndex = familyIndex;
    VULKAN14_CHECK(vkCreateCommandPool(vkDevice, &info, nullptr, &commandPool));
    if (defaultQueue) {
        vkQueue = defaultQueue;
    } else {
        vkGetDeviceQueue(device, familyIndex, 0, &vkQueue);
    }
}

void
VulkanCommandPool::deinit()
{
    if (commandPool) {
        vkDestroyCommandPool(vkDevice, commandPool, nullptr);
        commandPool = VK_NULL_HANDLE;
    }
    vkDevice = VK_NULL_HANDLE;
}

VkCommandBuffer
VulkanCommandPool::createCommandBuffer(VkCommandBufferLevel level, bool begin,
    VkCommandBufferUsageFlags flags,
    const VkCommandBufferInheritanceInfo *pInheritanceInfo)
{
    VkCommandBufferAllocateInfo allocInfo = {
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    allocInfo.level = level;
    allocInfo.commandPool = commandPool;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer cmd;
    VULKAN14_CHECK(vkAllocateCommandBuffers(vkDevice, &allocInfo, &cmd));

    if (begin) {
        VkCommandBufferBeginInfo beginInfo = {};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = flags;
        beginInfo.pInheritanceInfo = pInheritanceInfo;

        VULKAN14_CHECK(vkBeginCommandBuffer(cmd, &beginInfo));
    }

    return cmd;
}

void
VulkanCommandPool::submitAndWait(size_t count, const VkCommandBuffer *cmds)
{
    for (size_t i = 0; i < count; i++) {
        VULKAN14_CHECK(vkEndCommandBuffer(cmds[i]));
    }

    VkSubmitInfo submit = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.pCommandBuffers = cmds;
    submit.commandBufferCount = (uint32_t)count;
    VULKAN14_CHECK(vkQueueSubmit(vkQueue, 1, &submit, VK_NULL_HANDLE));
    VULKAN14_CHECK(vkQueueWaitIdle(vkQueue));
    vkFreeCommandBuffers(vkDevice, commandPool, (uint32_t)count, cmds);
}
