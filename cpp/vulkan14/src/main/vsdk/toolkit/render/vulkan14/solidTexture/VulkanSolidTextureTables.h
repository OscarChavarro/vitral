#ifndef __VULKAN_SOLID_TEXTURE_TABLES__
#define __VULKAN_SOLID_TEXTURE_TABLES__

#include <cstdint>

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"

class ColorRgba;
class ControlledRGBAImageHDRUncompressed;
class Matrix4x4d;
class RGBAColorPalette;
class RGBAPixelHDR;
class TextureUtils;
class Vector3Dd;

/**
The tables of `etc/vulkanShaders/solidTexture`: the noise of `TextureUtils`,
palettes and images, with the values of the CPU. A program adds its materials
to the same tables, after the header that `clear` writes.
*/
class VulkanSolidTextureTables {
  private:
    static const int HEADER_SIZE = 6;

    java::ArrayList<double> numbers;
    java::ArrayList<int32_t> integers;
    java::ArrayList<uint32_t> texels;
    java::HashMap<const ControlledRGBAImageHDRUncompressed *, int> imageRecords;

    void addTexel(const RGBAPixelHDR &color);

  public:
    VulkanSolidTextureTables();

    /** Leaves only the header, for a scene without noise */
    void clear();
    /** @param numberOfWaves the one given to `TextureUtils::initializeNoise` */
    void setNoise(TextureUtils &textures, int numberOfWaves);

    /** @return the place of the palette, for the functions of
    `colorTextures.glsl`, or -1 without palette */
    int addPalette(const RGBAColorPalette *palette);
    /** @return the place of the image, for `imageTexture.glsl`; the same one
    for an image that is already there */
    int addImage(const ControlledRGBAImageHDRUncompressed &image);

    int addNumber(double value);
    /** @return the index of the first of its three numbers */
    int addVector(const Vector3Dd &value);
    /** @return the index of the first of its four numbers */
    int addColor(const ColorRgba &value);
    /** The rows of an affine map.
    @return the index of the first of its twelve numbers */
    int addTransformation(const Matrix4x4d &value);
    int addInteger(int value);
    void setInteger(int index, int value);

    const java::ArrayList<double> &getNumbers() const;
    const java::ArrayList<int32_t> &getIntegers() const;
    const java::ArrayList<uint32_t> &getTexels() const;
};

#endif
