#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/render/TraceWorkspace.h"
#include "vsdk/toolkit/render/raytracing/RefractionTestFactory.h"
#include "vsdk/toolkit/render/shaders/ShadowTransmittance.h"

TEST(ShadowTransmittanceTest, given_blockers_when_evaluating_then_opaqueStopsAndGlassFilters) {
    // 1. Arrange
    SimpleScene scene;
    SimpleMaterial opaque;
    scene.addBody(createSphere(Vector3Dd(0, 0, 3), glass(0.9)));
    scene.addBody(createSphere(Vector3Dd(0, 0, 6), glass(0.5)));
    scene.addBody(createSphere(Vector3Dd(0, 0, 20), opaque));
    const PreparedSimpleScene bodies(scene.getSimpleBodies());
    TraceWorkspace workspace;
    Ray shadowRay(Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1));

    // Action
    const double oneGlass = ShadowTransmittance::evaluate(shadowRay, 4.5, bodies, &workspace, FALSE);
    const double twoGlasses = ShadowTransmittance::evaluate(shadowRay, 10.0, bodies, &workspace, FALSE);
    const double opaqueBody = ShadowTransmittance::evaluate(shadowRay, 30.0, bodies, &workspace, FALSE);
    const double bodiesBehindTheLight = ShadowTransmittance::evaluate(shadowRay, 1.0, bodies, &workspace, FALSE);

    // Assert
    // One glass body before the light.
    EXPECT_DOUBLE_EQ(0.9, oneGlass);
    // Two glass bodies multiply their transmission coefficients.
    EXPECT_DOUBLE_EQ(0.45, twoGlasses);
    // An opaque body stops the light.
    EXPECT_DOUBLE_EQ(0.0, opaqueBody);
    // Bodies behind the light do not cast shadows.
    EXPECT_DOUBLE_EQ(1.0, bodiesBehindTheLight);
}

VITRAL_TEST_MAIN()
