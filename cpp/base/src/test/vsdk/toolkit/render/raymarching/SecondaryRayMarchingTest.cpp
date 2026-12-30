#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"
#include "vsdk/toolkit/render/raymarching/SimpleRaymarcher.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"

static const int WIDTH = 120;
static const int HEIGHT = 90;
static const double STEP = 0.01;

static void addBody(SimpleScene& scene, Geometry* geometry, const Vector3Dd& position, double refraction = 0,
    double reflection = 0)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(geometry);
    body->setPosition(position);
    body->setMaterial(new SimpleMaterial(
        SimpleMaterial().withDiffuse(ColorRgb(0.6, 0.4, 0.3)).withRefractionCoefficient(refraction)
            .withReflectionCoefficient(reflection)));
    scene.addBody(body);
}

static RaymarchingConfiguration withMethod(int method)
{
    RaymarchingConfiguration configuration;
    configuration.setMethod(static_cast<RaymarchingMethod>(method));
    configuration.setStepSize(STEP);
    configuration.setMaximumSteps(40000); // Of the fixed step, to reach the horizon
    return configuration;
}

/** Scratch of the queries of a test */
struct Query {
    RayQueryWorkspace workspace;
    RayHit hit;
    RayHit scratch;
    Query() : hit(RayHit::DETAIL_NONE, false), scratch(RayHit::DETAIL_NONE, false) {}

    double light(const SceneIntersector& scene, const Vector3Dd& from, const Vector3Dd& to)
    {
        const Vector3Dd path = to.subtract(from);
        return scene.transmittance(Ray(from, path), VSDK::EPSILON, path.length(), &scratch, &workspace, false);
    }
};

static int largestDifference(RGBImageUncompressed& a, RGBImageUncompressed& b, int x, int y)
{
    RGBPixel p;
    RGBPixel q;
    a.getPixelRgb(x, y, &p);
    b.getPixelRgb(x, y, &q);
    const int r = java::Math::abs((int)(unsigned char)p.getR() - (int)(unsigned char)q.getR());
    const int g = java::Math::abs((int)(unsigned char)p.getG() - (int)(unsigned char)q.getG());
    const int bl = java::Math::abs((int)(unsigned char)p.getB() - (int)(unsigned char)q.getB());
    return java::Math::max(r, java::Math::max(g, bl));
}

class SecondaryRayMarchingTest : public ::testing::TestWithParam<int> {
};

TEST_P(SecondaryRayMarchingTest, given_bodiesBetweenPointAndLight_when_marching_then_eachOneRemovesItsLight)
{
    // 1. Arrange
    SimpleScene scene;
    addBody(scene, new Sphere(0.5), Vector3Dd(0, 0, 0), 0.5);
    addBody(scene, new Box(1, 1, 1), Vector3Dd(3, 0, 0), 0.25);
    addBody(scene, new Sphere(0.5), Vector3Dd(6, 0, 0));
    addBody(scene, new Cone(0.5, 0.5, 1, true, false, false), Vector3Dd(0, 3, -0.5)); // Without a distance
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    const RaymarchingIntersector marcher(prepared, withMethod(GetParam()));
    Query query;

    // Action / Assert
    EXPECT_DOUBLE_EQ(1.0, query.light(marcher, Vector3Dd(-2, 0, 0), Vector3Dd(-1, 0, 0)));
    EXPECT_DOUBLE_EQ(0.5, query.light(marcher, Vector3Dd(-2, 0, 0), Vector3Dd(2, 0, 0)));
    EXPECT_DOUBLE_EQ(0.125, query.light(marcher, Vector3Dd(-2, 0, 0), Vector3Dd(5, 0, 0)));
    EXPECT_DOUBLE_EQ(0.0, query.light(marcher, Vector3Dd(-2, 0, 0), Vector3Dd(8, 0, 0)));
    EXPECT_DOUBLE_EQ(0.5, query.light(marcher, Vector3Dd(0, 0, 0), Vector3Dd(2, 0, 0))); // From the inside
    EXPECT_DOUBLE_EQ(1.0, query.light(marcher, Vector3Dd(-2, 3, 0), Vector3Dd(2, 3, 0)));
    EXPECT_EQ(6, query.workspace.getRaymarchingStatistics().getRays());
    EXPECT_EQ(0, query.workspace.getRaymarchingStatistics().getRaysAtStepLimit());
}

