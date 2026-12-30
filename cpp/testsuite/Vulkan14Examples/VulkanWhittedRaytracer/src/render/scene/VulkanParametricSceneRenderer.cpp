#include <cstdio>
#include "java/util/ArrayList.txx"

#include "render/scene/VulkanParametricSceneRenderer.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/render/vulkan14/command/VulkanCommandPool.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

VulkanParametricSceneRenderer::VulkanParametricSceneRenderer()
    : vkDevice(VK_NULL_HANDLE), queueFamilyIndex(0), resourceAllocator(nullptr),
      sphereCount(0), infinitePlaneCount(0), created(false)
{
}

void
VulkanParametricSceneRenderer::init(VkDevice device,
    uint32_t inQueueFamilyIndex, VulkanResourceAllocator *allocator)
{
    vkDevice = device;
    queueFamilyIndex = inQueueFamilyIndex;
    resourceAllocator = allocator;
}

WaveFrontMaterial
VulkanParametricSceneRenderer::materialOf(
    const Scene &scene, uint32_t instanceIndex)
{
    const ObjModel &model =
        scene.objModels.get(scene.instances.get(instanceIndex).objIndex);
    if (model.materialsHost.size() == 0) {
        return WaveFrontMaterial();
    }
    return model.materialsHost.get(0);
}

uint32_t
VulkanParametricSceneRenderer::hitGroupOf(
    const Scene &scene, uint32_t instanceIndex)
{
    return scene.instances.get(instanceIndex).sbtRecordOffset;
}

bool
VulkanParametricSceneRenderer::isSupported(const Geometry *geometry)
{
    return dynamic_cast<const Sphere *>(geometry) != nullptr ||
        dynamic_cast<const InfinitePlane *>(geometry) != nullptr;
}

/**
First three rows of the inverse of the instance transform: world to local,
as `AffinePlacement::getInverse` of a vitral `SimpleBody`
*/
static void
inversePlacement(const Matrix4x4f &transform, float outInverse[12])
{
    const Matrix4x4f inverse = transform.inverse();
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 4; column++) {
            outInverse[row * 4 + column] = inverse.get(row, column);
        }
    }
}

void
VulkanParametricSceneRenderer::buildRecords(const Scene &scene)
{
    spheres.clear();
    infinitePlanes.clear();
    int32_t material = 0;
    for (long int i = 0; i < scene.parametricGeometries.size(); i++) {
        const ParametricGeometry &parametric = scene.parametricGeometries.get(i);
        const Sphere *sphere = dynamic_cast<const Sphere *>(parametric.geometry);
        if (sphere == nullptr) {
            continue;
        }
        ComputeSphere record;
        inversePlacement(scene.instances.get(parametric.instanceIndex).transform,
            record.inverse);
        record.radius = static_cast<float>(sphere->getRadius());
        record.radiusSquared = static_cast<float>(sphere->getRadiusSquared());
        record.material = material++;
        record.hitGroup = static_cast<int32_t>(
            hitGroupOf(scene, parametric.instanceIndex));
        spheres.add(record);
    }
    for (long int i = 0; i < scene.parametricGeometries.size(); i++) {
        const ParametricGeometry &parametric = scene.parametricGeometries.get(i);
        const InfinitePlane *plane =
            dynamic_cast<const InfinitePlane *>(parametric.geometry);
        if (plane == nullptr) {
            continue;
        }
        ComputeInfinitePlane record;
        inversePlacement(scene.instances.get(parametric.instanceIndex).transform,
            record.inverse);
        // Raw coefficients, as InfinitePlane keeps them
        const Vector3Dd coefficients = plane->getCoefficients();
        record.coefficientA = static_cast<float>(coefficients.x());
        record.coefficientB = static_cast<float>(coefficients.y());
        record.coefficientC = static_cast<float>(coefficients.z());
        record.coefficientD = static_cast<float>(plane->getConstantCoefficient());
        record.material = material++;
        record.hitGroup = static_cast<int32_t>(
            hitGroupOf(scene, parametric.instanceIndex));
        record.unused[0] = 0;
        record.unused[1] = 0;
        infinitePlanes.add(record);
    }
}

