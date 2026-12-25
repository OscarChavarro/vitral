#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SurfaceAppearance.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanSceneAccelerationStructure.h"
#include "vsdk/toolkit/render/vulkan14/topLevelAccelerationStructure/VulkanTopLevelAccelerationStructureBuilder.h"

static const VkBufferUsageFlags INPUT_USAGE = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT |
    VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;

/** Relative growth of a box, more than the rounding to single precision */
static const double BOX_MARGIN = 1.0e-6;

VulkanSceneAccelerationStructure::VulkanSceneAccelerationStructure(VulkanSession &inSession)
    : session(inSession)
{
}

VulkanSceneAccelerationStructure::~VulkanSceneAccelerationStructure()
{
    destroy();
}

void
VulkanSceneAccelerationStructure::destroy()
{
    builder.destroy();
    builder = VulkanRaytracingBuilderKhr();
    for (long int i = 0; i < inputBuffers.size(); i++) {
        session.getAllocator()->destroy(inputBuffers.get(i));
    }
    inputBuffers.clear();
    inputs.clear();
    instances.clear();
}

VkAccelerationStructureKHR
VulkanSceneAccelerationStructure::getHandle() const
{
    return builder.getAccelerationStructure();
}

bool
VulkanSceneAccelerationStructure::isMesh(const VulkanGeometryTables &tables, int body)
{
    const VulkanBodyRecord &record = tables.getBodies().get(body);
    return record.csg < 0 &&
        tables.getGeometries().get(record.geometry).type == VulkanGeometryType::TRIANGLE_MESH;
}

bool
VulkanSceneAccelerationStructure::isTransmissive(const PreparedSimpleScene &scene, int body)
{
    const SimpleMaterial *material = scene.getBodyAppearance(body).getMaterial();
    return material != nullptr && material->getRefractionCoefficient() > 0.0;
}

/** The triangles in the order of the leaves of the hierarchy, as the module
reads them */
void
VulkanSceneAccelerationStructure::addMesh(
    VkCommandBuffer cmd, const VulkanGeometryTables &tables, int geometry)
{
    const VulkanGeometryRecord &record = tables.getGeometries().get(geometry);
    const int triangles = tables.getIntegers().get(record.integer);
    java::ArrayList<float> vertices(9L * triangles);
    java::ArrayList<uint32_t> indexes(3L * triangles);
    for (int i = 0; i < 9 * triangles; i++) {
        vertices.add(static_cast<float>(tables.getNumbers().get(record.number + i)));
    }
    for (int i = 0; i < 3 * triangles; i++) {
        indexes.add(static_cast<uint32_t>(i));
    }
    const VulkanBufferResource vertexBuffer =
        session.getAllocator()->createBuffer(cmd, vertices, INPUT_USAGE);
    const VulkanBufferResource indexBuffer =
        session.getAllocator()->createBuffer(cmd, indexes, INPUT_USAGE);
    inputBuffers.add(vertexBuffer);
    inputBuffers.add(indexBuffer);
    inputs.add(VulkanBlasInput::fromTriangles(vertexBuffer.address, 3 * sizeof(float),
        static_cast<uint32_t>(3 * triangles), indexBuffer.address,
        static_cast<uint32_t>(3 * triangles)));
}

void
VulkanSceneAccelerationStructure::addMeshInstance(
    const VulkanGeometryTables &tables, int body, uint32_t meshInput, uint32_t mask)
{
    static const int FORWARD_MAP = 12;
    const int placement = tables.getBodies().get(body).placement;
    VulkanTlasInstance instance;
    instance.transform = Matrix4x4f::identityMatrix();
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 4; column++) {
            instance.transform = instance.transform.withVal(row, column,
                static_cast<float>(
                    tables.getNumbers().get(placement + FORWARD_MAP + 4 * row + column)));
        }
    }
    instance.blasId = meshInput;
    instance.customIndex = static_cast<uint32_t>(body);
    instance.mask = mask;
    instance.sbtRecordOffset = MESH_HIT_GROUP;
    instances.add(instance);
}