TEST_P(SecondaryRayMarchingTest, given_hitsOfTheSameMethod_when_marchingToTheLight_then_surfacesDoNotShadowThemselves)
{
    // 1. Arrange
    Geometry* geometries[3] = {new Sphere(1), new Box(1.6, 1.6, 1.6), new PlanarHalfSpace(0, 0, 1, 0)};
    const RaymarchingConfiguration configuration = withMethod(GetParam());
    for ( int g = 0; g < 3; g++ ) {
        SCOPED_TRACE(g);
        SimpleScene scene;
        addBody(scene, geometries[g], Vector3Dd(0, 0, 0));
        const PreparedSimpleScene prepared(scene.getSimpleBodies());
        const Vector3Dd eye(-5, -4, 5);
        RaymarchingConfiguration fromEye = configuration;
        fromEye.setEye(eye);
        const RaymarchingIntersector marcher(prepared, fromEye);
        Query query;
        RayHit surface;
        java::Random random(5);
        int lit = 0;
        int dark = 0;
        int different = 0;
        int crossing = 0;

        // Action
        for ( int i = 0; i < 2000; i++ ) {
            const Vector3Dd target(2 * random.nextDouble() - 1, 2 * random.nextDouble() - 1, 2 * random.nextDouble() - 1);
            const Ray ray(eye, target.subtract(eye));
            if ( !marcher.closestHit(ray, VSDK::EPSILON, &query.hit, &query.scratch, &query.workspace) ) {
                continue;
            }
            const Ray hitRay = ray.withT(query.hit.getHitDistance());
            marcher.resolveSurface(hitRay, query.hit, RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, &surface);
            const Vector3Dd light(3, -4, 4);
            const Vector3Dd path = light.subtract(surface.getPoint());
            const double cosine = surface.getNormal().dotProduct(path) / path.length();
            if ( cosine > 0.02 ) {
                lit++;
                different += query.light(marcher, surface.getPoint(), light) != 1.0 ? 1 : 0;
            }
            else if ( cosine < -0.3 ) {
                dark++;
                crossing += query.light(marcher, surface.getPoint(), light) != 0.0 ? 1 : 0;
            }
        }

        // Assert: a solid without concavities gives light to what faces it and to nothing else
        // (next to an edge the ray may cross less than the error of the point)
        EXPECT_EQ(0, different);
        EXPECT_LE(crossing, dark / 20);
        EXPECT_GT(lit, 300);
        EXPECT_TRUE(g == 2 || dark > 20) << dark;
    }
}

