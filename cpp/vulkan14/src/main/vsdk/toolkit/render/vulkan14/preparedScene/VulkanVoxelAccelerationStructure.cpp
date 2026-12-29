#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPreparedScene.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanVoxelAccelerationStructure.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"
#include "vsdk/toolkit/render/vulkan14/topLevelAccelerationStructure/VulkanTopLevelAccelerationStructureBuilder.h"

const double VulkanVoxelAccelerationStructure::BOX_MARGIN = 1.0e-5;

VulkanVoxelAccelerationStructure::VulkanVoxelAccelerationStructure(VulkanSession &inSession)
    : session(inSession)
{
}

VulkanVoxelAccelerationStructure::~VulkanVoxelAccelerationStructure()
{
    destroy();
}

void
VulkanVoxelAccelerationStructure::destroy()
{
    if (boxBuffers.size() == 0) {
        return;
    }
    builder.destroy();
    builder = VulkanRaytracingBuilderKhr();
    for (long int i = 0; i < boxBuffers.size(); i++) {
        session.getAllocator()->destroy(boxBuffers.get(i));
    }
    boxBuffers.clear();
}

VkAccelerationStructureKHR
VulkanVoxelAccelerationStructure::getHandle() const
{
    return builder.getAccelerationStructure();
}

bool
VulkanVoxelAccelerationStructure::isVolume(const VulkanGeometryTables &tables, int body)
{
    const VulkanBodyRecord &record = tables.getBodies().get(body);
    // The bodies that were left out of the scene have no geometry
    return record.csg < 0 && record.geometry >= 0 &&
        tables.getGeometries().get(record.geometry).type == VulkanGeometryType::VOXEL_DISTANCE;
}

bool
VulkanVoxelAccelerationStructure::hasVoxels(const VulkanPreparedScene &scene)
{
    for (long int i = 0; i < scene.getTables().getBodies().size(); i++) {
        if (isVolume(scene.getTables(), static_cast<int>(i))) {
            return true;
        }
    }
    return false;
}

/** The rounding of the world coordinates, seen from the volume: larger for a
small body that is far from the origin */
double
VulkanVoxelAccelerationStructure::getMargin(const VulkanGeometryTables &tables, int geometry)
{
    double largest = 1.0;
    for (long int i = 0; i < tables.getBodies().size(); i++) {
        const VulkanBodyRecord &body = tables.getBodies().get(i);
        if (!isVolume(tables, static_cast<int>(i)) || body.geometry != geometry) {
            continue;
        }
        double position = 0.0;
        double scale = 0.0;
        for (int row = 0; row < 3; row++) {
            position = java::Math::max(position,
                java::Math::abs(tables.getNumbers().get(body.placement + FORWARD_MAP + 4 * row + 3)));
            for (int column = 0; column < 3; column++) {
                scale = java::Math::max(scale,
                    java::Math::abs(tables.getNumbers().get(body.placement + 4 * row + column)));
            }
        }
        largest = java::Math::max(largest, position * scale);
    }
    return BOX_MARGIN * largest;
}

VulkanBlasInput
VulkanVoxelAccelerationStructure::addVolume(
    VkCommandBuffer cmd, const VulkanGeometryTables &tables, int geometry)
{
    const VulkanGeometryRecord &record = tables.getGeometries().get(geometry);
    const int xSize = tables.getIntegers().get(record.integer);
    const int ySize = tables.getIntegers().get(record.integer + 1);
    const int numberOfCells = tables.getIntegers().get(record.integer + 3);
    const double margin = getMargin(tables, geometry);
    java::ArrayList<VkAabbPositionsKHR> boxes(numberOfCells + 1);
    for (int i = 0; i < numberOfCells; i++) {
        const int cell = tables.getIntegers().get(record.integer + 4 + i);
        const int index[3] = {cell % xSize, cell / xSize % ySize, cell / (xSize * ySize)};
        float box[6];
        for (int axis = 0; axis < 3; axis++) {
            // The center of the first voxel is the sample 1
            const double spacing = tables.getNumbers().get(record.number + axis);
            const double start = (index[axis] - 0.5) * spacing - 1.0;
            box[axis] = static_cast<float>(start - margin);
            box[axis + 3] = static_cast<float>(start + spacing + margin);
        }
        boxes.add(VkAabbPositionsKHR{box[0], box[1], box[2], box[3], box[4], box[5]});
    }
    if (numberOfCells == 0) {
        // Outside of the volume, whose shader has nothing to find
        boxes.add(VkAabbPositionsKHR{2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 2.0f});
    }
    const VulkanBufferResource buffer = session.getAllocator()->createBuffer(cmd, boxes,
        VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR);
    boxBuffers.add(buffer);
    return VulkanBlasInput::fromAabbs(buffer.address, static_cast<uint32_t>(boxes.size()),
        sizeof(VkAabbPositionsKHR), VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR);
}

/** The bodies share the 8 bits of the masks, as `sdf/voxelCells.glsl` does */
VulkanTlasInstance
VulkanVoxelAccelerationStructure::createInstance(
    const VulkanGeometryTables &tables, int body, uint32_t input)
{
    const int placement = tables.getBodies().get(body).placement;
    VulkanTlasInstance instance;
    instance.transform = Matrix4x4f::identityMatrix();
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 4; column++) {
            instance.transform = instance.transform.withVal(row, column,
                static_cast<float>(tables.getNumbers().get(placement + FORWARD_MAP + 4 * row + column)));
        }
    }
    instance.blasId = input;
    instance.customIndex = static_cast<uint32_t>(body);
    instance.mask = 1u << (body & 7);
    return instance;
}

bool
VulkanVoxelAccelerationStructure::build(const VulkanGeometryTables &tables)
{
    destroy();
    java::ArrayList<int> volumeInputs;
    for (long int i = 0; i < tables.getGeometries().size(); i++) {
        volumeInputs.add(-1);
    }
    java::ArrayList<VulkanBlasInput> inputs;
    java::ArrayList<VulkanTlasInstance> instances;
    VkCommandBuffer cmd = session.getCommandPool().createCommandBuffer();
    for (int body = 0; body < tables.getBodies().size(); body++) {
        if (!isVolume(tables, body)) {
            continue;
        }
        const int geometry = tables.getBodies().get(body).geometry;
        if (volumeInputs.get(geometry) < 0) {
            volumeInputs.set(geometry, static_cast<int>(inputs.size()));
            inputs.add(addVolume(cmd, tables, geometry));
        }
        instances.add(createInstance(tables, body, static_cast<uint32_t>(volumeInputs.get(geometry))));
    }
    session.submitAndWait(cmd);
    if (inputs.size() == 0) {
        return false;
    }

    builder.setup(session.getDevice(), session.getAllocator(), session.getQueueFamilyIndex());
    builder.buildBlas(inputs);
    java::ArrayList<VkAccelerationStructureInstanceKHR> records;
    for (long int i = 0; i < instances.size(); i++) {
        records.add(VulkanTopLevelAccelerationStructureBuilder::toAccelerationStructureInstance(
            instances.get(i), builder.getBlasDeviceAddress(instances.get(i).blasId)));
    }
    builder.buildTlas(records);
    return getHandle() != VK_NULL_HANDLE;
}
