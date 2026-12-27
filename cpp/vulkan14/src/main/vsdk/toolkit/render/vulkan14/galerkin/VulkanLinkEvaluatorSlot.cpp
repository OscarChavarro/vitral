#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/vulkan14/galerkin/VulkanLinkEvaluatorSlot.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanTableBuffers.h"

VulkanLinkEvaluatorSlot::VulkanLinkEvaluatorSlot()
    : sessionRef(nullptr), doublePrecision(false),
      pairWords(nullptr), summaryWords(nullptr), evaluationNumbers(nullptr), capacity(0), capacityStride(0),
      numberOfPairs(0), evaluationStride(0)
{
}

VulkanLinkEvaluatorSlot::~VulkanLinkEvaluatorSlot()
{
    destroy();
}

void
VulkanLinkEvaluatorSlot::init(VulkanSession *inSessionRef, bool isDoublePrecision)
{
    sessionRef = inSessionRef;
    doublePrecision = isDoublePrecision;
    commands.init(sessionRef);
    summaries.init(sessionRef->getAllocator());
    evaluations.init(sessionRef->getAllocator());
}

void
VulkanLinkEvaluatorSlot::releaseBuffers()
{
    if (capacity == 0) {
        return;
    }
    VulkanResourceAllocator *allocator = sessionRef->getAllocator();
    allocator->unmap(hostPairs);
    allocator->destroy(hostPairs);
    allocator->destroy(devicePairs);
    summaries.unmap();
    summaries.destroy();
    evaluations.unmap();
    evaluations.destroy();
    capacity = 0;
}

void
VulkanLinkEvaluatorSlot::destroy()
{
    if (sessionRef == nullptr) {
        return;
    }
    releaseBuffers();
    commands.destroy();
    sessionRef = nullptr;
}

void
VulkanLinkEvaluatorSlot::place(int inNumberOfPairs, int inEvaluationStride)
{
    numberOfPairs = inNumberOfPairs;
    evaluationStride = inEvaluationStride;
    if (numberOfPairs <= capacity && evaluationStride <= capacityStride) {
        return;
    }
    releaseBuffers();
    const VkDeviceSize pairBytes = VulkanTableBuffers::getArrayBytes(numberOfPairs, 2 * sizeof(uint32_t));
    if (!sessionRef->hasMemoryFor(pairBytes)) {
        Logger::reportMessage("VulkanLinkEvaluatorSlot", Logger::FATAL_ERROR, "",
            java::String("The pairs of a group do not fit in the device: ") + sessionRef->getProblem());
        return;
    }
    VulkanResourceAllocator *allocator = sessionRef->getAllocator();
    hostPairs = allocator->createBuffer(pairBytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    pairWords = static_cast<uint32_t *>(allocator->map(hostPairs));
    devicePairs = allocator->createBuffer(pairBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    summaries.resize(VulkanTableBuffers::getArrayBytes(numberOfPairs, sizeof(uint32_t)));
    summaryWords = static_cast<const uint32_t *>(summaries.map());
    evaluations.resize(VulkanTableBuffers::getArrayBytes(static_cast<long int>(numberOfPairs) * evaluationStride,
        doublePrecision ? sizeof(double) : sizeof(float)));
    evaluationNumbers = evaluations.map();
    capacity = numberOfPairs;
    capacityStride = evaluationStride;
}

void
VulkanLinkEvaluatorSlot::setPair(int pair, int receiver, int source, bool unoccluded)
{
    pairWords[2L * pair] = static_cast<uint32_t>(receiver);
    pairWords[2L * pair + 1] = static_cast<uint32_t>(source) | (unoccluded ? UNOCCLUDED : 0u);
}

LinkEvaluation
VulkanLinkEvaluatorSlot::getEvaluation(int pair) const
{
    const uint32_t word = summaryWords[pair];
    return LinkEvaluation(VulkanTableBuffers::readNumber(
                              evaluationNumbers, static_cast<long int>(pair) * evaluationStride, doublePrecision),
        static_cast<int>(word >> 11 & 511u), static_cast<int>(word >> 20 & 511u),
        static_cast<unsigned char>(word & 255u), static_cast<InteractionEvaluationCode>(word >> 8 & 7u));
}

void
VulkanLinkEvaluatorSlot::copyCoefficients(int pair, int count, double *coefficientsRef) const
{
    const long int first = static_cast<long int>(pair) * evaluationStride + 1;
    for (int i = 0; i < count; i++) {
        coefficientsRef[i] = VulkanTableBuffers::readNumber(evaluationNumbers, first + i, doublePrecision);
    }
}

int
VulkanLinkEvaluatorSlot::getNumberOfPairs() const
{
    return numberOfPairs;
}

int
VulkanLinkEvaluatorSlot::getEvaluationStride() const
{
    return evaluationStride;
}

VulkanTimedCommands *
VulkanLinkEvaluatorSlot::getCommands()
{
    return &commands;
}

const VulkanTimedCommands *
VulkanLinkEvaluatorSlot::getCommands() const
{
    return &commands;
}

void
VulkanLinkEvaluatorSlot::cmdCopy(VkCommandBuffer cmd) const
{
    VkBufferCopy region{};
    region.size = static_cast<VkDeviceSize>(numberOfPairs) * 2 * sizeof(uint32_t);
    vkCmdCopyBuffer(cmd, hostPairs.buffer, devicePairs.buffer, 1, &region);
    VulkanTimedCommands::cmdBarrier(cmd);
}

void
VulkanLinkEvaluatorSlot::addDescriptors(java::ArrayList<VkDescriptorBufferInfo> &outBuffers) const
{
    outBuffers.add({devicePairs.buffer, 0, VK_WHOLE_SIZE});
    outBuffers.add(summaries.getDescriptor());
    outBuffers.add(evaluations.getDescriptor());
}
