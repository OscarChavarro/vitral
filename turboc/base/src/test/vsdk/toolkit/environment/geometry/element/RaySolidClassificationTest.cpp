#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingKind.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"

TEST(RaySolidClassificationTest, NonunitRayAndClippedInterior) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray;
    ray.setOriginAndDirection(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    RaySolidClassification result;

    // Action
    const RaySolidQueryStatus::Value status = sphere.classifyRay(ray, RayCrossingQuery(0,4), result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Supported, status);
    ASSERT_EQ(2u, result.getBoundaries().size());
    EXPECT_DOUBLE_EQ(1, result.getBoundaries().get(0).getT());
    EXPECT_DOUBLE_EQ(2, result.getBoundaries().get(1).getT());
    EXPECT_EQ(&sphere, result.getBoundaries().get(0).getGeometry());
    EXPECT_FALSE(result.getBoundaries().get(0).isNormalReversed());
    ASSERT_EQ(3L, result.getInsideSegments().size());
    EXPECT_EQ(FALSE, result.getInsideSegments().get(0));
    EXPECT_EQ(TRUE, result.getInsideSegments().get(1));
    EXPECT_EQ(FALSE, result.getInsideSegments().get(2));

    // Action
    const RaySolidQueryStatus::Value clippedStatus = sphere.classifyRay(ray, RayCrossingQuery(1.25,1.75), result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Supported, clippedStatus);
    EXPECT_TRUE(result.getBoundaries().isEmpty());
    ASSERT_EQ(1L, result.getInsideSegments().size());
    EXPECT_EQ(TRUE, result.getInsideSegments().get(0));
}

TEST(RaySolidClassificationTest, InteriorStartAndEndpointLimitingStates) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray;
    ray.setOriginAndDirection(Vector3Dd(0,0,0), Vector3Dd(2,0,0));
    RaySolidClassification result;

    // Action
    sphere.classifyRay(ray, RayCrossingQuery(0,2), result);

    // Assert
    ASSERT_EQ(1u, result.getBoundaries().size());
    EXPECT_DOUBLE_EQ(0.5, result.getBoundaries().get(0).getT());
    ASSERT_EQ(2L, result.getInsideSegments().size());
    EXPECT_EQ(TRUE, result.getInsideSegments().get(0));
    EXPECT_EQ(FALSE, result.getInsideSegments().get(1));

    // Action
    ray.setOrigin(Vector3Dd(-3,0,0));
    sphere.classifyRay(ray, RayCrossingQuery(1,2), result);

    // Assert
    EXPECT_EQ(2u, result.getBoundaries().size());
    ASSERT_EQ(3L, result.getInsideSegments().size());
    EXPECT_EQ(FALSE, result.getInsideSegments().get(0));
    EXPECT_EQ(TRUE, result.getInsideSegments().get(1));
    EXPECT_EQ(FALSE, result.getInsideSegments().get(2));

    // Action
    sphere.classifyRay(ray, RayCrossingQuery(2,3), result);

    // Assert
    ASSERT_EQ(1u, result.getBoundaries().size());
    EXPECT_DOUBLE_EQ(2, result.getBoundaries().get(0).getT());
    ASSERT_EQ(2L, result.getInsideSegments().size());
    EXPECT_EQ(TRUE, result.getInsideSegments().get(0));
    EXPECT_EQ(FALSE, result.getInsideSegments().get(1));
}

TEST(RaySolidClassificationTest, TangencyIsASurfaceEventButNotAnInterior) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray(Vector3Dd(-2,1,0), Vector3Dd(1,0,0));
    RayCrossingTestCollector crossings;
    RaySolidClassification result;

    // Action
    sphere.emitRayCrossings(ray, RayCrossingQuery(0,4), crossings);
    const RaySolidQueryStatus::Value status = sphere.classifyRay(ray, RayCrossingQuery(0,4), result);

    // Assert
    ASSERT_EQ(1u, crossings.roots.size());
    EXPECT_EQ(RayCrossingKind::Tangent, crossings.kinds.get(0));
    EXPECT_EQ(RaySolidQueryStatus::Supported, status);
    EXPECT_TRUE(result.getBoundaries().isEmpty());
    ASSERT_EQ(1L, result.getInsideSegments().size());
    EXPECT_EQ(FALSE, result.getInsideSegments().get(0));
}

TEST(RaySolidClassificationTest, MissAndUnboundedInterval) {
    // 1. Arrange
    Sphere sphere(1);
    RaySolidClassification result;
    Ray ray(Vector3Dd(-3,2,0), Vector3Dd(1,0,0));

    // Action
    sphere.classifyRay(ray, RayCrossingQuery(0,4), result);

    // Assert
    EXPECT_TRUE(result.getBoundaries().isEmpty());
    ASSERT_EQ(1L, result.getInsideSegments().size());
    EXPECT_EQ(FALSE, result.getInsideSegments().get(0));

    // Action
    ray.setOrigin(Vector3Dd(-3,0,0));
    const double inf = Double::POSITIVE_INFINITY;
    sphere.classifyRay(ray, RayCrossingQuery(-inf,inf), result);

    // Assert
    ASSERT_EQ(2u, result.getBoundaries().size());
    EXPECT_DOUBLE_EQ(2, result.getBoundaries().get(0).getT());
    EXPECT_DOUBLE_EQ(4, result.getBoundaries().get(1).getT());
    ASSERT_EQ(3L, result.getInsideSegments().size());
    EXPECT_EQ(FALSE, result.getInsideSegments().get(0));
    EXPECT_EQ(TRUE, result.getInsideSegments().get(1));
    EXPECT_EQ(FALSE, result.getInsideSegments().get(2));
}

