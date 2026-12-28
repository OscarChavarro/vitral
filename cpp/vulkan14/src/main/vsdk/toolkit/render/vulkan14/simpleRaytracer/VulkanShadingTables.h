#ifndef __VULKAN_SHADING_TABLES__
#define __VULKAN_SHADING_TABLES__

#include <cstdint>

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"

class Background;
class ColorRgb;
class Image;
class Light;
class NormalMap;
class PreparedSimpleScene;
class RendererConfiguration;
class SurfaceAppearance;
class Vector3Dd;

/**
What `SimpleRaytracer` knows of a scene besides its geometry, as the tables of
`integrators/simpleRaytracer/shadingTables.glsl`: materials by material index
of the `PreparedSimpleScene`, lights, background, and the pixels of all the
images. The choices of the `RendererConfiguration` (shading model, textures,
bump maps, ambient light) are already applied: a material whose texture is not
to be used has none here.
*/
class VulkanShadingTables {
  private:
    // Header of the integer table
    static const int SHADING_MODEL = 0;
    static const int LIGHT_COUNT = 1;
    static const int LIGHT_INTEGERS = 2;
    static const int LIGHT_NUMBERS = 3;
    static const int MATERIAL_INTEGERS = 4;
    static const int MATERIAL_NUMBERS = 5;
    static const int BACKGROUND_TYPE = 6;
    static const int BACKGROUND_INTEGERS = 7;
    static const int BACKGROUND_NUMBERS = 8;
    static const int AMBIENT_NUMBERS = 9;
    static const int HEADER_SIZE = 10;
    // Types of light and background
    static const int LIGHT_POINT = 0;
    static const int LIGHT_DIRECTIONAL = 1;
    static const int LIGHT_SPOT = 2;
    static const int BACKGROUND_COLOR = 0;
    static const int BACKGROUND_CUBEMAP = 1;
    static const int BACKGROUND_FIXED = 2;
    static const int BACKGROUND_SPHERE_MAP = 3;

    java::ArrayList<double> numbers;
    java::ArrayList<int32_t> integers;
    java::ArrayList<uint32_t> texels;
    java::HashMap<const Image *, int> imageRecords;
    java::HashMap<const NormalMap *, int> normalMapRecords;

    void addNumbers(const Vector3Dd &value);
    void addNumbers(const ColorRgb &value);
    /** @return the place of the record of the image, or -1 for none */
    int addImage(const Image *image);
    int addNormalMap(const NormalMap *map);
    void addMaterials(
        const PreparedSimpleScene &scene, const RendererConfiguration &configuration, bool isLit);
    void addLights(
        const java::ArrayList<Light *> &lights, const RendererConfiguration &configuration);
    bool addBackground(const Background *background);

  public:
    /**
    Replaces the tables.
    @return false when a light or the background is of an unknown class
    */
    bool build(const PreparedSimpleScene &scene, const java::ArrayList<Light *> &lights,
        const Background *background, const RendererConfiguration &configuration);

    const java::ArrayList<double> &getNumbers() const;
    const java::ArrayList<int32_t> &getIntegers() const;
    const java::ArrayList<uint32_t> &getTexels() const;
};

#endif
