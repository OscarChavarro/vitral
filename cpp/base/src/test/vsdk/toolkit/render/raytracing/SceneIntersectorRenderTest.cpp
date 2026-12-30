#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/PreparedSceneIntersector.h"
#include "vsdk/toolkit/environment/scene/SceneIntersectorFactory.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"

static const int WIDTH = 64;
static const int HEIGHT = 48;

/** Queries that a render asked to its intersectors */
struct IntersectorQueries {
    long long closestHits;
    long long surfaces;
    long long transmittances;
    int created;
    int deleted;
    IntersectorQueries() : closestHits(0), surfaces(0), transmittances(0), created(0), deleted(0) {}
};

/** The intersections of the bodies, counted; or none at all */
class CountingIntersector : public SceneIntersector {
  private:
    PreparedSceneIntersector bodies;
    IntersectorQueries& queries;
    bool empty;

  public:
    CountingIntersector(const PreparedSimpleScene& scene, IntersectorQueries& queries, bool empty)
        : bodies(scene), queries(queries), empty(empty) {}
    ~CountingIntersector() override { queries.deleted++; }

    bool closestHit(const Ray& ray, double minimumDistance, RayHit* outHit, RayHit* candidateHit,
        RayQueryWorkspace* workspace) const override
    {
        queries.closestHits++;
        return !empty && bodies.closestHit(ray, minimumDistance, outHit, candidateHit, workspace);
    }

    void resolveSurface(const Ray& hitRay, const RayHit& firstHit, int detailMask, RayHit* outHit) const override
    {
        queries.surfaces++;
        bodies.resolveSurface(hitRay, firstHit, detailMask, outHit);
    }

    double transmittance(const Ray& ray, double minimumDistance, double maximumDistance, RayHit* candidateHit,
        RayQueryWorkspace* workspace, bool recordStatistics) const override
    {
        queries.transmittances++;
        return bodies.transmittance(ray, minimumDistance, maximumDistance, candidateHit, workspace, recordStatistics);
    }
};

class CountingIntersectorFactory : public SceneIntersectorFactory {
  private:
    IntersectorQueries& queries;
    bool empty;

  public:
    CountingIntersectorFactory(IntersectorQueries& queries, bool empty) : queries(queries), empty(empty) {}

    SceneIntersector* create(const PreparedSimpleScene& scene) const override
    {
        queries.created++;
        return new CountingIntersector(scene, queries, empty);
    }
};

static void addSphere(SimpleScene* scene, const Vector3Dd& position, const SimpleMaterial& material)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(new Sphere(1.0));
    body->setPosition(position);
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(new SimpleMaterial(material));
    scene->addBody(body);
}

/** A mirror and a glass sphere, one light */
static SimpleSceneSnapshot* createSnapshot(SimpleScene* scene)
{
    Camera* camera = new Camera();
    SimpleBackground* background = new SimpleBackground();
    SimpleMaterial material;
    const SimpleMaterial matte = material.withDiffuse(ColorRgb(0.6, 0.4, 0.3));

    camera->setPosition(Vector3Dd(-5, -5, 5));
    camera->setRotation(Matrix4x4d().eulerAnglesRotation(
        java::Math::toRadians(45), java::Math::toRadians(-35), 0));
    background->setColor(0.2, 0.3, 0.4);
    scene->addCamera(camera);
    scene->addBackground(background);
    addSphere(scene, Vector3Dd(0, 0, 0), matte.withReflectionCoefficient(0.5));
    addSphere(scene, Vector3Dd(1.5, -1.5, 0), matte.withRefractionCoefficient(0.5).withIndexOfRefraction(1.5));
    scene->addLight(new PointLight(Vector3Dd(3, -3, 4), ColorRgb(1, 1, 1)));
    return scene->exportToSimpleSceneSnapshot(WIDTH, HEIGHT);
}

static int countDifferentPixels(RGBImageUncompressed& a, RGBImageUncompressed& b)
{
    int different = 0;
    RGBPixel p;
    RGBPixel q;
    for ( int y = 0; y < HEIGHT; y++ ) {
        for ( int x = 0; x < WIDTH; x++ ) {
            a.getPixelRgb(x, y, &p);
            b.getPixelRgb(x, y, &q);
            if ( p.getR() != q.getR() || p.getG() != q.getG() || p.getB() != q.getB() ) {
                different++;
            }
        }
    }
    return different;
}