TEST(RaySolidClassificationTest, InvalidUnsupportedAndIndeterminateClearReusedResult) {
    // 1. Arrange
    Sphere sphere(1);
    Torus unsupported(2,1);
    Ray ray(Vector3Dd(-3,0,0), Vector3Dd(1,0,0));
    RaySolidClassification result;
    const RayCrossingQuery invalidQueries[] = {RayCrossingQuery(4,0), RayCrossingQuery(1,1),
            RayCrossingQuery(0,4,0.001), RayCrossingQuery(0,4,0,0.001),
            RayCrossingQuery(Double::NaN,4)};
    int q;
    sphere.classifyRay(ray, RayCrossingQuery(0,4), result);

    // Action
    const RaySolidQueryStatus::Value unsupportedStatus = unsupported.classifyRay(ray, RayCrossingQuery(0,4), result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Unsupported, unsupportedStatus);
    EXPECT_TRUE(result.getBoundaries().isEmpty());
    EXPECT_TRUE(result.getInsideSegments().isEmpty());
    for (q = 0; q < 5; q++) {
        const RayCrossingQuery& query = invalidQueries[q];
        sphere.classifyRay(ray, RayCrossingQuery(0,4), result);

        // Action
        const RaySolidQueryStatus::Value invalidStatus = sphere.classifyRay(ray, query, result);

        // Assert
        EXPECT_EQ(RaySolidQueryStatus::InvalidInput, invalidStatus);
        EXPECT_TRUE(result.getBoundaries().isEmpty());
        EXPECT_TRUE(result.getInsideSegments().isEmpty());
    }

    // Action
    ray.setDirection(Vector3Dd(0,0,0));
    const RaySolidQueryStatus::Value withoutDirection = sphere.classifyRay(ray, RayCrossingQuery(0,4), result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::InvalidInput, withoutDirection);

    // Action
    ray.setDirection(Vector3Dd(1e300,0,0));
    const RaySolidQueryStatus::Value overflowed = sphere.classifyRay(ray, RayCrossingQuery(0,4), result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, overflowed);
    EXPECT_TRUE(result.getInsideSegments().isEmpty());
}

TEST(RaySolidClassificationTest, UnrepresentableRadiusIsNotReportedAsEmpty) {
    // 1. Arrange
    Sphere tiny(1e-300);
    Ray ray(Vector3Dd(0,0,0), Vector3Dd(1,0,0));
    RaySolidClassification result;

    // Action
    const RaySolidQueryStatus::Value status = tiny.classifyRay(ray, RayCrossingQuery(-1e-301,1e-301), result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, status);
    EXPECT_TRUE(result.getBoundaries().isEmpty());
    EXPECT_TRUE(result.getInsideSegments().isEmpty());
}

TEST(RaySolidClassificationTest, NativeListsRetainCapacityAndCopiesAreIndependent) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray(Vector3Dd(-3,0,0), Vector3Dd(1,0,0));
    RaySolidClassification result;
    sphere.classifyRay(ray, RayCrossingQuery(0,5), result);
    ASSERT_EQ(2L, result.getBoundaries().size());
    RaySolidBoundary* boundaryStorage = ArrayListStorage<RaySolidBoundary>::data(result.getBoundaries());
    BOOLEAN* segmentStorage = ArrayListStorage<BOOLEAN>::data(result.getInsideSegments());

    // Action
    RaySolidClassification copied(result);
    RaySolidClassification assigned;
    assigned = result;
    sphere.classifyRay(ray, RayCrossingQuery(2.5,3.5), result);

    // Assert
    EXPECT_TRUE(result.getBoundaries().isEmpty());
    EXPECT_EQ(segmentStorage, ArrayListStorage<BOOLEAN>::data(result.getInsideSegments()));
    ASSERT_EQ(2L, copied.getBoundaries().size());
    ASSERT_EQ(2L, assigned.getBoundaries().size());

    // Action
    copied.getBoundaries().get(0).setT(99);

    // Assert
    EXPECT_DOUBLE_EQ(2, assigned.getBoundaries().get(0).getT());
    EXPECT_EQ(3L, copied.getInsideSegments().size());
    EXPECT_EQ(1L, result.getInsideSegments().size());
    EXPECT_TRUE(result.getInsideSegments().get(0));

    // Action
    // The emptied list kept its storage: refilling it does not reallocate
    sphere.classifyRay(ray, RayCrossingQuery(0,5), result);

    // Assert
    ASSERT_EQ(2L, result.getBoundaries().size());
    EXPECT_EQ(boundaryStorage, ArrayListStorage<RaySolidBoundary>::data(result.getBoundaries()));
}

TEST(RaySolidClassificationTest, JavaDoubleClassifiesSpecialValues) {
    // Action
    const BOOLEAN nanIsNaN = Double::isNaN(Double::NaN);
    const BOOLEAN nanIsFinite = Double::isFinite(Double::NaN);
    const BOOLEAN positiveInfinityIsFinite = Double::isFinite(Double::POSITIVE_INFINITY);
    const BOOLEAN negativeInfinityIsFinite = Double::isFinite(Double::NEGATIVE_INFINITY);
    const BOOLEAN maximumIsFinite = Double::isFinite(Double::MAX_VALUE);
    const BOOLEAN minimumIsFinite = Double::isFinite(Double::MIN_VALUE);
    const BOOLEAN zeroIsNaN = Double::isNaN(0);

    // Assert
    EXPECT_TRUE(nanIsNaN);
    EXPECT_FALSE(nanIsFinite);
    EXPECT_FALSE(positiveInfinityIsFinite);
    EXPECT_FALSE(negativeInfinityIsFinite);
    EXPECT_TRUE(maximumIsFinite);
    EXPECT_TRUE(minimumIsFinite);
    EXPECT_FALSE(zeroIsNaN);
}

VITRAL_TEST_MAIN()
