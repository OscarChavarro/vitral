#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanHeightFieldPacker.h"

bool
VulkanHeightFieldPacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const HeightFieldSolid *field = dynamic_cast<const HeightFieldSolid *>(&geometry);
    if (field == nullptr || !field->isValid()) {
        return false;
    }
    const long int columns = field->getColumnCount();
    const long int rows = field->getRowCount();
    const int record = tables.beginGeometry(VulkanGeometryType::HEIGHT_FIELD);
    const int firstNumber = tables.getGeometries().get(record).number;
    tables.addVector(field->getMinimum());
    tables.addVector(field->getMaximum());
    for (long int z = 0; z < rows; z++) {
        for (long int x = 0; x < columns; x++) {
            const double height = field->getHeight(x, z);
            if (!java::Double::isFinite(height)) {
                return false;
            }
            tables.addNumber(height);
        }
    }

    // Level 0 is the cells, whose ranges the module takes from the heights
    long int nodesX = columns - 1;
    long int nodesZ = rows - 1;
    java::ArrayList<double> below(2 * nodesX * nodesZ);
    for (long int z = 0; z < nodesZ; z++) {
        for (long int x = 0; x < nodesX; x++) {
            const double h1 = field->getHeight(x, z);
            const double h2 = field->getHeight(x + 1, z);
            const double h3 = field->getHeight(x, z + 1);
            const double h4 = field->getHeight(x + 1, z + 1);
            below.add(java::Math::min(java::Math::min(h1, h2), java::Math::min(h3, h4)));
            below.add(java::Math::max(java::Math::max(h1, h2), java::Math::max(h3, h4)));
        }
    }
    tables.addInteger(static_cast<int>(nodesX));
    tables.addInteger(static_cast<int>(nodesZ));
    const int levels = tables.addInteger(0);
    int level = 0;
    while (nodesX > 1 || nodesZ > 1) {
        const long int parentsX = (nodesX + 1) / 2;
        const long int parentsZ = (nodesZ + 1) / 2;
        java::ArrayList<double> nodes(2 * parentsX * parentsZ);
        for (long int z = 0; z < parentsZ; z++) {
            for (long int x = 0; x < parentsX; x++) {
                double lowest = java::Double::POSITIVE_INFINITY;
                double highest = java::Double::NEGATIVE_INFINITY;
                for (long int j = 2 * z; j < 2 * z + 2 && j < nodesZ; j++) {
                    for (long int i = 2 * x; i < 2 * x + 2 && i < nodesX; i++) {
                        lowest = java::Math::min(lowest, below.get(2 * (j * nodesX + i)));
                        highest = java::Math::max(highest, below.get(2 * (j * nodesX + i) + 1));
                    }
                }
                nodes.add(lowest);
                nodes.add(highest);
            }
        }
        tables.addInteger(static_cast<int>(tables.getNumbers().size()) - firstNumber);
        tables.addInteger(static_cast<int>(parentsX));
        for (long int i = 0; i < nodes.size(); i++) {
            tables.addNumber(nodes.get(i));
        }
        below = nodes;
        nodesX = parentsX;
        nodesZ = parentsZ;
        level++;
    }
    tables.setInteger(levels, level);
    tables.addInteger(static_cast<int>(tables.getNumbers().size()) - firstNumber);
    tables.addNumber(field->getSteepestSlope());
    return true;
}
