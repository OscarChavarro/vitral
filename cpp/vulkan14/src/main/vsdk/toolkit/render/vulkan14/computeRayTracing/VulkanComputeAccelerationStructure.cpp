#include <cmath>
#include <cstdio>
#include <cstring>
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahInstanceHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/render/vulkan14/command/VulkanCommandPool.h"
#include "vsdk/toolkit/render/vulkan14/computeRayTracing/VulkanComputeAccelerationStructure.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocator.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

/** vkCmdUpdateBuffer accepts at most 65536 bytes per call */
static const VkDeviceSize UPDATE_CHUNK_SIZE = 65536;

VulkanComputeAccelerationStructure::VulkanComputeAccelerationStructure()
    : vkDevice(VK_NULL_HANDLE), queueFamilyIndex(0), resourceAllocator(nullptr),
      maximumBlasDepth(0), instanceCount(0), built(false)
{
}

void
VulkanComputeAccelerationStructure::init(VkDevice device,
    uint32_t inQueueFamilyIndex, VulkanResourceAllocator *allocator)
{
    vkDevice = device;
    queueFamilyIndex = inQueueFamilyIndex;
    resourceAllocator = allocator;
}

float
VulkanComputeAccelerationStructure::roundDown(double value)
{
    float f = static_cast<float>(value);
    if (static_cast<double>(f) > value) {
        f = std::nextafter(f, -HUGE_VALF);
    }
    return f;
}

float
VulkanComputeAccelerationStructure::roundUp(double value)
{
    float f = static_cast<float>(value);
    if (static_cast<double>(f) < value) {
        f = std::nextafter(f, HUGE_VALF);
    }
    return f;
}

void
VulkanComputeAccelerationStructure::flatten(const BinnedSahHierarchy &hierarchy,
    int nodeOffset, int entryOffset, java::ArrayList<VulkanBvhNode> &outNodes)
{
    const java::ArrayList<double> &bounds = hierarchy.getNodeBounds();
    const bool emptyHierarchy = hierarchy.getPrimitiveOrder().size() == 0;
    const long int nodeCount = hierarchy.getNodeCount();
    for (long int i = 0; i < nodeCount; i++) {
        const int source = static_cast<int>(i);
        VulkanBvhNode node;
        for (int a = 0; a < 3; a++) {
            // Outward, so the float box encloses the double box; the
            // negative box of an empty node stays negative.
            node.minimum[a] = roundDown(bounds.get(6 * i + a));
            node.maximum[a] = roundUp(bounds.get(6 * i + 3 + a));
        }
        node.count = hierarchy.getCount(source);
        node.leftOrFirst = hierarchy.getLeftOrFirst(source);
        if (node.count > 0) {
            node.leftOrFirst += entryOffset;
        }
        else if (!emptyHierarchy) {
            node.leftOrFirst += nodeOffset;
        }
        outNodes.add(node);
    }
}