void
VulkanSceneAccelerationStructure::addSolids(VkCommandBuffer cmd, const PreparedSimpleScene &scene,
    const java::ArrayList<int> &bodies, uint32_t mask)
{
    if (bodies.size() == 0) {
        return;
    }
    // A box for every body, so that the index of the box is the body; the
    // ones of the other bodies are inactive
    java::ArrayList<VkAabbPositionsKHR> boxes;
    const float none = static_cast<float>(java::Double::NaN);
    for (int i = 0; i < scene.getNumberOfBodies(); i++) {
        boxes.add(VkAabbPositionsKHR{none, none, none, none, none, none});
    }
    for (long int i = 0; i < bodies.size(); i++) {
        const double *bounds = scene.getScene().getBounds(bodies.get(i));
        float box[6];
        for (int k = 0; k < 6; k++) {
            const double margin = BOX_MARGIN * java::Math::max(1.0, java::Math::abs(bounds[k]));
            box[k] = static_cast<float>(k < 3 ? bounds[k] - margin : bounds[k] + margin);
        }
        boxes.set(bodies.get(i),
            VkAabbPositionsKHR{box[0], box[1], box[2], box[3], box[4], box[5]});
    }
    const VulkanBufferResource buffer =
        session.getAllocator()->createBuffer(cmd, boxes, INPUT_USAGE);
    inputBuffers.add(buffer);
    VulkanTlasInstance instance;
    instance.transform = Matrix4x4f::identityMatrix();
    instance.blasId = static_cast<uint32_t>(inputs.size());
    instance.mask = mask;
    instance.sbtRecordOffset = SOLID_HIT_GROUP;
    instances.add(instance);
    inputs.add(VulkanBlasInput::fromAabbs(buffer.address, static_cast<uint32_t>(boxes.size()),
        sizeof(VkAabbPositionsKHR),
        VK_GEOMETRY_OPAQUE_BIT_KHR | VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR));
}

bool
VulkanSceneAccelerationStructure::build(
    const PreparedSimpleScene &scene, const VulkanGeometryTables &tables)
{
    destroy();
    java::ArrayList<int> meshInputs;
    for (long int i = 0; i < tables.getGeometries().size(); i++) {
        meshInputs.add(-1);
    }
    java::ArrayList<int> solids[2];
    VkCommandBuffer cmd = session.getCommandPool().createCommandBuffer();
    for (int body = 0; body < scene.getNumberOfBodies(); body++) {
        if (!scene.getScene().isBounded(body)) {
            continue;
        }
        const bool transmissive = isTransmissive(scene, body);
        if (!isMesh(tables, body)) {
            solids[transmissive ? 1 : 0].add(body);
            continue;
        }
        const int geometry = tables.getBodies().get(body).geometry;
        if (tables.getIntegers().get(tables.getGeometries().get(geometry).integer) == 0) {
            continue;
        }
        if (meshInputs.get(geometry) < 0) {
            meshInputs.set(geometry, static_cast<int>(inputs.size()));
            addMesh(cmd, tables, geometry);
        }
        addMeshInstance(tables, body, static_cast<uint32_t>(meshInputs.get(geometry)),
            transmissive ? MASK_TRANSMISSIVE : MASK_OPAQUE);
    }
    addSolids(cmd, scene, solids[0], MASK_OPAQUE);
    addSolids(cmd, scene, solids[1], MASK_TRANSMISSIVE);
    session.submitAndWait(cmd);

    builder.setup(session.getDevice(), session.getAllocator(), session.getQueueFamilyIndex());
    if (inputs.size() > 0) {
        builder.buildBlas(inputs);
    }
    // Also without instances: the shaders always have a structure
    java::ArrayList<VkAccelerationStructureInstanceKHR> records;
    for (long int i = 0; i < instances.size(); i++) {
        records.add(VulkanTopLevelAccelerationStructureBuilder::toAccelerationStructureInstance(
            instances.get(i), builder.getBlasDeviceAddress(instances.get(i).blasId)));
    }
    if (records.size() == 0) {
        records.add(VkAccelerationStructureInstanceKHR{});
    }
    builder.buildTlas(records);
    return getHandle() != VK_NULL_HANDLE;
}
