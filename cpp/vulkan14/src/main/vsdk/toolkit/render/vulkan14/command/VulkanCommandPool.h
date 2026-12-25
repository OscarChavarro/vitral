#ifndef __VULKAN_COMMAND_POOL__
#define __VULKAN_COMMAND_POOL__

#include <cstddef>
#include <vulkan/vulkan_core.h>

class VulkanCommandPool {
  public:
    VulkanCommandPool(VulkanCommandPool const &) = delete;
    VulkanCommandPool &operator=(VulkanCommandPool const &) = delete;

    VulkanCommandPool() {}
    ~VulkanCommandPool() { deinit(); }

    VulkanCommandPool(VkDevice device, uint32_t familyIndex,
        VkCommandPoolCreateFlags flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
        VkQueue defaultQueue = VK_NULL_HANDLE)
    {
        init(device, familyIndex, flags, defaultQueue);
    }

    void init(VkDevice device, uint32_t familyIndex,
        VkCommandPoolCreateFlags flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
        VkQueue defaultQueue = VK_NULL_HANDLE);
    void deinit();

    VkCommandBuffer createCommandBuffer(
        VkCommandBufferLevel level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        bool begin = true,
        VkCommandBufferUsageFlags flags =
            VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
        const VkCommandBufferInheritanceInfo *pInheritanceInfo = nullptr);

    VkCommandPool
    getCommandPool() const
    {
        return commandPool;
    }

    void submitAndWait(size_t count, const VkCommandBuffer *cmds);
    void
    submitAndWait(VkCommandBuffer cmd)
    {
        submitAndWait(1, &cmd);
    }

  protected:
    VkDevice vkDevice = VK_NULL_HANDLE;
    VkQueue vkQueue = VK_NULL_HANDLE;
    VkCommandPool commandPool = VK_NULL_HANDLE;
};

#endif