TEST_P(SecondaryRayMarchingTest, given_scene_when_marching_then_shadowsAreThoseOfTheRaytracer)
{
    // 1. Arrange
    SimpleScene scene;
    Camera* camera = new Camera();
    SimpleBackground* background = new SimpleBackground();
    addBody(scene, new Sphere(0.6), Vector3Dd(0.8, -0.8, 0.8));
    addBody(scene, new Torus(0.8, 0.25), Vector3Dd(-0.6, 0.6, 0.3));
    addBody(scene, new PlanarHalfSpace(0, 0, 1, 0), Vector3Dd(0, 0, 0));
    camera->setPosition(Vector3Dd(-5, -5, 5));
    camera->setRotation(Matrix4x4d().eulerAnglesRotation(java::Math::toRadians(45), java::Math::toRadians(-35), 0));
    background->setColor(0.2, 0.3, 0.4);
    scene.addCamera(camera);
    scene.addBackground(background);
    scene.addLight(new PointLight(Vector3Dd(3, -3, 4), ColorRgb(1, 1, 1)));
    SimpleSceneSnapshot* snapshot = scene.exportToSimpleSceneSnapshot(WIDTH, HEIGHT);
    RendererConfiguration quality;
    RGBImageUncompressed expected;
    RGBImageUncompressed actual;
    RGBImageUncompressed withoutShadows;
    expected.init(WIDTH, HEIGHT);
    actual.init(WIDTH, HEIGHT);
    withoutShadows.init(WIDTH, HEIGHT);
    SimpleRaytracer raytracer;
    raytracer.setReflectionEnabled(false);
    raytracer.setRefractionEnabled(false);
    SimpleRaymarcher raymarcher(withMethod(GetParam()));

    // Action
    raytracer.execute(&expected, &quality, snapshot, 0, 0, DepthBufferMode::NONE, 0, 0, WIDTH, HEIGHT);
    raymarcher.execute(&actual, &quality, snapshot, 0);
    const long long shadowRays = raymarcher.getRayStatistics().getShadowRays();
    const long long marchedRays = raymarcher.getMarchingStatistics().getRays();
    raymarcher.setShadowsEnabled(false);
    raymarcher.execute(&withoutShadows, &quality, snapshot, 0);

    // Assert
    int different = 0;
    int shadowed = 0;
    for ( int y = 0; y < HEIGHT; y++ ) {
        for ( int x = 0; x < WIDTH; x++ ) {
            different += largestDifference(expected, actual, x, y) > 8 ? 1 : 0;
            shadowed += largestDifference(actual, withoutShadows, x, y) > 8 ? 1 : 0;
        }
    }
    // At the edges of the shadows. The hits of enhanced sphere tracing have an error of half a pixel, which is large
    // in this small image: with that of the unbounding spheres, their different pixels are as many
    const bool wide = GetParam() == (int)RaymarchingMethod::ENHANCED_SPHERE_TRACING;
    EXPECT_LE(different, WIDTH * HEIGHT / (wide ? 50 : 200));
    EXPECT_GT(shadowed, WIDTH * HEIGHT / 100);
    EXPECT_GT(shadowRays, WIDTH * HEIGHT / 2);
    EXPECT_EQ((long long)WIDTH * HEIGHT + shadowRays, marchedRays);
    EXPECT_EQ(0, raymarcher.getRayStatistics().getShadowRays());
    delete snapshot;
}

TEST_P(SecondaryRayMarchingTest, given_hitsOfTheSameMethod_when_reflecting_then_convexSolidsAreNotHitAgain)
{
    // 1. Arrange
    Geometry* geometries[3] = {new Sphere(1), new Box(1.6, 1.6, 1.6), new PlanarHalfSpace(0, 0, 1, 0)};
    const Vector3Dd eye(-5, -4, 5);
    RaymarchingConfiguration configuration = withMethod(GetParam());
    configuration.setEye(eye);
    for ( int g = 0; g < 3; g++ ) {
        SCOPED_TRACE(g);
        SimpleScene scene;
        addBody(scene, geometries[g], Vector3Dd(0, 0, 0));
        const PreparedSimpleScene prepared(scene.getSimpleBodies());
        const RaymarchingIntersector marcher(prepared, configuration);
        Query query;
        RayHit surface;
        java::Random random(8);
        int reflected = 0;
        int hitAgain = 0;

        // Action
        for ( int i = 0; i < 2000; i++ ) {
            const Vector3Dd target(2 * random.nextDouble() - 1, 2 * random.nextDouble() - 1, 2 * random.nextDouble() - 1);
            const Ray ray(eye, target.subtract(eye));
            if ( !marcher.closestHit(ray, VSDK::EPSILON, &query.hit, &query.scratch, &query.workspace) ) {
                continue;
            }
            const Ray hitRay = ray.withT(query.hit.getHitDistance());
            marcher.resolveSurface(hitRay, query.hit, RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, &surface);
            const Vector3Dd normal = surface.getNormal();
            const double cosine = -normal.dotProduct(ray.getDirection());
            if ( cosine < 0.02 ) {
                continue;
            }
            const Vector3Dd direction = ray.getDirection().add(normal.multiply(2 * cosine));
            const Ray reflection(surface.getPoint().add(direction.multiply(VSDK::EPSILON)), direction);
            reflected++;
            hitAgain += marcher.closestHit(reflection, VSDK::EPSILON, &query.hit, &query.scratch, &query.workspace) ?
                1 : 0;
        }

        // Assert
        EXPECT_EQ(0, hitAgain);
        EXPECT_GT(reflected, 1000);
        if ( GetParam() != (int)RaymarchingMethod::FIXED_STEP || g != 2 ) { // Nothing ends it without a box
            EXPECT_EQ(0, query.workspace.getRaymarchingStatistics().getRaysAtStepLimit());
        }
    }
}

