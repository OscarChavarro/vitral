#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanVoxelVolumePacker.h"

/** Bit of a cell in the two words of its block */
static void
setCell(java::ArrayList<int> &words, const int *blocks, int x, int y, int z)
{
    const long int block =
        (static_cast<long int>(z / 4) * blocks[1] + y / 4) * blocks[0] + x / 4;
    const long int word = 2 * block + (z % 4) / 2;
    const unsigned int bit = 1u << (x % 4 + 4 * (y % 4) + 16 * (z % 2));
    words.set(word, static_cast<int>(static_cast<unsigned int>(words.get(word)) | bit));
}

static bool
isCellSet(const java::ArrayList<int> &words, long int block)
{
    return words.get(2 * block) != 0 || words.get(2 * block + 1) != 0;
}

bool
VulkanVoxelVolumePacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const VoxelVolume *volume = dynamic_cast<const VoxelVolume *>(&geometry);
    if (volume == nullptr || volume->getXSize() <= 0) {
        return false;
    }
    int cells[3] = {volume->getXSize(), volume->getYSize(), volume->getZSize()};
    int levels = 1;
    for (int largest = java::Math::max(cells[0], java::Math::max(cells[1], cells[2])); largest > 4;
         largest = (largest + 3) / 4) {
        levels++;
    }
    const int record = tables.beginGeometry(VulkanGeometryType::VOXEL_VOLUME);
    const int firstInteger = tables.getGeometries().get(record).integer;
    for (int a = 0; a < 3; a++) {
        tables.addInteger(cells[a]);
    }
    tables.addInteger(levels - 1);
    const int levelTable = tables.addInteger(0);
    for (int i = 1; i < 3 * levels; i++) {
        tables.addInteger(0);
    }

    java::ArrayList<int> below;
    int cellsBelow[3] = {0, 0, 0};
    for (int level = 0; level < levels; level++) {
        int blocks[3];
        for (int a = 0; a < 3; a++) {
            blocks[a] = (cells[a] + 3) / 4;
        }
        const long int count = 2L * blocks[0] * blocks[1] * blocks[2];
        java::ArrayList<int> words(count);
        for (long int i = 0; i < count; i++) {
            words.add(0);
        }
        for (int z = 0; z < cells[2]; z++) {
            for (int y = 0; y < cells[1]; y++) {
                for (int x = 0; x < cells[0]; x++) {
                    // The cells of a level are the blocks of the one below
                    if (level == 0 ? volume->isFilled(x, y, z) :
                            isCellSet(below,
                                (static_cast<long int>(z) * cellsBelow[1] + y) * cellsBelow[0] + x)) {
                        setCell(words, blocks, x, y, z);
                    }
                }
            }
        }
        tables.setInteger(levelTable + 3 * level,
            static_cast<int>(tables.getIntegers().size()) - firstInteger);
        tables.setInteger(levelTable + 3 * level + 1, blocks[0]);
        tables.setInteger(levelTable + 3 * level + 2, blocks[1]);
        for (long int i = 0; i < count; i++) {
            tables.addInteger(words.get(i));
        }
        below = words;
        for (int a = 0; a < 3; a++) {
            cellsBelow[a] = blocks[a];
            cells[a] = blocks[a];
        }
    }
    return true;
}