uint32_t
VulkanComputeAccelerationStructure::addTriangleMesh(const float *positions,
    uint32_t vertexStride, uint32_t vertexCount, const uint32_t *indices,
    uint32_t indexCount)
{
    const unsigned char *bytes = reinterpret_cast<const unsigned char *>(positions);
    const uint32_t triangleCount = indexCount / 3;

    java::ArrayList<VulkanComputeTriangle> meshTriangles(
        triangleCount > 0 ? triangleCount : 1);
    // [WALD2007].3.2: one padded box per triangle, six doubles each, as
    // BinnedSahTriangleHierarchy does on the CPU.
    java::ArrayList<double> boxes(6L * (triangleCount > 0 ? triangleCount : 1));
    for (uint32_t t = 0; t < triangleCount; t++) {
        float p[3][3];
        for (int k = 0; k < 3; k++) {
            uint32_t index = indices[3 * t + k];
            if (index >= vertexCount) {
                index = 0;
            }
            const float *v =
                reinterpret_cast<const float *>(bytes + index * vertexStride);
            p[k][0] = v[0];
            p[k][1] = v[1];
            p[k][2] = v[2];
        }
        VulkanComputeTriangle triangle;
        double lo[3];
        double hi[3];
        for (int a = 0; a < 3; a++) {
            triangle.vertex[a] = p[0][a];
            triangle.edge1[a] = p[1][a] - p[0][a];
            triangle.edge2[a] = p[2][a] - p[0][a];
            lo[a] = p[0][a];
            hi[a] = p[0][a];
            for (int k = 1; k < 3; k++) {
                lo[a] = p[k][a] < lo[a] ? p[k][a] : lo[a];
                hi[a] = p[k][a] > hi[a] ? p[k][a] : hi[a];
            }
        }
        triangle.primitiveId = static_cast<int32_t>(t);
        triangle.reserved0 = 0;
        triangle.reserved1 = 0;
        TriangleAccelerationStructure::padBox(lo, hi);
        meshTriangles.add(triangle);
        for (int a = 0; a < 3; a++) {
            boxes.add(lo[a]);
        }
        for (int a = 0; a < 3; a++) {
            boxes.add(hi[a]);
        }
    }

    BinnedSahHierarchy hierarchy;
    hierarchy.build(boxes);
    const int depth = hierarchy.getDepth();
    if (depth > maximumBlasDepth) {
        maximumBlasDepth = depth;
    }

    // Concatenate with absolute indices.
    const int nodeOffset = static_cast<int>(blasNodes.size());
    const int triangleOffset = static_cast<int>(triangles.size());
    flatten(hierarchy, nodeOffset, triangleOffset, blasNodes);
    const java::ArrayList<int> &order = hierarchy.getPrimitiveOrder();
    for (long int i = 0; i < order.size(); i++) {
        triangles.add(meshTriangles.get(order.get(i)));
    }
    meshRoots.add(nodeOffset);
    // The root box encloses every padded triangle box (empty for an empty
    // mesh): the object box of the instances of this mesh.
    const java::ArrayList<double> &rootBounds = hierarchy.getNodeBounds();
    for (int a = 0; a < 6; a++) {
        meshBoxes.add(rootBounds.get(a));
    }
    return static_cast<uint32_t>(meshRoots.size() - 1);
}

void
VulkanComputeAccelerationStructure::buildTopLevel(
    const java::ArrayList<VulkanTlasInstance> &instances)
{
    const long int count = instances.size();
    java::ArrayList<double> objectBoxes(6 * (count > 0 ? count : 1));
    java::ArrayList<Matrix4x4d> transforms(count > 0 ? count : 1);
    for (long int i = 0; i < count; i++) {
        const VulkanTlasInstance &instance = instances.get(i);
        Matrix4x4d m;
        for (int row = 0; row < 4; row++) {
            for (int col = 0; col < 4; col++) {
                m = m.withVal(row, col, instance.transform.get(row, col));
            }
        }
        transforms.add(m);
        for (int k = 0; k < 6; k++) {
            objectBoxes.add(meshBoxes.get(6 * instance.blasId + k));
        }
    }
    BinnedSahInstanceHierarchy topLevel;
    topLevel.build(objectBoxes, transforms);

    tlasNodes.clear();
    flatten(topLevel.getHierarchy(), 0, 0, tlasNodes);
    const java::ArrayList<int> &order = topLevel.getHierarchy().getPrimitiveOrder();
    instanceRecords.clear();
    for (long int i = 0; i < order.size(); i++) {
        const int source = order.get(i);
        const VulkanTlasInstance &instance = instances.get(source);
        const Matrix4x4d &inverse = topLevel.getWorldToObject(source);
        VulkanComputeInstance record;
        for (int row = 0; row < 3; row++) {
            for (int col = 0; col < 4; col++) {
                record.objectToWorld[4 * row + col] = instance.transform.get(row, col);
                record.worldToObject[4 * row + col] =
                    static_cast<float>(inverse.get(row, col));
            }
        }
        record.blasRoot = meshRoots.get(instance.blasId);
        record.customIndex = static_cast<int32_t>(instance.customIndex);
        record.sbtRecordOffset = static_cast<int32_t>(instance.sbtRecordOffset);
        record.mask = static_cast<int32_t>(instance.mask & 0xFF);
        instanceRecords.add(record);
    }
}

