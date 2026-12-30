#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/background/CubeMapBackground.h"
#include "vsdk/toolkit/environment/background/FixedBackground.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/background/SphereMapBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/light/DirectionalLight.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/light/SpotLight.h"
#include "vsdk/toolkit/environment/material/IndirectIlluminationModel.h"
#include "vsdk/toolkit/environment/material/MicroFacetedMaterial.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SurfaceAppearance.h"
#include "vsdk/toolkit/media/image/NormalMap.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/render/vulkan14/simpleRaytracer/VulkanShadingTables.h"

void
VulkanShadingTables::addNumbers(const Vector3Dd &value)
{
    numbers.add(value.x());
    numbers.add(value.y());
    numbers.add(value.z());
}

void
VulkanShadingTables::addNumbers(const ColorRgb &value)
{
    numbers.add(value.r());
    numbers.add(value.g());
    numbers.add(value.b());
}

int
VulkanShadingTables::addImage(const Image *image)
{
    if (image == nullptr || image->getXSize() <= 0 || image->getYSize() <= 0) {
        return -1;
    }
    const int *known = imageRecords.get(image);
    if (known != nullptr) {
        return *known;
    }
    const int record = static_cast<int>(integers.size());
    imageRecords.put(image, record);
    integers.add(static_cast<int32_t>(texels.size()));
    integers.add(image->getXSize());
    integers.add(image->getYSize());
    RGBPixel pixel;
    for (int j = 0; j < image->getYSize(); j++) {
        for (int i = 0; i < image->getXSize(); i++) {
            image->getPixelRgb(i, j, &pixel);
            texels.add(static_cast<uint32_t>(static_cast<unsigned char>(pixel.getR())) |
                static_cast<uint32_t>(static_cast<unsigned char>(pixel.getG())) << 8 |
                static_cast<uint32_t>(static_cast<unsigned char>(pixel.getB())) << 16 | 0xFF000000u);
        }
    }
    return record;
}

int
VulkanShadingTables::addNormalMap(const NormalMap *map)
{
    if (map == nullptr || map->getXSize() <= 0 || map->getYSize() <= 0) {
        return -1;
    }
    const int *known = normalMapRecords.get(map);
    if (known != nullptr) {
        return *known;
    }
    const int record = static_cast<int>(integers.size());
    normalMapRecords.put(map, record);
    integers.add(static_cast<int32_t>(numbers.size()));
    integers.add(map->getXSize());
    integers.add(map->getYSize());
    // Without a scale the map perturbs nothing, as with a null one
    const Vector3Dd *scale = map->getBumpMapScale();
    addNumbers(scale != nullptr ? *scale : Vector3Dd(0.0, 0.0, 0.0));
    delete scale;
    for (int j = 0; j < map->getYSize(); j++) {
        for (int i = 0; i < map->getXSize(); i++) {
            const Vector3Dd *normal = map->getNormal(i, j);
            addNumbers(*normal);
            delete normal;
        }
    }
    return record;
}

