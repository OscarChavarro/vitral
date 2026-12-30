#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/light/AmbientLight.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/IndirectIlluminationModel.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/render/TraceWorkspace.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationSelector.h"
#include "vsdk/toolkit/render/shaders/CookTorranceShader.h"
#include "vsdk/toolkit/render/shaders/PhongShader.h"

class Fixture {
  public:
    AmbientLight ambient;
    PointLight point;
    ArrayList<Light*> lights;
    ArrayList<SimpleBody*> noBodies;
    RayHit hit;
    SimpleMaterial material;
    TraceWorkspace workspace;

    Fixture() :
        ambient(ColorRgb(0.25, 0.5, 1.0)),
        point(Vector3Dd(0, 0, 10), ColorRgb(1, 1, 1)),
        hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE)
    {
        lights.add(&ambient);
        lights.add(&point);
        hit.setPoint(Vector3Dd(0, 0, 0));
        hit.setNormal(Vector3Dd(0, 0, 1));
        material = material.withAmbient(ColorRgb(0.2, 0.4, 0.6)).withDiffuse(ColorRgb(0.5, 0.5, 0.5));
    }

    ColorRgb shade(Shader& shader)
    {
        const PreparedSimpleScene noScene(noBodies);
        const SurfaceAppearance surface(&material);
        return shader.shadeLocal(&hit, 0, 0, 1, lights, noScene, surface, &workspace).getColor();
    }
};

TEST(LightingShaderIndirectIlluminationTest, given_noIndirectIllumination_when_shading_then_ambientTermIsRemoved) {
    // 1. Arrange
    Fixture fixture;
    PhongShader withAmbient;
    PhongShader withoutAmbient(IndirectIlluminationSelector::select((int)IndirectIlluminationModelUtil::NONE));

    // Action
    ColorRgb lit = fixture.shade(withAmbient);
    ColorRgb unlit = fixture.shade(withoutAmbient);

    // Assert
    // The constant ambient term is the ambient coefficient times the ambient emission
    EXPECT_NEAR(0.2 * 0.25, lit.r() - unlit.r(), 1e-12);
    EXPECT_NEAR(0.4 * 0.5, lit.g() - unlit.g(), 1e-12);
    EXPECT_NEAR(0.6 * 1.0, lit.b() - unlit.b(), 1e-12);
    EXPECT_GT(unlit.r(), 0.0);
}

TEST(LightingShaderIndirectIlluminationTest, given_cookTorranceWithoutIndirect_when_shading_then_ambientTermIsRemoved) {
    // 1. Arrange
    Fixture fixture;
    CookTorranceShader withAmbient(FALSE, FALSE);
    CookTorranceShader withoutAmbient(FALSE, FALSE,
        IndirectIlluminationSelector::select((int)IndirectIlluminationModelUtil::NONE));

    // Action
    ColorRgb lit = fixture.shade(withAmbient);
    ColorRgb unlit = fixture.shade(withoutAmbient);

    // Assert
    EXPECT_NEAR(0.2 * 0.25, lit.r() - unlit.r(), 1e-12);
    EXPECT_NEAR(0.4 * 0.5, lit.g() - unlit.g(), 1e-12);
    EXPECT_NEAR(0.6 * 1.0, lit.b() - unlit.b(), 1e-12);
}

VITRAL_TEST_MAIN()
