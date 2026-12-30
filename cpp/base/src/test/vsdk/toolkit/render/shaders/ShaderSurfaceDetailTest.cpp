#include <gtest/gtest.h>

#include <cmath>
#include <typeinfo>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/MicroFacetedMaterial.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/PreparedSceneIntersector.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SurfaceAppearance.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/NormalMap.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/render/TraceWorkspace.h"
#include "vsdk/toolkit/render/shaders/ConstantShader.h"
#include "vsdk/toolkit/render/shaders/ConstantTextureShader.h"
#include "vsdk/toolkit/render/shaders/CookTorranceShader.h"
#include "vsdk/toolkit/render/shaders/CpuTextureSamplingConfig.h"
#include "vsdk/toolkit/render/shaders/FlatShader.h"
#include "vsdk/toolkit/render/shaders/FlatTexturedShader.h"
#include "vsdk/toolkit/render/shaders/GouraudTextureShader.h"
#include "vsdk/toolkit/render/shaders/PhongBumpShader.h"
#include "vsdk/toolkit/render/shaders/PhongShader.h"
#include "vsdk/toolkit/render/shaders/PhongTextureBumpShader.h"
#include "vsdk/toolkit/render/shaders/PhongTextureShader.h"
#include "vsdk/toolkit/render/shaders/ShaderSelector.h"

/*
C++ counterpart of Java's `ShaderSurfaceDetailTest`: the shader chosen for each
configuration, and the effect of the textures and bump maps on the color of a
point lit and seen from its normal, where the color is known.
*/
namespace {

const double EPS = 1e-9;

/** A point at the origin with normal +z, lit and seen from +z. */
class Fixture {
public:
    PointLight light;
    java::ArrayList<Light*> lights;
    java::ArrayList<SimpleBody*> noBodies;
    RayHit hit;
    TraceWorkspace workspace;

    Fixture() :
        light(Vector3Dd(0, 0, 10), ColorRgb(1, 0.5, 0.25)),
        hit(RayHit::DETAIL_ALL, false)
    {
        lights.add(&light);
        hit.setPoint(Vector3Dd(0, 0, 0));
        hit.setNormal(Vector3Dd(0, 0, 1));
        hit.setTangent(Vector3Dd(1, 0, 0));
        hit.setU(0.5);
        hit.setV(0.5);
    }

    Shader::LocalShadingResult shade(Shader& shader, const SurfaceAppearance& surface)
    {
        return shader.shadeLocal(&hit, 0, 0, 1, lights, PreparedSceneIntersector(PreparedSimpleScene(noBodies)), surface, &workspace);
    }
};

SimpleMaterial matte()
{
    return SimpleMaterial().withAmbient(ColorRgb(0, 0, 0)).withDiffuse(ColorRgb(0.5, 0.5, 0.5))
        .withSpecular(ColorRgb(0, 0, 0));
}

void putColor(RGBImageUncompressed& image, int x, int y, int r, int g, int b)
{
    RGBPixel p((char)r, (char)g, (char)b);
    image.putPixelRgb(x, y, &p);
}

void expectColor(double r, double g, double b, const ColorRgb& color)
{
    EXPECT_NEAR(r, color.r(), EPS);
    EXPECT_NEAR(g, color.g(), EPS);
    EXPECT_NEAR(b, color.b(), EPS);
}

void expectDirection(double x, double y, double z, const Vector3Dd& v)
{
    const double length = std::sqrt(x * x + y * y + z * z);
    EXPECT_NEAR(x / length, v.x(), EPS);
    EXPECT_NEAR(y / length, v.y(), EPS);
    EXPECT_NEAR(z / length, v.z(), EPS);
}

/** Image 2 x 1 of a red texel and a blue one. */
void initRedAndBlue(RGBImageUncompressed& image)
{
    image.init(2, 1);
    putColor(image, 0, 0, 255, 0, 0);
    putColor(image, 1, 0, 0, 0, 255);
}

/** Heights that grow by 0.2 of the full range at each texel of an axis. */
void initRamp(NormalMap& map, bool alongX)
{
    IndexedColorImageUncompressed heights;
    heights.init(5, 5);
    for ( int y = 0; y < 5; y++ ) {
        for ( int x = 0; x < 5; x++ ) {
            heights.putPixel(x, y, (char)(51 * (alongX ? x : y)));
        }
    }
    map.importBumpMap(&heights, Vector3Dd(1, 1, 1));
}

bool selects(const std::type_info& shaderClass, int shadingType, bool withTexture, bool withBumpMap)
{
    RendererConfiguration quality;
    quality.setShadingType(shadingType);
    quality.setTexture(withTexture);
    quality.setBumpMap(withBumpMap);
    Shader* shader = ShaderSelector::select(&quality);
    const bool out = typeid(*shader) == shaderClass;
    delete shader;
    return out;
}

}