void
VulkanShadingTables::addMaterials(
    const PreparedSimpleScene &scene, const RendererConfiguration &configuration, bool isLit)
{
    static const double DEFAULT_ROUGHNESS = 0.35; // Of `CookTorranceShader`
    const int shading = configuration.getShadingType();
    const bool isPhong = shading == RendererConfiguration::SHADING_TYPE_PHONG;
    const bool isCookTorrance = shading == RendererConfiguration::SHADING_TYPE_COOK_TERRANCE;
    const int appearances = scene.getNumberOfAppearances();
    const SimpleMaterial defaultMaterial;

    java::ArrayList<int32_t> maps;
    java::ArrayList<const NormalMap *> normalMaps;
    integers.set(MATERIAL_NUMBERS, static_cast<int32_t>(numbers.size()));
    int body = 0;
    for (int i = 0; i < appearances; i++) {
        while (body + 1 < scene.getNumberOfBodies() &&
            scene.getScene().getFirstMaterialIndex(body + 1) <= i) {
            body++;
        }
        const SurfaceAppearance &appearance = scene.getAppearance(i);
        const SimpleMaterial &material =
            appearance.getMaterial() != nullptr ? *appearance.getMaterial() : defaultMaterial;
        addNumbers(material.getAmbientReference());
        addNumbers(material.getDiffuseReference());
        addNumbers(material.getSpecularReference());
        numbers.add(material.getPhongExponent());
        numbers.add(material.getReflectionCoefficient());
        numbers.add(material.getRefractionCoefficient());
        numbers.add(material.getIndexOfRefraction());
        const MicroFacetedMaterial *faceted = dynamic_cast<const MicroFacetedMaterial *>(&material);
        addNumbers(faceted != nullptr ? faceted->getFresnelF0() : material.getSpecular());
        numbers.add(faceted != nullptr ? faceted->getRoughness() : DEFAULT_ROUGHNESS);
        numbers.add(faceted != nullptr ? faceted->getAlpha() : DEFAULT_ROUGHNESS * DEFAULT_ROUGHNESS);
        numbers.add(faceted != nullptr ? faceted->getKd() : 1.0);
        numbers.add(faceted != nullptr ? faceted->getKs() : 1.0);

        // The data that `SimpleRaytracer::buildSurfaceDetailMask` asks for,
        // from the appearance of the body also for the leaves of a CSG one
        const SurfaceAppearance &whole = scene.getBodyAppearance(body);
        const SimpleMaterial *wholeMaterial = whole.getMaterial();
        const bool hasPoint = isLit || (wholeMaterial != nullptr &&
            (wholeMaterial->getReflectionCoefficient() > 0 ||
                wholeMaterial->getRefractionCoefficient() > 0));
        const bool hasTangent =
            hasPoint && configuration.isBumpMapSet() && whole.getNormalMap() != nullptr;
        const bool hasUv = hasTangent || (configuration.isTextureSet() && whole.getTexture() != nullptr);
        maps.add(hasUv && configuration.isTextureSet() ? addImage(appearance.getTexture()) : -1);
        maps.add(-1);
        normalMaps.add(
            hasTangent && (isPhong || isCookTorrance) ? appearance.getNormalMap() : nullptr);
    }
    // After the rows of all the materials, which are consecutive
    for (int i = 0; i < appearances; i++) {
        maps.set(2L * i + 1, addNormalMap(normalMaps.get(i)));
    }
    integers.set(MATERIAL_INTEGERS, static_cast<int32_t>(integers.size()));
    for (long int i = 0; i < maps.size(); i++) {
        integers.add(maps.get(i));
    }
}

void
VulkanShadingTables::addLights(
    const java::ArrayList<Light *> &lights, const RendererConfiguration &configuration)
{
    const bool isAmbientUsed = (configuration.getIndirectIlluminationModels() &
        IndirectIlluminationModelUtil::bit(IndirectIlluminationModel::CONSTANT_AMBIENT)) != 0;
    ColorRgb ambient(0.0, 0.0, 0.0);
    java::ArrayList<int32_t> types;
    integers.set(LIGHT_NUMBERS, static_cast<int32_t>(numbers.size()));
    for (long int i = 0; i < lights.size(); i++) {
        const Light *light = lights.get(i);
        if (light == nullptr) {
            continue;
        }
        const ColorRgb &emission = light->getEmission();
        if (light->isAmbient()) {
            if (isAmbientUsed) {
                ambient = ColorRgb(ambient.r() + emission.r(), ambient.g() + emission.g(),
                    ambient.b() + emission.b());
            }
            continue;
        }
        const SpotLight *spot = dynamic_cast<const SpotLight *>(light);
        types.add(spot != nullptr ? LIGHT_SPOT :
            dynamic_cast<const DirectionalLight *>(light) != nullptr ? LIGHT_DIRECTIONAL : LIGHT_POINT);
        addNumbers(light->getPosition());
        addNumbers(emission);
        const Vector3Dd axis = spot != nullptr ?
            spot->getPointsAt().subtract(spot->getPosition()) : Vector3Dd(0.0, 0.0, 0.0);
        const double length = axis.length();
        addNumbers(length > 0.0 ? axis.multiply(1.0 / length) : axis);
        numbers.add(spot != nullptr ? spot->getCoefficient() : 0.0);
        numbers.add(spot != nullptr ? spot->getRadius() : 0.0);
        numbers.add(spot != nullptr ? spot->getFalloff() : 0.0);
    }
    integers.set(LIGHT_COUNT, static_cast<int32_t>(types.size()));
    integers.set(LIGHT_INTEGERS, static_cast<int32_t>(integers.size()));
    for (long int i = 0; i < types.size(); i++) {
        integers.add(types.get(i));
    }
    integers.set(AMBIENT_NUMBERS, static_cast<int32_t>(numbers.size()));
    addNumbers(ambient);
}