bool
VulkanComputeAccelerationStructure::build(
    const java::ArrayList<VulkanTlasInstance> &instances)
{
    for (long int i = 0; i < instances.size(); i++) {
        if (instances.get(i).blasId >= static_cast<uint32_t>(meshRoots.size())) {
            fprintf(stderr,
                "VulkanComputeAccelerationStructure: instance %ld refers to "
                "unknown mesh %u\n",
                i, instances.get(i).blasId);
            return false;
        }
    }
    instanceCount = static_cast<uint32_t>(instances.size());
    buildTopLevel(instances);

    // Vulkan buffers cannot be empty: keep at least one (unreachable)
    // record in each array.
    if (blasNodes.size() == 0) {
        flatten(BinnedSahHierarchy(), 0, 0, blasNodes);
    }
    if (triangles.size() == 0) {
        VulkanComputeTriangle unused;
        memset(&unused, 0, sizeof(unused));
        triangles.add(unused);
    }
    java::ArrayList<VulkanComputeInstance> paddedInstances;
    for (long int i = 0; i < instanceRecords.size(); i++) {
        paddedInstances.add(instanceRecords.get(i));
    }
    if (paddedInstances.size() == 0) {
        VulkanComputeInstance unused;
        memset(&unused, 0, sizeof(unused));
        paddedInstances.add(unused);
    }
    // Room for the largest top level the instance count can produce.
    java::ArrayList<VulkanBvhNode> paddedTlas;
    for (long int i = 0; i < tlasNodes.size(); i++) {
        paddedTlas.add(tlasNodes.get(i));
    }
    const long int tlasCapacity = instanceCount > 0 ? 2 * instanceCount : 1;
    while (paddedTlas.size() < tlasCapacity) {
        paddedTlas.add(tlasNodes.get(0));
    }

    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VulkanCommandPool commandPool(vkDevice, queueFamilyIndex);
    VkCommandBuffer cmd = commandPool.createCommandBuffer();
    blasNodeBuffer = resourceAllocator->createBuffer(cmd, blasNodes, usage);
    triangleBuffer = resourceAllocator->createBuffer(cmd, triangles, usage);
    tlasNodeBuffer = resourceAllocator->createBuffer(cmd, paddedTlas, usage);
    instanceBuffer = resourceAllocator->createBuffer(cmd, paddedInstances, usage);
    // Read back by the host after each counted dispatch.
    counterBuffer = resourceAllocator->createBuffer(
        sizeof(VulkanComputeTraversalCounters),
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    vkCmdFillBuffer(cmd, counterBuffer.buffer, 0, VK_WHOLE_SIZE, 0);
    commandPool.submitAndWait(cmd);
    resourceAllocator->finalizeAndReleaseStaging();
    built = true;
    return true;
}

void
VulkanComputeAccelerationStructure::cmdUpdate(
    VkCommandBuffer cmd, VkBuffer buffer, VkDeviceSize size, const void *data)
{
    const unsigned char *bytes = static_cast<const unsigned char *>(data);
    VkDeviceSize offset = 0;
    while (offset < size) {
        VkDeviceSize chunk = size - offset;
        if (chunk > UPDATE_CHUNK_SIZE) {
            chunk = UPDATE_CHUNK_SIZE;
        }
        vkCmdUpdateBuffer(cmd, buffer, offset, chunk, bytes + offset);
        offset += chunk;
    }
}

void
VulkanComputeAccelerationStructure::cmdUpdateInstances(VkCommandBuffer cmd,
    const java::ArrayList<VulkanTlasInstance> &instances)
{
    if (!built || instanceCount == 0 ||
        static_cast<uint32_t>(instances.size()) != instanceCount) {
        return;
    }
    buildTopLevel(instances);

    // Earlier dispatches read the buffers: finish them before the transfer,
    // and make the transfer visible to the next dispatch.
    VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &barrier, 0, nullptr, 0, nullptr);

    cmdUpdate(cmd, tlasNodeBuffer.buffer,
        sizeof(VulkanBvhNode) * tlasNodes.size(), ArrayListStorage::data(tlasNodes));
    cmdUpdate(cmd, instanceBuffer.buffer,
        sizeof(VulkanComputeInstance) * instanceRecords.size(),
        ArrayListStorage::data(instanceRecords));

    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 1, &barrier, 0, nullptr, 0,
        nullptr);
}

VkDescriptorBufferInfo
VulkanComputeAccelerationStructure::describe(
    const VulkanBufferResource &buffer, VkDeviceSize size)
{
    VkDescriptorBufferInfo info;
    info.buffer = buffer.buffer;
    info.offset = 0;
    info.range = size;
    return info;
}