TEST(ShaderSurfaceDetailTest, given_eachConfiguration_when_selected_then_hasTheShaderOfItsModelAndDetails)
{
    // Action / Assert
    const int noLight = RendererConfiguration::SHADING_TYPE_NOLIGHT;
    const int flat = RendererConfiguration::SHADING_TYPE_FLAT;
    const int gouraud = RendererConfiguration::SHADING_TYPE_GOURAUD;
    const int phong = RendererConfiguration::SHADING_TYPE_PHONG;
    const int cookTorrance = RendererConfiguration::SHADING_TYPE_COOK_TERRANCE;
    EXPECT_TRUE(selects(typeid(ConstantShader), noLight, false, false));
    EXPECT_TRUE(selects(typeid(ConstantTextureShader), noLight, true, false));
    EXPECT_TRUE(selects(typeid(FlatShader), flat, false, false));
    EXPECT_TRUE(selects(typeid(FlatTexturedShader), flat, true, false));
    EXPECT_TRUE(selects(typeid(GouraudTextureShader), gouraud, false, false));
    EXPECT_TRUE(selects(typeid(PhongShader), phong, false, false));
    EXPECT_TRUE(selects(typeid(PhongTextureShader), phong, true, false));
    EXPECT_TRUE(selects(typeid(PhongBumpShader), phong, false, true));
    EXPECT_TRUE(selects(typeid(PhongTextureBumpShader), phong, true, true));
    EXPECT_TRUE(selects(typeid(CookTorranceShader), cookTorrance, true, true));
}

TEST(ShaderSurfaceDetailTest, given_textureOfTwoTexels_when_sampled_then_theirCentersHaveTheirColor)
{
    // 1. Arrange
    RGBImageUncompressed image;
    initRedAndBlue(image);

    // Action / Assert: the centers are at 1/4 and 3/4, and the edge between them is their mean
    expectColor(1, 0, 0, CpuTextureSamplingConfig::sample(&image, 0.25, 0.5));
    expectColor(0, 0, 1, CpuTextureSamplingConfig::sample(&image, 0.75, 0.5));
    expectColor(0.5, 0, 0.5, CpuTextureSamplingConfig::sample(&image, 0.5, 0.5));

    // Action: without offset each texel starts at its left border
    CpuTextureSamplingConfig::setTextureOffsetTexels(0, 0);
    const ColorRgb atBorder = CpuTextureSamplingConfig::sample(&image, 0.5, 0);
    const ColorRgb atCenter = CpuTextureSamplingConfig::sample(&image, 0.25, 0);
    CpuTextureSamplingConfig::setTextureOffsetTexels(-0.5, -0.5);

    // Assert
    expectColor(0, 0, 1, atBorder);
    expectColor(0.5, 0, 0.5, atCenter);
    expectColor(0, 0, 0, CpuTextureSamplingConfig::sample(nullptr, 0.5, 0.5));
}

TEST(ShaderSurfaceDetailTest, given_texture_when_shadedWithoutLight_then_theColorIsTheProductWithTheDiffuse)
{
    // 1. Arrange
    Fixture fixture;
    RGBImageUncompressed image;
    initRedAndBlue(image);
    SimpleMaterial material = matte();
    fixture.hit.setU(0.75);
    ConstantTextureShader shader;
    ConstantShader withoutTexture;

    // Action
    const Shader::LocalShadingResult textured = fixture.shade(shader, SurfaceAppearance(&material, &image));
    const Shader::LocalShadingResult plain = fixture.shade(shader, SurfaceAppearance(&material));
    const Shader::LocalShadingResult constant = fixture.shade(withoutTexture, SurfaceAppearance(&material, &image));

    // Assert
    expectColor(0, 0, 0.5, textured.getColor());
    expectColor(0.5, 0.5, 0.5, plain.getColor());
    expectColor(0.5, 0.5, 0.5, constant.getColor());
    expectDirection(0, 0, 1, textured.getNormal());
}

TEST(ShaderSurfaceDetailTest, given_texture_when_shadedWithPhong_then_onlyTheDiffuseTermHasItsColor)
{
    // 1. Arrange
    Fixture fixture;
    RGBImageUncompressed image;
    initRedAndBlue(image);
    SimpleMaterial material = matte().withSpecular(ColorRgb(0.3, 0.3, 0.3));
    fixture.hit.setU(0.25);
    PhongTextureShader phong;
    PhongShader withoutTexture;

    // Action
    const ColorRgb textured = fixture.shade(phong, SurfaceAppearance(&material, &image)).getColor();
    const ColorRgb plain = fixture.shade(withoutTexture, SurfaceAppearance(&material, &image)).getColor();

    // Assert: seen from the direction of the reflection, all the specular
    expectColor(0.8, 0.5 * 0.3, 0.25 * 0.3, textured);
    expectColor(0.8, 0.5 * 0.8, 0.25 * 0.8, plain);
}

