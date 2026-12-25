
#include "vsdk/toolkit/render/vulkan14/samplers/VulkanSamplerPool.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"
#include <cstdio>

VulkanSamplerPool::VulkanSamplerPool() = default;

VulkanSamplerPool::~VulkanSamplerPool()
{
    deinit();
}

void
VulkanSamplerPool::deinit()
{
    if (!vkDevice) {
        return;
    }

    for (long int i = 0; i < vectorSamplerPoolEntry.size(); i++) {
        if (vectorSamplerPoolEntry.get(i).sampler) {
            vkDestroySampler(vkDevice, vectorSamplerPoolEntry.get(i).sampler, nullptr);
        }
    }

    uint32TFreeIndex = ~0;
    vectorSamplerPoolEntry.clear();
    unorderedMapVkSamplerToUint32T.clear();
    unorderedMapSamplerStateToUint32T.clear();
    vkDevice = nullptr;
}

VkSampler
VulkanSamplerPool::acquireSampler(const VkSamplerCreateInfo &createInfo)
{
    VulkanSamplerState state;
    state.createInfo = createInfo;
    state.createInfo.pNext = nullptr;

    {
        ReentrantLockGuard guard(lockSamplerPool);

        const uint32_t *existingIndex =
            unorderedMapSamplerStateToUint32T.get(state);
        if (existingIndex == nullptr) {
            uint32_t index = 0;
            if (uint32TFreeIndex != ~0u) {
                index = uint32TFreeIndex;
                uint32TFreeIndex = vectorSamplerPoolEntry.get(index).nextFreeIndex;
            } else {
                index = (uint32_t)vectorSamplerPoolEntry.size();
                vectorSamplerPoolEntry.add(VulkanSamplerPoolEntry{});
            }

            VkSampler sampler;
            VkResult result =
                vkCreateSampler(vkDevice, &createInfo, nullptr, &sampler);
            if (!(result == VK_SUCCESS)) {
                fprintf(
                    stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
            }

            vectorSamplerPoolEntry.get(index).refCount = 1;
            vectorSamplerPoolEntry.get(index).sampler = sampler;
            vectorSamplerPoolEntry.get(index).state = state;

            unorderedMapSamplerStateToUint32T.put(state, index);
            unorderedMapVkSamplerToUint32T.put(sampler, index);

            return sampler;
        }

        vectorSamplerPoolEntry.get(*existingIndex).refCount++;
        return vectorSamplerPoolEntry.get(*existingIndex).sampler;
    }
}

void
VulkanSamplerPool::releaseSampler(VkSampler sampler)
{
    ReentrantLockGuard guard(lockSamplerPool);

    const uint32_t *foundIndex = unorderedMapVkSamplerToUint32T.get(sampler);
    if (foundIndex == nullptr) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
        return;
    }
    const uint32_t index = *foundIndex;

    VulkanSamplerPoolEntry &entry = vectorSamplerPoolEntry.get(index);

    if (!(entry.sampler == sampler)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }
    if (!(entry.refCount)) {
        fprintf(stderr, "Assertion failed (%s:%d)\n", __FILE__, __LINE__);
    }

    entry.refCount--;

    if (!entry.refCount) {
        vkDestroySampler(vkDevice, sampler, nullptr);
        entry.sampler = nullptr;
        entry.nextFreeIndex = uint32TFreeIndex;
        uint32TFreeIndex = index;

        unorderedMapSamplerStateToUint32T.remove(entry.state);
        unorderedMapVkSamplerToUint32T.remove(sampler);
    }
}
