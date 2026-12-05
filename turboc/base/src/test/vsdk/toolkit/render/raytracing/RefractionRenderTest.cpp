#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/light/AmbientLight.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"
#include "vsdk/toolkit/render/raytracing/RefractionTestFactory.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"

<<<<<<< Updated upstream:turboc/base/src/test/vsdk/toolkit/render/raytracing/RefractionRenderTest.cpp
TEST(RefractionRenderTest, given_glassWithIndexOfAir_when_raytracing_then_sphereIsInvisible) {
    // 1. Arrange
=======
    // One glass body before the light.
    EXPECT_DOUBLE_EQ(0.9, ShadowTransmittance::evaluate(shadowRay, 4.5, bodies, &workspace, FALSE));
    // Two glass bodies multiply their transmission coefficients.
    EXPECT_DOUBLE_EQ(0.45, ShadowTransmittance::evaluate(shadowRay, 10.0, bodies, &workspace, FALSE));
    // An opaque body stops the light.
    EXPECT_DOUBLE_EQ(0.0, ShadowTransmittance::evaluate(shadowRay, 30.0, bodies, &workspace, FALSE));
    // Bodies behind the light do not cast shadows.
    EXPECT_DOUBLE_EQ(1.0, ShadowTransmittance::evaluate(shadowRay, 1.0, bodies, &workspace, FALSE));
}

TEST(RefractionReader, given_mitSurfaceWithIndex_when_reading_then_materialKeepsIt) {
    SimpleScene scene;
    ReaderMitScene reader;
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/glass_lens.ray", &scene);
    ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(3, bodies.size());
    EXPECT_DOUBLE_EQ(0.0, bodies.get(1)->getMaterial()->getRefractionCoefficient());
    EXPECT_DOUBLE_EQ(0.9, bodies.get(2)->getMaterial()->getRefractionCoefficient());
    EXPECT_DOUBLE_EQ(1.5, bodies.get(2)->getMaterial()->getIndexOfRefraction());
}

TEST(RefractionRender, given_glassWithIndexOfAir_when_raytracing_then_sphereIsInvisible) {
>>>>>>> Stashed changes:turboc/base/src/test/refraction_tests.cpp
    int width = 41;
    int height = 41;
    SimpleScene scene;
    Camera* camera = new Camera();
    camera->setPosition(Vector3Dd(-5, -5, 5));
    camera->setRotation(Matrix4x4d().eulerAnglesRotation(
        Math::toRadians(45), Math::toRadians(-35), 0));
    SimpleBackground* background = new SimpleBackground();
    background->setColor(0.2, 0.6, 0.4);
    scene.addCamera(camera);
    scene.addBackground(background);
    scene.addLight(new AmbientLight(ColorRgb(1, 1, 1)));
    SimpleMaterial clear;
    clear = clear.withAmbient(ColorRgb(0, 0, 0)).withDiffuse(ColorRgb(0, 0, 0))
                 .withSpecular(ColorRgb(0, 0, 0)).withRefractionCoefficient(1.0)
                 .withIndexOfRefraction(1.0);
    scene.addBody(createSphere(Vector3Dd(0, 0, 0), clear));
    SimpleSceneSnapshot* snapshot = scene.exportToSimpleSceneSnapshot(width, height);
    RendererConfiguration quality;
    RGBImageUncompressed image;
    image.init(width, height);

    SimpleRaytracer raytracer;

    // Action
    raytracer.execute(&image, &quality, snapshot, 0, 0);

    RGBPixel corner;
    RGBPixel center;
    image.getPixelRgb(0, 0, &corner);
    image.getPixelRgb(width / 2, height / 2, &center);

    // Assert
    EXPECT_EQ(corner.getR(), center.getR());
    EXPECT_EQ(corner.getG(), center.getG());
    EXPECT_EQ(corner.getB(), center.getB());
    delete snapshot;

    // Action
    // Control: the same sphere with a little ambient reflectance is seen at the center.
    scene.getSimpleBodies().get(0)->setMaterial(new SimpleMaterial(clear.withAmbient(ColorRgb(1, 0, 0))));
    snapshot = scene.exportToSimpleSceneSnapshot(width, height);
    raytracer.execute(&image, &quality, snapshot, 0, 0);
    image.getPixelRgb(width / 2, height / 2, &center);

    // Assert
    EXPECT_NE(corner.getR(), center.getR());
    delete snapshot;
}

TEST(RefractionRenderTest, given_clearAndGlassSpheres_when_raytracing_then_secondaryRaysAreCounted) {
    // 1. Arrange
    int width = 41;
    int height = 41;
    SimpleScene scene;
    Camera* camera = new Camera();
    camera->setPosition(Vector3Dd(-5, -5, 5));
    camera->setRotation(Matrix4x4d().eulerAnglesRotation(
        Math::toRadians(45), Math::toRadians(-35), 0));
    SimpleBackground* background = new SimpleBackground();
    background->setColor(0.2, 0.6, 0.4);
    scene.addCamera(camera);
    scene.addBackground(background);
    scene.addLight(new AmbientLight(ColorRgb(1, 1, 1)));
    SimpleMaterial clear;
    clear = clear.withRefractionCoefficient(1.0).withIndexOfRefraction(1.0);
    scene.addBody(createSphere(Vector3Dd(0, 0, 0), clear));
    RendererConfiguration quality;
    RGBImageUncompressed image;
    image.init(width, height);

    SimpleRaytracer raytracer;

    // Action
    // Index of air: the rays cross the sphere without bending
    SimpleSceneSnapshot* snapshot = scene.exportToSimpleSceneSnapshot(width, height);
    raytracer.execute(&image, &quality, snapshot, 0, 0);
    delete snapshot;
    RenderRayStatistics clearRays = raytracer.getRayStatistics();

    // Assert
    EXPECT_GT(clearRays.getTransmittedRays(), 0);
    EXPECT_EQ(clearRays.getRefractedRays(), 0);
    EXPECT_EQ(clearRays.getReflectedRays(), 0);
    // Every secondary ray is traced for its nearest hit as the camera rays
    EXPECT_EQ(clearRays.getRays(), (long long)width * height + clearRays.getTransmittedRays());

    // Action
    // Glass: the same paths are bent (and may be totally reflected inside)
    raytracer.clearRayStatistics();
    scene.getSimpleBodies().get(0)->setMaterial(new SimpleMaterial(glass(1.0)));
    snapshot = scene.exportToSimpleSceneSnapshot(width, height);
    raytracer.execute(&image, &quality, snapshot, 0, 0);
    delete snapshot;
    const RenderRayStatistics& glassRays = raytracer.getRayStatistics();

    // Assert
    EXPECT_GT(glassRays.getRefractedRays(), 0);
    EXPECT_EQ(glassRays.getTransmittedRays(), 0);
    EXPECT_EQ(glassRays.getRays(), (long long)width * height + glassRays.getReflectedRays()
        + glassRays.getRefractedRays() + glassRays.getTransmittedRays());
}

VITRAL_TEST_MAIN()
