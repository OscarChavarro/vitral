#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"

static SimpleBody* createBody(Geometry* geometry, const Vector3Dd& position)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(geometry);
    body->setPosition(position);
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(new SimpleMaterial());
    return body;
}

/** A grid of spheres and boxes, two of them at the same place */
static void fillScene(SimpleScene& scene)
{
    for ( int x = 0; x < 6; x++ ) {
        for ( int y = 0; y < 6; y++ ) {
            const Vector3Dd position(3.0 * x, 3.0 * y, (x * 7 + y * 5) % 4);
            if ( (x + y) % 2 == 0 ) scene.addBody(createBody(new Sphere(1.0), position));
            else scene.addBody(createBody(new Box(1.5, 1.5, 1.5), position));
        }
    }
    scene.addBody(createBody(new Sphere(1.0), Vector3Dd(0, 0, 0)));
}

TEST(PreparedSimpleSceneTest, given_everyIndexMethod_when_queryingRays_then_hitsAreTheSame) {
    // 1. Arrange
    SimpleScene scene;
    fillScene(scene);
    const PreparedSimpleScene linear(scene.getSimpleBodies());
    const PreparedSimpleScene tree(scene.getSimpleBodies(), SceneIndexMethod::WALD2007_BINNED_SAH);
    const PreparedSimpleScene grid(scene.getSimpleBodies(), SceneIndexMethod::VOXEL_GRID);
    RayQueryWorkspace workspace;
    RayHit candidate(RayHit::DETAIL_NONE, FALSE);
    int hits = 0;

    for ( int i = 0; i < 40; i++ ) {
        for ( int j = 0; j < 40; j++ ) {
            const Ray ray(Vector3Dd(7, 8, 20), Vector3Dd(-9 + 0.45 * i, -9 + 0.45 * j, -19));
            RayHit a(RayHit::DETAIL_NONE, FALSE);
            RayHit b(RayHit::DETAIL_NONE, FALSE);
            RayHit c(RayHit::DETAIL_NONE, FALSE);

            // Action
            const BOOLEAN foundA = linear.closestHit(ray, VSDK::EPSILON, &a, &candidate, &workspace);
            const BOOLEAN foundB = tree.closestHit(ray, VSDK::EPSILON, &b, &candidate, &workspace);
            const BOOLEAN foundC = grid.closestHit(ray, VSDK::EPSILON, &c, &candidate, &workspace);

            // Assert
            ASSERT_EQ(foundA, foundB);
            ASSERT_EQ(foundA, foundC);
            if ( foundA ) {
                hits++;
                EXPECT_EQ(a.getInstanceIndex(), b.getInstanceIndex());
                EXPECT_EQ(a.getHitDistance(), b.getHitDistance());
                EXPECT_EQ(a.getInstanceIndex(), c.getInstanceIndex());
                EXPECT_EQ(a.getHitDistance(), c.getHitDistance());
            }
            EXPECT_EQ(linear.transmittance(ray, VSDK::EPSILON, 21.0, &candidate, &workspace, FALSE),
                tree.transmittance(ray, VSDK::EPSILON, 21.0, &candidate, &workspace, FALSE));
        }
    }
    EXPECT_GT(hits, 400);
}

TEST(PreparedSimpleSceneTest, given_placedBody_when_resolvingItsHit_then_itHasObjectPointSideAndMaterial) {
    // 1. Arrange
    SimpleScene scene;
    scene.addBody(createBody(new Sphere(1.0), Vector3Dd(50, 0, 0)));
    scene.addBody(createBody(new Sphere(2.0), Vector3Dd(0, 0, 10)));
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    RayQueryWorkspace workspace;
    RayHit candidate(RayHit::DETAIL_NONE, FALSE);
    RayHit first(RayHit::DETAIL_NONE, FALSE);
    RayHit surface;
    const Ray ray(Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1));

    // Action
    const BOOLEAN found = prepared.closestHit(ray, VSDK::EPSILON, &first, &candidate, &workspace);
    ASSERT_TRUE(found);
    prepared.resolveSurface(ray.withT(first.getHitDistance()), first,
        RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, &surface);

    // Assert
    EXPECT_EQ(1, surface.getInstanceIndex());
    EXPECT_NEAR(8, surface.getPoint().z(), 1e-12);
    EXPECT_NEAR(-2, surface.getObjectPoint().z(), 1e-12);
    EXPECT_TRUE(surface.isFrontFacing());
    EXPECT_EQ(scene.getSimpleBodies().get(1)->getMaterial(),
        prepared.getAppearance(surface.getMaterialIndex()).getMaterial());
}

TEST(PreparedSimpleSceneTest, given_modifiedBody_when_askingIfUpToDate_then_itIsNot) {
    // 1. Arrange
    SimpleScene scene;
    fillScene(scene);
    const PreparedSimpleScene prepared(scene.getSimpleBodies());

    // Action
    const BOOLEAN before = prepared.isUpToDate(scene.getSimpleBodies());
    scene.getSimpleBodies().get(3)->setPosition(Vector3Dd(1, 2, 3));
    const BOOLEAN after = prepared.isUpToDate(scene.getSimpleBodies());

    // Assert
    EXPECT_TRUE(before);
    EXPECT_FALSE(after);
}

VITRAL_TEST_MAIN()