TEST_P(SecondaryRayMarchingTest, given_mirrors_when_marching_then_reflectionsAreThoseOfTheRaytracer)
{
    // 1. Arrange
    SimpleScene scene;
    Camera* camera = new Camera();
    SimpleBackground* background = new SimpleBackground();
    addBody(scene, new Sphere(0.6), Vector3Dd(0.8, -0.8, 0.8), 0, 0.6);
    addBody(scene, new Torus(0.8, 0.25), Vector3Dd(-0.6, 0.6, 0.3), 0, 0.3);
    addBody(scene, new PlanarHalfSpace(0, 0, 1, 0), Vector3Dd(0, 0, 0), 0, 0.5);
    camera->setPosition(Vector3Dd(-5, -5, 5));
    camera->setRotation(Matrix4x4d().eulerAnglesRotation(java::Math::toRadians(45), java::Math::toRadians(-35), 0));
    background->setColor(0.2, 0.3, 0.4);
    scene.addCamera(camera);
    scene.addBackground(background);
    scene.addLight(new PointLight(Vector3Dd(3, -3, 4), ColorRgb(0.6, 0.6, 0.6)));
    SimpleSceneSnapshot* snapshot = scene.exportToSimpleSceneSnapshot(WIDTH, HEIGHT);
    RendererConfiguration quality;
    RGBImageUncompressed expected;
    RGBImageUncompressed actual;
    RGBImageUncompressed withoutReflection;
    expected.init(WIDTH, HEIGHT);
    actual.init(WIDTH, HEIGHT);
    withoutReflection.init(WIDTH, HEIGHT);
    SimpleRaytracer raytracer;
    SimpleRaymarcher raymarcher(withMethod(GetParam()));

    // Action
    raytracer.execute(&expected, &quality, snapshot, 0, 0, DepthBufferMode::NONE, 0, 0, WIDTH, HEIGHT);
    raymarcher.execute(&actual, &quality, snapshot, 0);
    const long long reflectedRays = raymarcher.getRayStatistics().getReflectedRays();
    const long long marchedRays = raymarcher.getMarchingStatistics().getRays();
    const long long shadowRays = raymarcher.getRayStatistics().getShadowRays();
    raymarcher.setReflectionEnabled(false);
    raymarcher.execute(&withoutReflection, &quality, snapshot, 0);

    // Assert
    int different = 0;
    int reflecting = 0;
    for ( int y = 0; y < HEIGHT; y++ ) {
        for ( int x = 0; x < WIDTH; x++ ) {
            different += largestDifference(expected, actual, x, y) > 8 ? 1 : 0;
            reflecting += largestDifference(actual, withoutReflection, x, y) > 8 ? 1 : 0;
        }
    }
    EXPECT_LE(different, WIDTH * HEIGHT / 50); // The error of the points grows in the curved mirrors
    EXPECT_GT(reflecting, WIDTH * HEIGHT / 2);
    EXPECT_NEAR((double)raytracer.getRayStatistics().getReflectedRays(), (double)reflectedRays, 0.01 * reflectedRays);
    EXPECT_EQ((long long)WIDTH * HEIGHT + shadowRays + reflectedRays, marchedRays);
    EXPECT_EQ(0, raymarcher.getRayStatistics().getReflectedRays());
    delete snapshot;
}

