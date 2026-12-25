#include <cstdio>
#include "java/util/ArrayList.txx"

#include "render/scene/VulkanComputeSceneRenderer.h"
#include "render/scene/VulkanObjectInstanceRenderer.h"
#include "vsdk/toolkit/render/vulkan14/command/VulkanCommandPool.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

VulkanComputeSceneRenderer::VulkanComputeSceneRenderer()
    : vkDevice(VK_NULL_HANDLE), queueFamilyIndex(0), resourceAllocator(nullptr),
      instancesDirty(false), created(false)
{
}

void
VulkanComputeSceneRenderer::init(VkDevice device, uint32_t inQueueFamilyIndex,
    VulkanResourceAllocator *allocator)
{
    vkDevice = device;
    queueFamilyIndex = inQueueFamilyIndex;
    resourceAllocator = allocator;
    accelerationStructure.init(device, inQueueFamilyIndex, allocator);
}

void
VulkanComputeSceneRenderer::addModel(const ObjSceneData &loaded)
{
    const int32_t vertexOffset = static_cast<int32_t>(vertices.size());
    const int32_t materialOffset = static_cast<int32_t>(materials.size());
    const int32_t triangleOffset = static_cast<int32_t>(triangles.size() / 4);
    const long int vertexCount = loaded.vertices.size();
    const long int triangleCount = loaded.indices.size() / 3;

    java::ArrayList<float> positions(vertexCount > 0 ? 3 * vertexCount : 1);
    for (long int i = 0; i < vertexCount; i++) {
        const AppVertex &v = loaded.vertices.get(i);
        ComputeVertex record;
        record.pos[0] = v.pos.x();
        record.pos[1] = v.pos.y();
        record.pos[2] = v.pos.z();
        record.pos[3] = 1.0f;
        record.nrm[0] = v.nrm.x();
        record.nrm[1] = v.nrm.y();
        record.nrm[2] = v.nrm.z();
        record.nrm[3] = 0.0f;
        vertices.add(record);
        positions.add(record.pos[0]);
        positions.add(record.pos[1]);
        positions.add(record.pos[2]);
    }
    for (long int i = 0; i < loaded.materials.size(); i++) {
        materials.add(ComputeMaterial::fromWaveFront(loaded.materials.get(i)));
    }
    for (long int t = 0; t < triangleCount; t++) {
        for (int k = 0; k < 3; k++) {
            triangles.add(vertexOffset +
                static_cast<int32_t>(loaded.indices.get(3 * t + k)));
        }
        int32_t material = 0;
        if (t < loaded.materialIndices.size()) {
            material = loaded.materialIndices.get(t);
        }
        triangles.add(materialOffset + material);
    }
    meshes.add(triangleOffset);
    meshes.add(static_cast<int32_t>(triangleCount));
    meshes.add(0);
    meshes.add(0);

    java::ArrayList<uint32_t> &indices =
        const_cast<java::ArrayList<uint32_t> &>(loaded.indices);
    accelerationStructure.addTriangleMesh(ArrayListStorage::data(positions), 3 * sizeof(float),
        static_cast<uint32_t>(vertexCount), ArrayListStorage::data(indices),
        static_cast<uint32_t>(indices.size()));
}

bool
VulkanComputeSceneRenderer::createBuffers(const Scene &scene)
{
    java::ArrayList<VulkanTlasInstance> instances;
    VulkanObjectInstanceRenderer::toTlasInstances(scene, instances);
    if (!accelerationStructure.build(instances)) {
        return false;
    }

    // Storage buffers cannot be empty.
    if (vertices.size() == 0) {
        ComputeVertex unused = {{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f, 0.0f}};
        vertices.add(unused);
    }
    if (triangles.size() == 0) {
        for (int k = 0; k < 4; k++) {
            triangles.add(0);
        }
    }
    if (materials.size() == 0) {
        materials.add(ComputeMaterial::fromWaveFront(WaveFrontMaterial()));
    }
    if (meshes.size() == 0) {
        for (int k = 0; k < 4; k++) {
            meshes.add(0);
        }
    }

    const VkBufferUsageFlags storage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    VulkanCommandPool commandPool(vkDevice, queueFamilyIndex);
    VkCommandBuffer cmd = commandPool.createCommandBuffer();
    vertexBuffer = resourceAllocator->createBuffer(cmd, vertices, storage);
    triangleBuffer = resourceAllocator->createBuffer(cmd, triangles, storage);
    materialBuffer = resourceAllocator->createBuffer(cmd, materials, storage);
    meshBuffer = resourceAllocator->createBuffer(cmd, meshes, storage);
    commandPool.submitAndWait(cmd);
    resourceAllocator->finalizeAndReleaseStaging();
    created = true;
    instancesDirty = false;
    return true;
}

