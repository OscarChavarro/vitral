#include <cfloat>
#include "java/util/ArrayList.txx"

#include "render/common/SceneBindings.h"
#include "render/scene/VulkanSceneRenderer.h"
#include "vsdk/toolkit/render/vulkan14/buffer/VulkanBuffers.h"
#include "vsdk/toolkit/render/vulkan14/command/VulkanCommandPool.h"
#include "vsdk/toolkit/render/vulkan14/image/VulkanImages.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

VulkanSceneRenderer::VulkanSceneRenderer()
    : vkDevice(VK_NULL_HANDLE), queueFamilyIndex(0), resourceAllocator(nullptr),
      descriptorPool(VK_NULL_HANDLE), descriptorSetLayout(VK_NULL_HANDLE),
      descriptorSet(VK_NULL_HANDLE)
{
}

void
VulkanSceneRenderer::init(VkDevice device, uint32_t inQueueFamilyIndex,
    VulkanResourceAllocator *allocator)
{
    vkDevice = device;
    queueFamilyIndex = inQueueFamilyIndex;
    resourceAllocator = allocator;
}

void
VulkanSceneRenderer::uploadModel(const Scene &scene, ObjSceneData &loaded)
{
    (void)scene;
    VulkanCommandPool commandPool(vkDevice, queueFamilyIndex);
    VkCommandBuffer cmd = commandPool.createCommandBuffer();
    const VkBufferUsageFlags flag = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    const VkBufferUsageFlags rayTracingFlags = flag |
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;

    VulkanObjectBuffers buffers;
    buffers.vertexBuffer = resourceAllocator->createBuffer(cmd, loaded.vertices,
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | rayTracingFlags);
    buffers.indexBuffer = resourceAllocator->createBuffer(cmd, loaded.indices,
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT | rayTracingFlags);
    buffers.matColorBuffer = resourceAllocator->createBuffer(cmd,
        loaded.materials, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | flag);
    buffers.matIndexBuffer = resourceAllocator->createBuffer(cmd,
        loaded.materialIndices, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | flag);

    // Material textures are not used yet: every object samples one white
    // texel, so the descriptor array is never empty.
    const uint32_t txtOffset = static_cast<uint32_t>(textures.size());
    if (textures.size() == 0) {
        createDefaultTexture(cmd);
    }
    commandPool.submitAndWait(cmd);
    resourceAllocator->finalizeAndReleaseStaging();

    ObjDesc desc;
    desc.txtOffset = static_cast<int>(txtOffset);
    desc.vertexAddress = VulkanBuffers::getBufferDeviceAddress(
        vkDevice, buffers.vertexBuffer.buffer);
    desc.indexAddress = VulkanBuffers::getBufferDeviceAddress(
        vkDevice, buffers.indexBuffer.buffer);
    desc.materialAddress = VulkanBuffers::getBufferDeviceAddress(
        vkDevice, buffers.matColorBuffer.buffer);
    desc.materialIndexAddress = VulkanBuffers::getBufferDeviceAddress(
        vkDevice, buffers.matIndexBuffer.buffer);

    objectBuffers.add(buffers);
    objDescs.add(desc);
}

