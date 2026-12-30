#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/color/ColorRgba.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/image/IndexedColorImageHDRUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixelHDR.h"
#include "vsdk/toolkit/media/palette/RGBAColorPalette.h"
#include "vsdk/toolkit/media/solidTexture/TextureUtils.h"
#include "vsdk/toolkit/media/solidTexture/from2d/ControlledRGBAImageHDRUncompressed.h"
#include "vsdk/toolkit/render/vulkan14/solidTexture/VulkanSolidTextureTables.h"

VulkanSolidTextureTables::VulkanSolidTextureTables()
{
    clear();
}

void
VulkanSolidTextureTables::clear()
{
    numbers.clear();
    integers.clear();
    texels.clear();
    imageRecords.clear();
    for (int i = 0; i < HEADER_SIZE; i++) {
        integers.add(0);
    }
}

void
VulkanSolidTextureTables::setNoise(TextureUtils &textures, int numberOfWaves)
{
    const ProceduralNoise &noise = textures.getProceduralNoise();
    setInteger(0, static_cast<int>(integers.size()));
    for (int i = 0; i < ProceduralNoise::HASH_TABLE_SIZE; i++) {
        integers.add(noise.hashTable()[i]);
    }
    setInteger(1, static_cast<int>(numbers.size()));
    for (int i = 0; i < ProceduralNoise::GRADIENT_TABLE_SIZE; i++) {
        numbers.add(noise.gradientTable()[i]);
    }
    setInteger(2, static_cast<int>(numbers.size()));
    setInteger(3, LookUpTableSine::SIZE);
    for (int i = 0; i < LookUpTableSine::SIZE; i++) {
        numbers.add(noise.sineTable().eval((i + 0.5) / LookUpTableSine::SIZE));
    }
    setInteger(4, static_cast<int>(numbers.size()));
    setInteger(5, numberOfWaves);
    for (int i = 0; i < numberOfWaves; i++) {
        addVector(textures.waveSources()[i]);
        numbers.add(textures.waveFrequency()[i]);
    }
}

int
VulkanSolidTextureTables::addPalette(const RGBAColorPalette *palette)
{
    if (palette == nullptr) {
        return -1;
    }
    const int count = palette->size();
    const int record = addInteger(count);
    addInteger(palette->hasPositions() ? 1 : 0);
    addInteger(static_cast<int>(numbers.size()));
    for (int i = 0; i < count; i++) {
        numbers.add(palette->hasPositions() ? palette->getPositionAt(i) : 0.0);
        const ColorRgba *color = palette->getColorAt(i);
        addColor(*color);
        delete color;
    }
    return record;
}

void
VulkanSolidTextureTables::addTexel(const RGBAPixelHDR &color)
{
    texels.add(static_cast<uint32_t>(color.getR()) | (static_cast<uint32_t>(color.getG()) << 16));
    texels.add(static_cast<uint32_t>(color.getB()) | (static_cast<uint32_t>(color.getA()) << 16));
}

int
VulkanSolidTextureTables::addImage(const ControlledRGBAImageHDRUncompressed &image)
{
    const int *known = imageRecords.get(&image);
    if (known != nullptr) {
        return *known;
    }
    const IndexedColorImageHDRUncompressed *indices = image.getIndexedData();
    const int width = image.getXSize();
    const int height = image.getYSize();
    const int record = addInteger(width);
    addInteger(height);
    addInteger(image.getMapType());
    addInteger(image.getInterpolationType());
    addInteger(image.getOnceFlag() ? 1 : 0);
    addInteger(image.getUseColorFlag() ? 1 : 0);
    addInteger(static_cast<int>(texels.size()));
    const int colors = addInteger(-1);
    addInteger(addVector(image.getImageGradient()));
    int maximumIndex = 0;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            if (indices != nullptr) {
                const int index = indices->getPixel(x, y);
                maximumIndex = index > maximumIndex ? index : maximumIndex;
                texels.add(static_cast<uint32_t>(index));
                continue;
            }
            RGBAPixelHDR color;
            image.getPixel(x, y, &color);
            addTexel(color);
        }
    }
    if (indices != nullptr) {
        setInteger(colors, static_cast<int>(texels.size()));
        for (int i = 0; i <= maximumIndex; i++) {
            addTexel(indices->getColorTable()[i]);
        }
    }
    imageRecords.put(&image, record);
    return record;
}

int
VulkanSolidTextureTables::addNumber(double value)
{
    numbers.add(value);
    return static_cast<int>(numbers.size()) - 1;
}

int
VulkanSolidTextureTables::addVector(const Vector3Dd &value)
{
    const int first = addNumber(value.x());
    addNumber(value.y());
    addNumber(value.z());
    return first;
}

int
VulkanSolidTextureTables::addColor(const ColorRgba &value)
{
    const int first = addNumber(value.getR());
    addNumber(value.getG());
    addNumber(value.getB());
    addNumber(value.getA());
    return first;
}

int
VulkanSolidTextureTables::addTransformation(const Matrix4x4d &value)
{
    const int first = static_cast<int>(numbers.size());
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 4; column++) {
            addNumber(value.get(row, column));
        }
    }
    return first;
}

int
VulkanSolidTextureTables::addInteger(int value)
{
    integers.add(value);
    return static_cast<int>(integers.size()) - 1;
}

void
VulkanSolidTextureTables::setInteger(int index, int value)
{
    integers.set(index, value);
}

const java::ArrayList<double> &
VulkanSolidTextureTables::getNumbers() const
{
    return numbers;
}

const java::ArrayList<int32_t> &
VulkanSolidTextureTables::getIntegers() const
{
    return integers;
}

const java::ArrayList<uint32_t> &
VulkanSolidTextureTables::getTexels() const
{
    return texels;
}