void
VulkanComputeSceneRenderer::markInstancesDirty()
{
    instancesDirty = true;
}

void
VulkanComputeSceneRenderer::cmdUpdateInstances(
    VkCommandBuffer cmd, const Scene &scene)
{
    if (!instancesDirty || !created) {
        return;
    }
    java::ArrayList<VulkanTlasInstance> instances;
    VulkanObjectInstanceRenderer::toTlasInstances(scene, instances);
    accelerationStructure.cmdUpdateInstances(cmd, instances);
    instancesDirty = false;
}

VkDeviceSize
VulkanComputeSceneRenderer::shadingMemorySize() const
{
    return sizeof(ComputeVertex) * vertices.size() +
        sizeof(int32_t) * triangles.size() +
        sizeof(ComputeMaterial) * materials.size() +
        sizeof(int32_t) * meshes.size();
}

void
VulkanComputeSceneRenderer::printStatistics() const
{
    accelerationStructure.printStatistics();
    const VkDeviceSize total =
        shadingMemorySize() + accelerationStructure.getDeviceMemorySize();
    printf("Compute scene: %ld vertices, %ld materials, %.1f KiB of shading "
           "data, %.1f KiB in total\n",
        vertices.size(), materials.size(),
        static_cast<double>(shadingMemorySize()) / 1024.0,
        static_cast<double>(total) / 1024.0);
}

void
VulkanComputeSceneRenderer::destroy()
{
    if (vkDevice == VK_NULL_HANDLE) {
        return;
    }
    accelerationStructure.destroy();
    if (created) {
        resourceAllocator->destroy(vertexBuffer);
        resourceAllocator->destroy(triangleBuffer);
        resourceAllocator->destroy(materialBuffer);
        resourceAllocator->destroy(meshBuffer);
    }
    created = false;
    vertices.clear();
    triangles.clear();
    materials.clear();
    meshes.clear();
    vkDevice = VK_NULL_HANDLE;
}

const VulkanComputeAccelerationStructure &
VulkanComputeSceneRenderer::getAccelerationStructure() const
{
    return accelerationStructure;
}

VkDescriptorBufferInfo
VulkanComputeSceneRenderer::describe(const VulkanBufferResource &buffer)
{
    VkDescriptorBufferInfo info;
    info.buffer = buffer.buffer;
    info.offset = 0;
    info.range = VK_WHOLE_SIZE;
    return info;
}

VkDescriptorBufferInfo
VulkanComputeSceneRenderer::getVertexBuffer() const
{
    return describe(vertexBuffer);
}

VkDescriptorBufferInfo
VulkanComputeSceneRenderer::getTriangleBuffer() const
{
    return describe(triangleBuffer);
}

VkDescriptorBufferInfo
VulkanComputeSceneRenderer::getMaterialBuffer() const
{
    return describe(materialBuffer);
}

VkDescriptorBufferInfo
VulkanComputeSceneRenderer::getMeshBuffer() const
{
    return describe(meshBuffer);
}

void
VulkanComputeSceneRenderer::cmdResetCounters(VkCommandBuffer cmd)
{
    accelerationStructure.cmdResetCounters(cmd);
}

void
VulkanComputeSceneRenderer::cmdMakeCountersAvailable(VkCommandBuffer cmd)
{
    accelerationStructure.cmdMakeCountersAvailable(cmd);
}

void
VulkanComputeSceneRenderer::readCounters(
    VulkanComputeTraversalCounters &outCounters) const
{
    accelerationStructure.readCounters(outCounters);
}
