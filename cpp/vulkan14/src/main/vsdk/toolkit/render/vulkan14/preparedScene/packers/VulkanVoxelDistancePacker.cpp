#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/volume/VoxelDistanceField.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanVoxelDistancePacker.h"

/** Their number and their first samples, for `VulkanVoxelAccelerationStructure` */
void
VulkanVoxelDistancePacker::addCells(const VoxelDistanceField &field, VulkanGeometryTables &tables)
{
    java::ArrayList<int> cells;
    for (int k = 0; k + 1 < field.getSize(2); k++) {
        for (int j = 0; j + 1 < field.getSize(1); j++) {
            for (int i = 0; i + 1 < field.getSize(0); i++) {
                if (field.hasSurface(i, j, k)) {
                    cells.add(i + field.getSize(0) * (j + field.getSize(1) * k));
                }
            }
        }
    }
    tables.addInteger(static_cast<int>(cells.size()));
    for (long int i = 0; i < cells.size(); i++) {
        tables.addInteger(cells.get(i));
    }
}

bool
VulkanVoxelDistancePacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const VoxelDistanceField *field = geometry.getVoxelDistanceField();
    if (field == nullptr) {
        return false;
    }
    tables.beginGeometry(VulkanGeometryType::VOXEL_DISTANCE);
    for (int axis = 0; axis < 3; axis++) {
        tables.addInteger(field->getSize(axis));
        tables.addNumber(field->getSpacing(axis));
    }
    addCells(*field, tables);
    tables.addNumber(field->isEmpty() ? 0.0 : field->getLipschitzConstant());
    const java::ArrayList<float> &samples = field->getSamples();
    for (long int i = 0; i < samples.size(); i++) {
        tables.addNumber(samples.get(i));
    }
    return true;
}
