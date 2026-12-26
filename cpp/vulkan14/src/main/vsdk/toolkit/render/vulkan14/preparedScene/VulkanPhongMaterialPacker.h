#ifndef __VULKAN_PHONG_MATERIAL_PACKER__
#define __VULKAN_PHONG_MATERIAL_PACKER__

#include "java/util/ArrayList.h"

class ColorRgb;
class PhongMaterial;

/** Writes a `PhongMaterial` as `material/phongScattering.glsl` reads it */
class VulkanPhongMaterialPacker {
  private:
    static double averageOf(const ColorRgb &color);
    static void addColor(const ColorRgb &color, java::ArrayList<double> &outNumbers);

  public:
    /** PHONG_NUMBERS of the shader */
    static const int NUMBERS = 15;

    /** @return whether the shader has all of the material: it knows neither
    transmission nor textures */
    static bool isSupported(const PhongMaterial &material);
    /** Appends NUMBERS numbers, in the order of PHONG_* */
    static void pack(const PhongMaterial &material, java::ArrayList<double> &outNumbers);
};

#endif