void
VulkanComputeAccelerationStructure::cmdResetCounters(VkCommandBuffer cmd)
{
    if (!built) {
        return;
    }
    VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &barrier, 0, nullptr, 0, nullptr);
    vkCmdFillBuffer(cmd, counterBuffer.buffer, 0, VK_WHOLE_SIZE, 0);
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 1, &barrier, 0, nullptr, 0,
        nullptr);
}

void
VulkanComputeAccelerationStructure::cmdMakeCountersAvailable(VkCommandBuffer cmd)
{
    if (!built) {
        return;
    }
    VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &barrier, 0, nullptr, 0, nullptr);
}

void
VulkanComputeAccelerationStructure::readCounters(
    VulkanComputeTraversalCounters &outCounters) const
{
    outCounters.clear();
    if (!built) {
        return;
    }
    const void *mapped = resourceAllocator->map(counterBuffer);
    if (mapped != nullptr) {
        memcpy(outCounters.words, mapped, sizeof(outCounters.words));
        resourceAllocator->unmap(counterBuffer);
    }
}

VkDescriptorBufferInfo
VulkanComputeAccelerationStructure::getCounterBuffer() const
{
    return describe(counterBuffer, VK_WHOLE_SIZE);
}

VkDescriptorBufferInfo
VulkanComputeAccelerationStructure::getBlasNodeBuffer() const
{
    return describe(blasNodeBuffer, VK_WHOLE_SIZE);
}

VkDescriptorBufferInfo
VulkanComputeAccelerationStructure::getTriangleBuffer() const
{
    return describe(triangleBuffer, VK_WHOLE_SIZE);
}

VkDescriptorBufferInfo
VulkanComputeAccelerationStructure::getTlasNodeBuffer() const
{
    return describe(tlasNodeBuffer, VK_WHOLE_SIZE);
}

VkDescriptorBufferInfo
VulkanComputeAccelerationStructure::getInstanceBuffer() const
{
    return describe(instanceBuffer, VK_WHOLE_SIZE);
}

uint32_t
VulkanComputeAccelerationStructure::getMeshCount() const
{
    return static_cast<uint32_t>(meshRoots.size());
}

uint32_t
VulkanComputeAccelerationStructure::getTriangleCount() const
{
    return static_cast<uint32_t>(triangles.size());
}

uint32_t
VulkanComputeAccelerationStructure::getBlasNodeCount() const
{
    return static_cast<uint32_t>(blasNodes.size());
}

uint32_t
VulkanComputeAccelerationStructure::getInstanceCount() const
{
    return instanceCount;
}

int
VulkanComputeAccelerationStructure::getMaximumBlasDepth() const
{
    return maximumBlasDepth;
}

VkDeviceSize
VulkanComputeAccelerationStructure::getDeviceMemorySize() const
{
    const VkDeviceSize tlasCapacity = instanceCount > 0 ? 2 * instanceCount : 1;
    const VkDeviceSize instances = instanceCount > 0 ? instanceCount : 1;
    return sizeof(VulkanBvhNode) * blasNodes.size() +
        sizeof(VulkanComputeTriangle) * triangles.size() +
        sizeof(VulkanBvhNode) * tlasCapacity +
        sizeof(VulkanComputeInstance) * instances +
        sizeof(VulkanComputeTraversalCounters);
}

void
VulkanComputeAccelerationStructure::printStatistics() const
{
    printf("Compute BVH: %u meshes, %u triangles, %u bottom level nodes "
           "(max depth %d), %u instances, %.1f KiB of device memory\n",
        getMeshCount(), getTriangleCount(), getBlasNodeCount(),
        maximumBlasDepth, instanceCount,
        static_cast<double>(getDeviceMemorySize()) / 1024.0);
}

void
VulkanComputeAccelerationStructure::destroy()
{
    if (resourceAllocator != nullptr && built) {
        resourceAllocator->destroy(blasNodeBuffer);
        resourceAllocator->destroy(triangleBuffer);
        resourceAllocator->destroy(tlasNodeBuffer);
        resourceAllocator->destroy(instanceBuffer);
        resourceAllocator->destroy(counterBuffer);
    }
    built = false;
    blasNodes.clear();
    triangles.clear();
    meshRoots.clear();
    meshBoxes.clear();
    tlasNodes.clear();
    instanceRecords.clear();
    instanceCount = 0;
    maximumBlasDepth = 0;
}