bool
VulkanShadingTables::addBackground(const Background *background)
{
    integers.set(BACKGROUND_NUMBERS, static_cast<int32_t>(numbers.size()));
    const CubeMapBackground *cubemap = dynamic_cast<const CubeMapBackground *>(background);
    if (cubemap != nullptr) {
        java::ArrayList<int32_t> records;
        for (int i = 0; i < 6; i++) {
            records.add(addImage(cubemap->getImages()[i]));
        }
        integers.set(BACKGROUND_TYPE, BACKGROUND_CUBEMAP);
        integers.set(BACKGROUND_INTEGERS, static_cast<int32_t>(integers.size()));
        for (long int i = 0; i < records.size(); i++) {
            integers.add(records.get(i));
        }
        return true;
    }
    const SphereMapBackground *sphereMap = dynamic_cast<const SphereMapBackground *>(background);
    if (sphereMap != nullptr) {
        const int record = addImage(sphereMap->getImage());
        integers.set(BACKGROUND_TYPE, BACKGROUND_SPHERE_MAP);
        integers.set(BACKGROUND_INTEGERS, static_cast<int32_t>(integers.size()));
        integers.add(record);
        return true;
    }
    const FixedBackground *fixed = dynamic_cast<const FixedBackground *>(background);
    if (fixed != nullptr && fixed->getCamera() != nullptr) {
        const Camera &camera = *fixed->getCamera();
        const Vector3Dd right = camera.getRightWithScale();
        const Vector3Dd up = camera.getUpWithScale();
        addNumbers(right.multiply(0.5 / right.dotProduct(right)));
        addNumbers(up.multiply(0.5 / up.dotProduct(up)));
        addNumbers(camera.getFront());
        numbers.add(1.0 / camera.getViewportYSize());
        const int record = addImage(fixed->getImage());
        integers.set(BACKGROUND_TYPE, BACKGROUND_FIXED);
        integers.set(BACKGROUND_INTEGERS, static_cast<int32_t>(integers.size()));
        integers.add(record);
        return true;
    }
    const SimpleBackground *simple = dynamic_cast<const SimpleBackground *>(background);
    integers.set(BACKGROUND_TYPE, BACKGROUND_COLOR);
    addNumbers(simple != nullptr ? const_cast<SimpleBackground *>(simple)->colorInDireccion(
        Vector3Dd(1.0, 0.0, 0.0)) : ColorRgb(0.0, 0.0, 0.0));
    return simple != nullptr;
}

bool
VulkanShadingTables::build(const PreparedSimpleScene &scene,
    const java::ArrayList<Light *> &lights, const Background *background,
    const RendererConfiguration &configuration)
{
    numbers.clear();
    integers.clear();
    texels.clear();
    imageRecords.clear();
    normalMapRecords.clear();
    for (int i = 0; i < HEADER_SIZE; i++) {
        integers.add(0);
    }
    const int shading = configuration.getShadingType();
    integers.set(SHADING_MODEL, shading);
    addLights(lights, configuration);
    addMaterials(scene, configuration,
        shading != RendererConfiguration::SHADING_TYPE_NOLIGHT && integers.get(LIGHT_COUNT) > 0);
    return addBackground(background);
}

const java::ArrayList<double> &
VulkanShadingTables::getNumbers() const
{
    return numbers;
}

const java::ArrayList<int32_t> &
VulkanShadingTables::getIntegers() const
{
    return integers;
}

const java::ArrayList<uint32_t> &
VulkanShadingTables::getTexels() const
{
    return texels;
}