TEST_P(SecondaryRayMarchingTest, given_hitsOfTheSameMethod_when_enteringAndLeaving_then_eachSurfaceIsHitOnce)
{
    // 1. Arrange
    const int method = GetParam();
    Geometry* geometries[3] = {new Sphere(1), new Box(1.6, 1.6, 1.6), new Torus(0.8, 0.25)};
    const Vector3Dd eye(-5, -4, 5);
    RaymarchingConfiguration configuration = withMethod(method);
    configuration.setEye(eye);
    for ( int g = 0; g < 3; g++ ) {
        SCOPED_TRACE(g);
        SimpleScene scene;
        addBody(scene, geometries[g], Vector3Dd(0, 0, 0));
        const PreparedSimpleScene prepared(scene.getSimpleBodies());
        const RaymarchingIntersector marcher(prepared, configuration);
        Query query;
        java::Random random(3);
        int rays = 0;
        int different = 0;

        // Action: straight rays that start again at each surface
        for ( int i = 0; i < 2000; i++ ) {
            const Vector3Dd target(2 * random.nextDouble() - 1, 2 * random.nextDouble() - 1, 2 * random.nextDouble() - 1);
            const Vector3Dd direction = target.subtract(eye).normalized();
            Vector3Dd expectedOrigin = eye;
            Vector3Dd origin = eye;
            bool shallow = false;
            int crossings = 0;
            int found = 0;
            while ( prepared.closestHit(Ray(expectedOrigin, direction), VSDK::EPSILON, &query.hit, &query.scratch,
                        &query.workspace) && crossings < 9 ) {
                crossings++;
                shallow = shallow || query.hit.getHitDistance() < 0.4; // No deeper than a fixed step
                expectedOrigin = expectedOrigin.add(direction.multiply(query.hit.getHitDistance() + VSDK::EPSILON));
            }
            while ( found < 9 && marcher.closestHit(Ray(origin, direction), VSDK::EPSILON, &query.hit, &query.scratch,
                        &query.workspace) ) {
                found++;
                origin = origin.add(direction.multiply(query.hit.getHitDistance() + VSDK::EPSILON));
            }
            if ( crossings > 0 && !shallow ) {
                rays++;
                different += crossings != found || origin.subtract(expectedOrigin).length() > 0.1 ? 1 : 0;
            }
        }

        // Assert
        EXPECT_EQ(0, different);
        EXPECT_GT(rays, 500);
    }
}

