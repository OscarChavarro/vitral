#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <math.h>

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingKind.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobComponent.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"

TEST(BlobSolidTest, SingleComponentIsTheThresholdSphere) {
    // 1. Arrange
    // (1 - d^2/4)^2 > 0.5 inside d^2 < 4 (1 - sqrt(0.5)).
    const double radius = sqrt(4.0*(1.0 - sqrt(0.5)));
    for (int sturm = 0; sturm < 2; ++sturm) {
        BlobSolid blob(0.5, sturm != 0);
        blob.addComponent(BlobComponent(Vector3Dd(0, 0, 0), 2.0, 1.0));
        const Ray ray = Ray::fromAffine(Vector3Dd(-5, 0, 0), Vector3Dd(1, 0, 0));
        RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);
        RaySolidClassification classification;

        // Action
        const RaySolidQueryStatus::Value status = blob.classifyRay(ray, RayCrossingQuery(0, 20), classification);
        const BOOLEAN hitFound = blob.doIntersectionFirstHit(ray, &hit);
        const GeometryContainment::Value center = blob.classifyPointCertified(Vector3Dd(0, 0, 0), 0.1);
        const GeometryContainment::Value outside = blob.classifyPointCertified(Vector3Dd(3, 0, 0), 0.5);
        const GeometryContainment::Value surface = blob.classifyPointCertified(Vector3Dd(0, radius, 0), 0.01);

        // Assert
        ASSERT_EQ(status, RaySolidQueryStatus::Supported);
        ASSERT_EQ(classification.getBoundaries().size(), 2);
        EXPECT_NEAR(classification.getBoundaries().get(0).getT(), 5 - radius, 1e-9);
        EXPECT_NEAR(classification.getBoundaries().get(1).getT(), 5 + radius, 1e-9);
        EXPECT_FALSE(classification.getInsideSegments().get(0));
        EXPECT_TRUE(classification.getInsideSegments().get(1));
        ASSERT_TRUE(hitFound);
        EXPECT_NEAR(hit.getNormal().x(), -1, 1e-12);
        EXPECT_EQ(center, GeometryContainment::Inside);
        EXPECT_EQ(outside, GeometryContainment::Outside);
        EXPECT_EQ(surface, GeometryContainment::Boundary);
    }
}

TEST(BlobSolidTest, OverlappingComponentsMergeAndBoundsFollowStrengthSigns) {
    // 1. Arrange
    BlobSolid blob(0.6, FALSE);
    blob.addComponent(BlobComponent(Vector3Dd(-0.8, 0, 0), 1.5, 1.0));
    blob.addComponent(BlobComponent(Vector3Dd(0.8, 0, 0), 1.5, 1.0));
    BlobSolid everywhere(-0.1, FALSE);
    everywhere.addComponent(BlobComponent(Vector3Dd(0, 0, 0), 1.0, 1.0));
    RayCrossingTestCollector crossings;

    // Action
    const RayCrossingSupport::Value support = blob.emitRayCrossings(Ray::fromAffine(Vector3Dd(-5, 0, 0), Vector3Dd(1, 0, 0)),
        RayCrossingQuery(0, Double::POSITIVE_INFINITY), crossings);
    const GeometryContainment::Value middle = blob.classifyPoint(Vector3Dd(0, 0, 0), 0);

    // Assert
    ASSERT_EQ(support, RayCrossingSupport::Supported);
    ASSERT_EQ(crossings.roots.size(), 2);
    EXPECT_EQ(crossings.kinds.get(0), RayCrossingKind::Entering);
    EXPECT_EQ(crossings.kinds.get(1), RayCrossingKind::Leaving);
    EXPECT_EQ(middle, GeometryContainment::Inside);

    // Action
    GeometryBounds bounds;
    blob.getBounds(bounds);

    // Assert
    ASSERT_EQ(bounds.getKind(), GeometryBounds::Kind::Finite);
    EXPECT_LE(bounds.getMinimum().x(), -2.3);
    EXPECT_GE(bounds.getMaximum().x(), 2.3);
    EXPECT_LE(bounds.getMaximum().x(), 2.3 + 1e-12);

    // Action
    blob.addComponent(BlobComponent(Vector3Dd(10, 0, 0), 1.0, -1.0));
    blob.getBounds(bounds);

    // Assert
    EXPECT_LE(bounds.getMaximum().x(), 2.3 + 1e-12);

    // Action
    everywhere.getBounds(bounds);
    const BOOLEAN degenerate = BlobComponent(Vector3Dd(0, 0, 0), 1e-6, 1.0).isDegenerate();

    // Assert
    EXPECT_EQ(bounds.getKind(), GeometryBounds::Kind::Unbounded);
    EXPECT_TRUE(degenerate);
}

VITRAL_TEST_MAIN()
