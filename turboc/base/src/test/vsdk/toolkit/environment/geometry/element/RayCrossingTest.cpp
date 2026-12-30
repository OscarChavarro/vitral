#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingKind.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"

TEST(RayCrossingTest, SpherePreservesAffineParameterAndOrdersRoots) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray;
    ray.setOriginAndDirection(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    RayCrossingTestCollector hits;

    // Action
    const RayCrossingSupport::Value support = sphere.emitRayCrossings(ray, RayCrossingQuery(0,10), hits);

    // Assert
    EXPECT_EQ(RayCrossingSupport::Supported, support);
    ASSERT_EQ(2u, hits.roots.size());
    EXPECT_DOUBLE_EQ(1, hits.roots.get(0));
    EXPECT_DOUBLE_EQ(2, hits.roots.get(1));
    EXPECT_EQ(&sphere, hits.geometries.get(0));
    EXPECT_EQ(RayCrossingKind::Entering, hits.kinds.get(0));
    EXPECT_EQ(RayCrossingKind::Leaving, hits.kinds.get(1));
}

TEST(RayCrossingTest, InteriorTangentAndClippedIntervals) {
    // 1. Arrange
    Sphere sphere(1);
    RayCrossingTestCollector inside, tangent, clipped, zero;
    Ray invalid;
    invalid.setDirection(Vector3Dd(0,0,0));

    // Action
    sphere.emitRayCrossings(Ray(Vector3Dd(0,0,0),Vector3Dd(1,0,0)),
        RayCrossingQuery(0,10), inside);
    sphere.emitRayCrossings(Ray(Vector3Dd(-2,1,0),Vector3Dd(1,0,0)),
        RayCrossingQuery(0,10), tangent);
    sphere.emitRayCrossings(Ray(Vector3Dd(-3,0,0),Vector3Dd(1,0,0)),
        RayCrossingQuery(2.5,3.5), clipped);
    sphere.emitRayCrossings(invalid, RayCrossingQuery(0,10), zero);

    // Assert
    ASSERT_EQ(1u, inside.roots.size());
    EXPECT_DOUBLE_EQ(1, inside.roots.get(0));
    ASSERT_EQ(1u, tangent.roots.size());
    EXPECT_DOUBLE_EQ(2, tangent.roots.get(0));
    EXPECT_EQ(RayCrossingKind::Tangent, tangent.kinds.get(0));
    EXPECT_TRUE(clipped.roots.isEmpty());
    EXPECT_TRUE(zero.roots.isEmpty());
}

TEST(RayCrossingTest, UnsupportedIsDifferentFromMiss) {
    // 1. Arrange
    Torus unsupported(2,1);
    Sphere sphere(1);
    Ray ray(Vector3Dd(3,0,0), Vector3Dd(1,0,0));
    RayCrossingTestCollector hits;

    // Action
    const RayCrossingSupport::Value torusSupport = unsupported.emitRayCrossings(ray, RayCrossingQuery(0,10), hits);
    const RayCrossingSupport::Value sphereSupport = sphere.emitRayCrossings(ray, RayCrossingQuery(0,10), hits);

    // Assert
    EXPECT_EQ(RayCrossingSupport::Unsupported, torusSupport);
    EXPECT_EQ(RayCrossingSupport::Supported, sphereSupport);
    EXPECT_TRUE(hits.roots.isEmpty());
}

VITRAL_TEST_MAIN()
