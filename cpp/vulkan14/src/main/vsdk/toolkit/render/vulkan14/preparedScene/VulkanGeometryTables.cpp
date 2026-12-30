#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/render/vulkan14/computeRayTracing/VulkanComputeAccelerationStructure.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"

VulkanGeometryTables::VulkanGeometryTables() : geometryTypes(0)
{
}

void
VulkanGeometryTables::clear()
{
    numbers.clear();
    integers.clear();
    geometries.clear();
    nodes.clear();
    bodies.clear();
    geometryTypes = 0;
}

int
VulkanGeometryTables::beginGeometry(int type)
{
    VulkanGeometryRecord record;
    record.type = type;
    record.number = static_cast<int32_t>(numbers.size());
    record.integer = static_cast<int32_t>(integers.size());
    record.node = -1;
    geometries.add(record);
    geometryTypes |= 1u << type;
    return static_cast<int>(geometries.size()) - 1;
}

void
VulkanGeometryTables::removeGeometriesFrom(int geometry)
{
    if (geometry >= geometries.size()) {
        return;
    }
    // The data stay in the tables, unused: a later record begins after them
    while (geometries.size() > geometry) {
        geometries.remove(geometries.size() - 1);
    }
    geometryTypes = 0;
    for (long int i = 0; i < geometries.size(); i++) {
        geometryTypes |= 1u << geometries.get(i).type;
    }
}

int
VulkanGeometryTables::addNumber(double value)
{
    numbers.add(value);
    return static_cast<int>(numbers.size()) - 1;
}

int
VulkanGeometryTables::addVector(const Vector3Dd &value)
{
    const int first = addNumber(value.x());
    addNumber(value.y());
    addNumber(value.z());
    return first;
}

int
VulkanGeometryTables::addInteger(int value)
{
    integers.add(value);
    return static_cast<int>(integers.size()) - 1;
}

void
VulkanGeometryTables::setInteger(int index, int value)
{
    integers.set(index, value);
}

int
VulkanGeometryTables::addPlacement(const Matrix4x4d &forward, const Matrix4x4d &inverse)
{
    const int first = static_cast<int>(numbers.size());
    const Matrix4x4d *matrices[2] = {&inverse, &forward};
    for (int m = 0; m < 2; m++) {
        for (int row = 0; row < 3; row++) {
            for (int column = 0; column < 4; column++) {
                addNumber(matrices[m]->get(row, column));
            }
        }
    }
    return first;
}

int
VulkanGeometryTables::addHierarchy(const BinnedSahHierarchy &hierarchy, int firstEntry)
{
    const int root = static_cast<int>(nodes.size());
    VulkanComputeAccelerationStructure::flatten(hierarchy, root, firstEntry, nodes);
    return root;
}

void
VulkanGeometryTables::setHierarchy(int geometry, int root)
{
    geometries.get(geometry).node = root;
}

int
VulkanGeometryTables::addBody(const VulkanBodyRecord &body)
{
    bodies.add(body);
    return static_cast<int>(bodies.size()) - 1;
}

void
VulkanGeometryTables::setBody(int index, const VulkanBodyRecord &body)
{
    bodies.set(index, body);
}

const java::ArrayList<double> &
VulkanGeometryTables::getNumbers() const
{
    return numbers;
}

const java::ArrayList<int32_t> &
VulkanGeometryTables::getIntegers() const
{
    return integers;
}

const java::ArrayList<VulkanGeometryRecord> &
VulkanGeometryTables::getGeometries() const
{
    return geometries;
}

const java::ArrayList<VulkanBvhNode> &
VulkanGeometryTables::getNodes() const
{
    return nodes;
}

const java::ArrayList<VulkanBodyRecord> &
VulkanGeometryTables::getBodies() const
{
    return bodies;
}

uint32_t
VulkanGeometryTables::getGeometryTypes() const
{
    return geometryTypes;
}