TEST_P(SecondaryRayMarchingTest, given_glass_when_marching_then_refractionsAreThoseOfTheRaytracer)
{
    // 1. Arrange
    SimpleScene scene;
    Camera* camera = new Camera();
    SimpleBackground* background = new SimpleBackground();
    addBody(scene, new Sphere(0.6), Vector3Dd(0.8, -0.8, 0.8), 0.7, 0.1);
    addBody(scene, new Torus(0.8, 0.25), Vector3Dd(-0.6, 0.6, 0.3), 0.6, 0.1);
    addBody(scene, new PlanarHalfSpace(0, 0, 1, 0), Vector3Dd(0, 0, 0), 0, 0);
    camera->setPosition(Vector3Dd(-5, -5, 5));
    camera->setRotation(Matrix4x4d().eulerAnglesRotation(java::Math::toRadians(45), java::Math::toRadians(-35), 0));
    background->setColor(0.2, 0.3, 0.4);
    scene.addCamera(camera);
    scene.addBackground(background);
    scene.addLight(new PointLight(Vector3Dd(3, -3, 4), ColorRgb(0.6, 0.6, 0.6)));
    SimpleSceneSnapshot* snapshot = scene.exportToSimpleSceneSnapshot(WIDTH, HEIGHT);
    RendererConfiguration quality;
    RGBImageUncompressed expected;
    RGBImageUncompressed actual;
    RGBImageUncompressed withoutRefraction;
    expected.init(WIDTH, HEIGHT);
    actual.init(WIDTH, HEIGHT);
    withoutRefraction.init(WIDTH, HEIGHT);
    SimpleRaytracer raytracer;
    SimpleRaymarcher raymarcher(withMethod(GetParam()));

    // Action
    raytracer.execute(&expected, &quality, snapshot, 0, 0, DepthBufferMode::NONE, 0, 0, WIDTH, HEIGHT);
    raymarcher.execute(&actual, &quality, snapshot, 0);
    const long long refractedRays = raymarcher.getRayStatistics().getRefractedRays();
    const long long marchedRays = raymarcher.getMarchingStatistics().getRays();
    const long long nearestHitRays = raymarcher.getRayStatistics().getRays();
    const long long shadowRays = raymarcher.getRayStatistics().getShadowRays();
    raymarcher.setRefractionEnabled(false);
    raymarcher.execute(&withoutRefraction, &quality, snapshot, 0);

    // Assert
    int different = 0;
    int refracting = 0;
    for ( int y = 0; y < HEIGHT; y++ ) {
        for ( int x = 0; x < WIDTH; x++ ) {
            different += largestDifference(expected, actual, x, y) > 8 ? 1 : 0;
            refracting += largestDifference(actual, withoutRefraction, x, y) > 8 ? 1 : 0;
        }
    }
    EXPECT_LE(different, WIDTH * HEIGHT / 50); // The error of the points grows in the curved surfaces
    EXPECT_GT(refracting, WIDTH * HEIGHT / 50);
    EXPECT_NEAR((double)raytracer.getRayStatistics().getRefractedRays(), (double)refractedRays, 0.01 * refractedRays);
    EXPECT_EQ(nearestHitRays + shadowRays, marchedRays);
    EXPECT_EQ(0, raymarcher.getRayStatistics().getRefractedRays());
    delete snapshot;
}

TEST_P(SecondaryRayMarchingTest, given_startNextToTheBoxOfASolid_when_goingInside_then_onlyTheExitIsHit)
{
    // 1. Arrange: the start has the error of the method, outside the solid and outside its bounding box
    SimpleScene scene;
    addBody(scene, new Box(1, 1, 1), Vector3Dd(0, 0, 0));
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    RaymarchingConfiguration configuration = withMethod(GetParam());
    configuration.setEye(Vector3Dd(0, -8, 0));
    configuration.setClarityProportion(1e-3);
    const RaymarchingIntersector marcher(prepared, configuration);
    const double error = GetParam() == (int)RaymarchingMethod::FIXED_STEP ? STEP :
        RaymarchingMethodUtil::stopsAtPixelSize(static_cast<RaymarchingMethod>(GetParam())) ? 8e-3 : 8e-7;
    Query query;

    for ( int i = 1; i < 10; i++ ) {
        const Vector3Dd origin(0.1, 0, -0.5 - 0.09 * i * error);
        const Vector3Dd direction = Vector3Dd(0.1 * i, 0.2, 0.5).normalized();
        const double exitT = java::Math::min((0.5 - origin.z()) / direction.z(), 0.4 / direction.x());

        // Action
        const bool found = marcher.closestHit(Ray(origin, direction), VSDK::EPSILON, &query.hit, &query.scratch,
            &query.workspace);

        // Assert
        ASSERT_TRUE(found) << i;
        EXPECT_NEAR(exitT, query.hit.getHitDistance(), 4 * error + 1e-5) << i;
    }
}

INSTANTIATE_TEST_SUITE_P(Methods, SecondaryRayMarchingTest, ::testing::Range(0, (int)RaymarchingMethodUtil::COUNT));