void
VulkanSceneRenderer::createDefaultTexture(VkCommandBuffer cmd)
{
    VkSamplerCreateInfo samplerCreateInfo{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    samplerCreateInfo.minFilter = VK_FILTER_LINEAR;
    samplerCreateInfo.magFilter = VK_FILTER_LINEAR;
    samplerCreateInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    samplerCreateInfo.maxLod = FLT_MAX;

    const uint8_t white[4] = {255, 255, 255, 255};
    VkExtent2D size;
    size.width = 1;
    size.height = 1;
    VkImageCreateInfo imageCreateInfo =
        VulkanImages::makeImage2DCreateInfo(size, VK_FORMAT_R8G8B8A8_SRGB);
    VulkanImageResource image = resourceAllocator->createImage(
        cmd, sizeof(white), white, imageCreateInfo);
    VkImageViewCreateInfo viewInfo =
        VulkanImages::makeImageViewCreateInfo(image.image, imageCreateInfo);
    VulkanTextureResource texture =
        resourceAllocator->createTexture(image, viewInfo, samplerCreateInfo);
    VulkanImages::cmdBarrierImageLayout(cmd, texture.image,
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    textures.add(texture);
}

void
VulkanSceneRenderer::createDescriptorSet()
{
    VulkanCommandPool commandPool(vkDevice, queueFamilyIndex);
    VkCommandBuffer cmd = commandPool.createCommandBuffer();
    objDescBuffer = resourceAllocator->createBuffer(
        cmd, objDescs, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    commandPool.submitAndWait(cmd);
    resourceAllocator->finalizeAndReleaseStaging();

    bindings.addBinding(SceneBindings::eObjDescs,
        VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1,
        VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT |
            VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR);
    bindings.addBinding(SceneBindings::eTextures,
        VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        static_cast<uint32_t>(textures.size()),
        VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR);
    descriptorSetLayout = bindings.createLayout(vkDevice);
    descriptorPool = bindings.createPool(vkDevice, 1);
    descriptorSet = VulkanDescriptorSetBindings::allocateDescriptorSet(
        vkDevice, descriptorPool, descriptorSetLayout);

    VkDescriptorBufferInfo objDescInfo{objDescBuffer.buffer, 0, VK_WHOLE_SIZE};
    java::ArrayList<VkDescriptorImageInfo> imageInfos;
    for (long int i = 0; i < textures.size(); i++) {
        imageInfos.add(textures.get(i).descriptor);
    }
    java::ArrayList<VkWriteDescriptorSet> writes;
    writes.add(bindings.makeWrite(
        descriptorSet, SceneBindings::eObjDescs, &objDescInfo));
    writes.add(bindings.makeWriteArray(
        descriptorSet, SceneBindings::eTextures, ArrayListStorage::data(imageInfos)));
    vkUpdateDescriptorSets(vkDevice, static_cast<uint32_t>(writes.size()),
        ArrayListStorage::data(writes), 0, nullptr);
}

void
VulkanSceneRenderer::toBlasInputs(
    const Scene &scene, java::ArrayList<VulkanBlasInput> &outInputs) const
{
    outInputs.clear();
    for (long int i = 0; i < objectBuffers.size(); i++) {
        const ObjModel &model = scene.objModels.get(i);
        outInputs.add(objectBuffers.get(i).toBlasInput(
            vkDevice, model.nbIndices, model.nbVertices));
    }
}

void
VulkanSceneRenderer::destroy()
{
    if (vkDevice == VK_NULL_HANDLE) {
        return;
    }
    vkDestroyDescriptorPool(vkDevice, descriptorPool, nullptr);
    vkDestroyDescriptorSetLayout(vkDevice, descriptorSetLayout, nullptr);
    descriptorPool = VK_NULL_HANDLE;
    descriptorSetLayout = VK_NULL_HANDLE;
    descriptorSet = VK_NULL_HANDLE;

    resourceAllocator->destroy(objDescBuffer);
    for (long int i = 0; i < objectBuffers.size(); i++) {
        VulkanObjectBuffers &buffers = objectBuffers.get(i);
        resourceAllocator->destroy(buffers.vertexBuffer);
        resourceAllocator->destroy(buffers.indexBuffer);
        resourceAllocator->destroy(buffers.matColorBuffer);
        resourceAllocator->destroy(buffers.matIndexBuffer);
    }
    objectBuffers.clear();
    objDescs.clear();
    for (long int i = 0; i < textures.size(); i++) {
        resourceAllocator->destroy(textures.get(i));
    }
    textures.clear();
}

VkDescriptorSetLayout
VulkanSceneRenderer::getDescriptorSetLayout() const
{
    return descriptorSetLayout;
}

VkDescriptorSet
VulkanSceneRenderer::getDescriptorSet() const
{
    return descriptorSet;
}
