#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/PlanarFaceTable.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPlanarFacePacker.h"

void
VulkanPlanarFacePacker::pack(const PlanarFaceTable &faces, VulkanGeometryTables &outTables)
{
    for (int face = 0; face < faces.getNumberOfFaces(); face++) {
        for (int i = 0; i < PlanarFaceTable::STRIDE; i++) {
            outTables.addNumber(faces.getValue(face, i));
        }
        outTables.addInteger(faces.getKind(face));
    }
}
