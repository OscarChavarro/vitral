#include "vsdk/toolkit/render/vulkan14/common/VulkanUnsignedMath.h"
#include "vsdk/toolkit/render/vulkan14/memory/memoryLowLevelAllocator/VulkanDeviceMemoryUsage.h"

VulkanDeviceMemoryUsage::VulkanDeviceMemoryUsage()
    : requestedBytes(0), peakRequestedBytes(0), committedBytes(0), peakCommittedBytes(0),
      downgradedBytes(0)
{
}

void
VulkanDeviceMemoryUsage::addRequested(VkDeviceSize bytes)
{
    requestedBytes += bytes;
    peakRequestedBytes = VulkanUnsignedMath::max(peakRequestedBytes, requestedBytes);
}

void
VulkanDeviceMemoryUsage::removeRequested(VkDeviceSize bytes)
{
    requestedBytes -= bytes;
}

void
VulkanDeviceMemoryUsage::addCommitted(VkDeviceSize bytes)
{
    committedBytes += bytes;
    peakCommittedBytes = VulkanUnsignedMath::max(peakCommittedBytes, committedBytes);
}

void
VulkanDeviceMemoryUsage::removeCommitted(VkDeviceSize bytes)
{
    committedBytes -= bytes;
}

void
VulkanDeviceMemoryUsage::addDowngraded(VkDeviceSize bytes)
{
    downgradedBytes += bytes;
}

VkDeviceSize
VulkanDeviceMemoryUsage::getRequestedBytes() const
{
    return requestedBytes;
}

VkDeviceSize
VulkanDeviceMemoryUsage::getPeakRequestedBytes() const
{
    return peakRequestedBytes;
}

VkDeviceSize
VulkanDeviceMemoryUsage::getCommittedBytes() const
{
    return committedBytes;
}

VkDeviceSize
VulkanDeviceMemoryUsage::getPeakCommittedBytes() const
{
    return peakCommittedBytes;
}

VkDeviceSize
VulkanDeviceMemoryUsage::getDowngradedBytes() const
{
    return downgradedBytes;
}

java::String
VulkanDeviceMemoryUsage::toMegabytes(VkDeviceSize bytes)
{
    return java::String::format("%.1f MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
}
