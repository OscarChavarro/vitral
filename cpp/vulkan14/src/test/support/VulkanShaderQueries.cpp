#include <cstring>

#include "java/util/ArrayList.txx"

#include "support/VulkanShaderQueries.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanComputeDevice.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"

VulkanShaderQueries::VulkanShaderQueries(VulkanSession &inSession, bool inIsDoublePrecision,
    const java::String &inShader, int inQuerySize, int inAnswerSize)
    : session(inSession), isDoublePrecision(inIsDoublePrecision), shader(inShader),
      querySize(inQuerySize), answerSize(inAnswerSize), accelerationStructure(VK_NULL_HANDLE)
{
    sceneBuffers.init(session.getAllocator());
}

VulkanShaderQueries::~VulkanShaderQueries()
{
    pipeline.destroy();
    sceneBuffers.destroy();
}

VulkanSession *
VulkanShaderQueries::getSharedSession()
{
    // Never deleted: a static object would be destroyed after the driver,
    // which releases its own state when the process ends
    static VulkanSession *session = nullptr;
    if (session == nullptr) {
        session = new VulkanSession();
        session->getSpirvReader().addSearchPath("build/etc/spir-v");
        session->init(true); // With ray queries where the device has them
    }
    return session->isInitialized() ? session : nullptr;
}

bool
VulkanShaderQueries::load(const VulkanGeometryTables &tables, int csgBodies,
    VkAccelerationStructureKHR inAccelerationStructure)
{
    accelerationStructure = inAccelerationStructure;
    VkCommandBuffer cmd = session.getCommandPool().createCommandBuffer();
    sceneBuffers.upload(cmd, tables, isDoublePrecision);
    session.submitAndWait(cmd);

    VulkanSceneBuffers::addBindings(pipeline.getBindings(), VK_SHADER_STAGE_COMPUTE_BIT);
    pipeline.getBindings().addBinding(
        5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT);
    pipeline.getBindings().addBinding(
        6, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT);
    if (accelerationStructure != VK_NULL_HANDLE) {
        pipeline.getBindings().addBinding(ACCELERATION_STRUCTURE_BINDING,
            VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VK_SHADER_STAGE_COMPUTE_BIT);
    }
    pipeline.addSpecializationConstant(0, tables.getGeometryTypes());
    pipeline.addSpecializationConstant(1, static_cast<uint32_t>(csgBodies));
    return pipeline.create(session.getDevice(), session.getPipelineCache(), session.getSpirvReader(),
        VulkanComputeDevice::getShaderFile(
            shader, isDoublePrecision, accelerationStructure != VK_NULL_HANDLE),
        3 * sizeof(int32_t));
}

template <class T>
bool
VulkanShaderQueries::runAs(int kind, int target, const java::ArrayList<double> &queries,
    java::ArrayList<double> &outAnswers)
{
    java::ArrayList<T> values(queries.size());
    for (long int i = 0; i < queries.size(); i++) {
        values.add(static_cast<T>(queries.get(i)));
    }
    const int32_t constants[3] = {
        kind, static_cast<int32_t>(queries.size() / querySize), target};
    const long int answerValues = static_cast<long int>(constants[1]) * answerSize;
    const VkDeviceSize answerBytes = sizeof(T) * answerValues;

    VulkanResourceAllocator *allocator = session.getAllocator();
    VkCommandBuffer cmd = session.getCommandPool().createCommandBuffer();
    VulkanBufferResource queryBuffer =
        allocator->createBuffer(cmd, values, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    VulkanBufferResource answerBuffer = allocator->createBuffer(answerBytes,
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT |
            VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
    VkMemoryBarrier2 barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    barrier.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
    barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT;
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.memoryBarrierCount = 1;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cmd, &dependency);

    java::ArrayList<VkDescriptorBufferInfo> buffers;
    for (uint32_t i = 0; i < VulkanSceneBuffers::BINDING_COUNT; i++) {
        buffers.add(sceneBuffers.getDescriptor(i));
    }
    buffers.add({queryBuffer.buffer, 0, VK_WHOLE_SIZE});
    buffers.add({answerBuffer.buffer, 0, VK_WHOLE_SIZE});
    if (accelerationStructure != VK_NULL_HANDLE) {
        pipeline.cmdBind(cmd, buffers, accelerationStructure);
    }
    else {
        pipeline.cmdBind(cmd, buffers);
    }
    pipeline.cmdPushConstants(cmd, constants);
    vkCmdDispatch(cmd, static_cast<uint32_t>(constants[1] + 31) / 32, 1, 1);
    barrier.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    barrier.srcAccessMask = VK_ACCESS_2_SHADER_WRITE_BIT;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
    vkCmdPipelineBarrier2(cmd, &dependency);
    session.submitAndWait(cmd);

    outAnswers.clear();
    const T *answers = static_cast<const T *>(allocator->map(answerBuffer));
    for (long int i = 0; answers != nullptr && i < answerValues; i++) {
        outAnswers.add(static_cast<double>(answers[i]));
    }
    allocator->unmap(answerBuffer);
    allocator->destroy(queryBuffer);
    allocator->destroy(answerBuffer);
    return outAnswers.size() == answerValues;
}

bool
VulkanShaderQueries::run(int kind, int target, const java::ArrayList<double> &queries,
    java::ArrayList<double> &outAnswers)
{
    return isDoublePrecision ? runAs<double>(kind, target, queries, outAnswers) :
                               runAs<float>(kind, target, queries, outAnswers);
}