TEST(SceneIntersectorRenderTest, given_factory_when_rendering_then_everyRayAsksItsIntersector) {
    // 1. Arrange
    SimpleScene scene;
    SimpleSceneSnapshot* snapshot = createSnapshot(&scene);
    RendererConfiguration quality;
    RGBImageUncompressed expected;
    RGBImageUncompressed actual;
    expected.init(WIDTH, HEIGHT);
    actual.init(WIDTH, HEIGHT);
    IntersectorQueries queries;
    CountingIntersectorFactory factory(queries, false);
    SimpleRaytracer defaultRaytracer;
    SimpleRaytracer raytracer(&factory);

    // Action
    defaultRaytracer.execute(&expected, &quality, snapshot, 0);
    raytracer.execute(&actual, &quality, snapshot, 0);

    // Assert
    const RenderRayStatistics& rays = raytracer.getRayStatistics();
    EXPECT_EQ(0, countDifferentPixels(expected, actual));
    EXPECT_EQ(rays.getRays(), queries.closestHits);
    EXPECT_EQ(rays.getShadowRays(), queries.transmittances);
    EXPECT_GT(queries.transmittances, 0);
    EXPECT_GT(queries.surfaces, 0);
    EXPECT_LT(queries.surfaces, queries.closestHits);
    EXPECT_EQ(1, queries.created);
    EXPECT_EQ(1, queries.deleted);
    delete snapshot;
}

TEST(SceneIntersectorRenderTest, given_intersectorWithoutHits_when_rendering_then_onlyTheBackgroundIsSeen) {
    // 1. Arrange
    SimpleScene scene;
    SimpleSceneSnapshot* snapshot = createSnapshot(&scene);
    RendererConfiguration quality;
    RGBImageUncompressed image;
    image.init(WIDTH, HEIGHT);
    IntersectorQueries queries;
    CountingIntersectorFactory factory(queries, true);
    SimpleRaytracer raytracer(&factory);
    int others = 0;
    RGBPixel pixel;

    // Action
    raytracer.execute(&image, &quality, snapshot, 0);

    // Assert
    for ( int y = 0; y < HEIGHT; y++ ) {
        for ( int x = 0; x < WIDTH; x++ ) {
            image.getPixelRgb(x, y, &pixel);
            if ( pixel.getR() != (char)51 || pixel.getG() != (char)76 || pixel.getB() != (char)102 ) {
                others++;
            }
        }
    }
    EXPECT_EQ(0, others);
    EXPECT_EQ((long long)WIDTH * HEIGHT, queries.closestHits);
    EXPECT_EQ(0, queries.surfaces);
    delete snapshot;
}

TEST(SceneIntersectorRenderTest, given_disabledEffect_when_rendering_then_itsRaysAreNotTraced) {
    // 1. Arrange
    SimpleScene scene;
    SimpleSceneSnapshot* snapshot = createSnapshot(&scene);
    RendererConfiguration quality;
    RGBImageUncompressed image;
    image.init(WIDTH, HEIGHT);
    SimpleRaytracer all;
    SimpleRaytracer noShadows;
    SimpleRaytracer noReflection;
    SimpleRaytracer noRefraction;
    SimpleRaytracer primaryOnly;
    noShadows.setShadowsEnabled(false);
    noReflection.setReflectionEnabled(false);
    noRefraction.setRefractionEnabled(false);
    primaryOnly.setShadowsEnabled(false);
    primaryOnly.setReflectionEnabled(false);
    primaryOnly.setRefractionEnabled(false);

    // Action
    all.execute(&image, &quality, snapshot, 0);
    noShadows.execute(&image, &quality, snapshot, 0);
    noReflection.execute(&image, &quality, snapshot, 0);
    noRefraction.execute(&image, &quality, snapshot, 0);
    primaryOnly.execute(&image, &quality, snapshot, 0);

    // Assert
    EXPECT_TRUE(all.areShadowsEnabled() && all.isReflectionEnabled() && all.isRefractionEnabled());
    EXPECT_GT(all.getRayStatistics().getShadowRays(), 0);
    EXPECT_GT(all.getRayStatistics().getReflectedRays(), 0);
    EXPECT_GT(all.getRayStatistics().getRefractedRays(), 0);
    EXPECT_EQ(0, noShadows.getRayStatistics().getShadowRays());
    EXPECT_EQ(all.getRayStatistics().getRays(), noShadows.getRayStatistics().getRays());
    EXPECT_GT(noReflection.getRayStatistics().getRefractedRays(), 0);
    EXPECT_LT(noReflection.getRayStatistics().getReflectedRays(), all.getRayStatistics().getReflectedRays());
    EXPECT_EQ(0, noRefraction.getRayStatistics().getRefractedRays());
    EXPECT_GT(noRefraction.getRayStatistics().getReflectedRays(), 0);
    EXPECT_EQ((long long)WIDTH * HEIGHT, primaryOnly.getRayStatistics().getRays());
    EXPECT_EQ(0, primaryOnly.getRayStatistics().getShadowRays());
    delete snapshot;
}