bool
VulkanParametricSceneRenderer::createBuffers(const Scene &scene)
{
    buildRecords(scene);
    sphereCount = static_cast<uint32_t>(spheres.size());
    infinitePlaneCount = static_cast<uint32_t>(infinitePlanes.size());
    // Same order as the records: spheres, then infinite planes
    materials.clear();
    for (long int i = 0; i < scene.parametricGeometries.size(); i++) {
        const ParametricGeometry &parametric = scene.parametricGeometries.get(i);
        if (dynamic_cast<const Sphere *>(parametric.geometry) != nullptr) {
            materials.add(ComputeMaterial::fromWaveFront(
                materialOf(scene, parametric.instanceIndex)));
        }
    }
    for (long int i = 0; i < scene.parametricGeometries.size(); i++) {
        const ParametricGeometry &parametric = scene.parametricGeometries.get(i);
        if (dynamic_cast<const InfinitePlane *>(parametric.geometry) != nullptr) {
            materials.add(ComputeMaterial::fromWaveFront(
                materialOf(scene, parametric.instanceIndex)));
        }
    }

    // Storage buffers cannot be empty; the counts tell the shaders.
    if (materials.size() == 0) {
        materials.add(ComputeMaterial::fromWaveFront(WaveFrontMaterial()));
    }
    if (spheres.size() == 0) {
        spheres.add(ComputeSphere());
    }
    if (infinitePlanes.size() == 0) {
        infinitePlanes.add(ComputeInfinitePlane());
    }

    const VkBufferUsageFlags storage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    VulkanCommandPool commandPool(vkDevice, queueFamilyIndex);
    VkCommandBuffer cmd = commandPool.createCommandBuffer();
    materialBuffer = resourceAllocator->createBuffer(cmd, materials, storage);
    sphereBuffer = resourceAllocator->createBuffer(cmd, spheres, storage);
    infinitePlaneBuffer =
        resourceAllocator->createBuffer(cmd, infinitePlanes, storage);
    commandPool.submitAndWait(cmd);
    resourceAllocator->finalizeAndReleaseStaging();
    created = true;
    printf("Parametric scene: %u spheres, %u infinite planes\n", sphereCount,
        infinitePlaneCount);
    return true;
}

void
VulkanParametricSceneRenderer::cmdUpdatePrimitives(
    VkCommandBuffer cmd, const Scene &scene)
{
    if (!created || (sphereCount == 0 && infinitePlaneCount == 0)) {
        return;
    }
    buildRecords(scene);

    // Earlier dispatches (previous frame) read the buffers: finish them
    // before the transfer, and make the transfer visible to the next one.
    VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &barrier, 0, nullptr, 0, nullptr);

    // A few records: well under the 65536 bytes of vkCmdUpdateBuffer
    if (sphereCount > 0) {
        vkCmdUpdateBuffer(cmd, sphereBuffer.buffer, 0,
            sizeof(ComputeSphere) * sphereCount, ArrayListStorage::data(spheres));
    }
    if (infinitePlaneCount > 0) {
        vkCmdUpdateBuffer(cmd, infinitePlaneBuffer.buffer, 0,
            sizeof(ComputeInfinitePlane) * infinitePlaneCount,
            ArrayListStorage::data(infinitePlanes));
    }

    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 1, &barrier, 0, nullptr, 0,
        nullptr);
}

void
VulkanParametricSceneRenderer::destroy()
{
    if (vkDevice == VK_NULL_HANDLE) {
        return;
    }
    if (created) {
        resourceAllocator->destroy(materialBuffer);
        resourceAllocator->destroy(sphereBuffer);
        resourceAllocator->destroy(infinitePlaneBuffer);
    }
    created = false;
    materials.clear();
    spheres.clear();
    infinitePlanes.clear();
    sphereCount = 0;
    infinitePlaneCount = 0;
    vkDevice = VK_NULL_HANDLE;
}

uint32_t
VulkanParametricSceneRenderer::getSphereCount() const
{
    return sphereCount;
}

uint32_t
VulkanParametricSceneRenderer::getInfinitePlaneCount() const
{
    return infinitePlaneCount;
}

VkDescriptorBufferInfo
VulkanParametricSceneRenderer::describe(const VulkanBufferResource &buffer)
{
    VkDescriptorBufferInfo info;
    info.buffer = buffer.buffer;
    info.offset = 0;
    info.range = VK_WHOLE_SIZE;
    return info;
}

VkDescriptorBufferInfo
VulkanParametricSceneRenderer::getMaterialBuffer() const
{
    return describe(materialBuffer);
}

VkDescriptorBufferInfo
VulkanParametricSceneRenderer::getSphereBuffer() const
{
    return describe(sphereBuffer);
}

VkDescriptorBufferInfo
VulkanParametricSceneRenderer::getInfinitePlaneBuffer() const
{
    return describe(infinitePlaneBuffer);
}