TEST(ShaderSurfaceDetailTest, given_heightRamps_when_shaded_then_theNormalTiltsAgainstTheSlope)
{
    // 1. Arrange: a slope of 0.4 in two texels, as the derivatives of the map are taken
    Fixture fixture;
    SimpleMaterial material = matte();
    NormalMap alongX;
    NormalMap alongY;
    initRamp(alongX, true);
    initRamp(alongY, false);
    PhongBumpShader phong;
    CookTorranceShader cookTorrance(false, true);
    Shader* shaders[2] = {&phong, &cookTorrance};

    for ( int i = 0; i < 2; i++ ) {
        // Action
        const Shader::LocalShadingResult x = fixture.shade(*shaders[i], SurfaceAppearance(&material, nullptr, &alongX));
        const Shader::LocalShadingResult y = fixture.shade(*shaders[i], SurfaceAppearance(&material, nullptr, &alongY));

        // Assert: the rows of the image grow against the v axis
        expectDirection(-0.4, 0, 1, x.getNormal());
        expectDirection(0, 0.4, 1, y.getNormal());
        if ( i == 0 ) {
            // The diffuse term follows the cosine of the tilt
            EXPECT_NEAR(0.5 / std::sqrt(1.16), x.getColor().r(), EPS);
        }
    }
}

TEST(ShaderSurfaceDetailTest, given_unusableBumpData_when_shaded_then_theNormalIsKept)
{
    // 1. Arrange: no map, a map without normals, and a tangent along the normal
    Fixture fixture;
    Fixture withoutTangent;
    withoutTangent.hit.setTangent(Vector3Dd(0, 0, 1));
    SimpleMaterial material = matte();
    NormalMap zeros;
    zeros.init(2, 2);
    zeros.setBumpMapScale(Vector3Dd(1, 1, 1));
    NormalMap ramp;
    initRamp(ramp, true);
    PhongBumpShader phong;
    CookTorranceShader cookTorrance(false, true);
    Shader* shaders[2] = {&phong, &cookTorrance};

    for ( int i = 0; i < 2; i++ ) {
        // Action / Assert
        expectDirection(0, 0, 1, fixture.shade(*shaders[i], SurfaceAppearance(&material)).getNormal());
        expectDirection(0, 0, 1, fixture.shade(*shaders[i], SurfaceAppearance(&material, nullptr, &zeros)).getNormal());
        expectDirection(0, 0, 1,
            withoutTangent.shade(*shaders[i], SurfaceAppearance(&material, nullptr, &ramp)).getNormal());
    }
}

TEST(ShaderSurfaceDetailTest, given_microfacets_when_seenFromTheLight_then_hasTheReflectanceOfTheBeckmannPeak)
{
    // 1. Arrange
    Fixture fixture;
    MicroFacetedMaterial metal;
    SimpleMaterial plastic = matte().withSpecular(ColorRgb(0.3, 0.2, 0.1));
    RGBImageUncompressed image;
    initRedAndBlue(image);
    fixture.hit.setU(0.75);
    CookTorranceShader shader(true, false);

    // Action
    const ColorRgb ofMetal = fixture.shade(shader, SurfaceAppearance(&metal)).getColor();
    const ColorRgb ofPlastic = fixture.shade(shader, SurfaceAppearance(&plastic, &image)).getColor();

    // Assert: D = 1 / (pi m^2), G = 1 and F = F0; without microfacets data, m is 0.35
    const double pi = 3.14159265358979323846;
    const double m = metal.getRoughness();
    const double peak = metal.getKs() / (4 * pi * m * m);
    expectColor(metal.getKd() * metal.getDiffuse().r() + peak * metal.getFresnelF0().r(),
        0.5 * (metal.getKd() * metal.getDiffuse().g() + peak * metal.getFresnelF0().g()),
        0.25 * (metal.getKd() * metal.getDiffuse().b() + peak * metal.getFresnelF0().b()), ofMetal);
    const double plasticPeak = 1 / (4 * pi * 0.35 * 0.35);
    expectColor(0.3 * plasticPeak, 0.5 * 0.2 * plasticPeak, 0.25 * (0.5 + 0.1 * plasticPeak), ofPlastic);
}
