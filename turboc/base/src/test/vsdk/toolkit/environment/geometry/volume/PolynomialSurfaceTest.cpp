#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <math.h>

#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingKind.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/ImplicitSolidTestFactory.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"

TEST(PolynomialSurfaceTest, TermIndicesFollowPovRayOrderAndRoundTrip) {
    // Action
    const int first = PolynomialSurface::getTermIndex(4, 4, 0, 0);
    const int middle = PolynomialSurface::getTermIndex(4, 1, 3, 0);
    const int last = PolynomialSurface::getTermIndex(4, 0, 0, 0);
    const int tooLargeSum = PolynomialSurface::getTermIndex(2, 1, 1, 1);
    const int negativePower = PolynomialSurface::getTermIndex(3, -1, 0, 0);

    // Assert
    EXPECT_EQ(first, 0);
    EXPECT_EQ(middle, 10);
    EXPECT_EQ(last, 34);
    EXPECT_EQ(tooLargeSum, -1);
    EXPECT_EQ(negativePower, -1);
    for (int order = PolynomialSurface::MINIMUM_ORDER; order <= PolynomialSurface::MAXIMUM_ORDER; ++order) {
        for (int i = 0; i < PolynomialSurface::getTermCount(order); ++i) {
            // Action
            int x, y, z, w;
            PolynomialSurface::getTermPowers(order, i, x, y, z, w);
            const int index = PolynomialSurface::getTermIndex(order, x, y, z);

            // Assert
            EXPECT_EQ(x + y + z + w, order);
            EXPECT_EQ(index, i);
        }
    }

    // Action / Assert
    EXPECT_THROW(PolynomialSurface(1, FALSE), IllegalArgumentException);
    EXPECT_THROW(PolynomialSurface(8, FALSE), IllegalArgumentException);
}

TEST(PolynomialSurfaceTest, RayPolynomialsReproduceTheFieldAlongTheRay) {
    // 1. Arrange
    PolynomialSurface quartic(4, FALSE);
    for (int i = 0; i < 35; ++i) quartic.getCoefficients()[i] = 0.25*((i*7)%11) - 1.0;
    const Vector3Dd origin(0.3, -0.7, 1.1), direction(0.48, 0.6, 0.64);
    double special[5], general[5];

    // Action
    quartic.getQuarticRayPolynomial(origin, direction, special);
    quartic.getRayPolynomial(origin, direction, general, 0.0);

    // Assert
    for (double t = -2; t <= 2; t += 0.5) {
        const double expected = quartic.evaluate(origin.add(direction.multiply(t)));
        EXPECT_NEAR(ImplicitSolidTestFactory::evaluateUnivariate(special, 4, t), expected, 1e-9*(1 + fabs(expected)));
        EXPECT_NEAR(ImplicitSolidTestFactory::evaluateUnivariate(general, 4, t), expected, 1e-9*(1 + fabs(expected)));
    }
}

TEST(PolynomialSurfaceTest, TorusCrossingsClassificationAndDetail) {
    // 1. Arrange
    for (int sturm = 0; sturm < 2; ++sturm) { int i;
        const PolynomialSurface solid = ImplicitSolidTestFactory::createTorus(sturm != 0);
        const Ray ray = Ray::fromAffine(Vector3Dd(-5, 0, 0), Vector3Dd(2, 0, 0));
        const RayCrossingQuery query(0, Double::POSITIVE_INFINITY);
        RayCrossingTestCollector crossings;
        RaySolidClassification classification;
        RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, FALSE);
        RayBoundary boundary;

        // Action
        const RayCrossingSupport::Value support = solid.emitRayCrossings(ray, query, crossings);
        const RaySolidQueryStatus::Value classified = solid.classifyRay(ray, query, classification);
        const RayFirstHitStatus::Value firstHit = solid.queryFirstHit(ray, query, &hit, &boundary);
        const RayFirstHitStatus::Value besideTheTube = solid.queryFirstHit(Ray(Vector3Dd(0, 0, 5), Vector3Dd(0, 0, -1)), query, NULL);

        // Assert
        ASSERT_EQ(support, RayCrossingSupport::Supported);
        ASSERT_EQ(crossings.roots.size(), 4);
        const double expected[4] = {1.25, 1.75, 3.25, 3.75};
        for (i = 0; i < 4; ++i) {
            EXPECT_NEAR(crossings.roots.get(i), expected[i], 1e-9);
            EXPECT_EQ(crossings.kinds.get(i), i % 2 == 0 ? RayCrossingKind::Entering : RayCrossingKind::Leaving);
        }
        ASSERT_EQ(classified, RaySolidQueryStatus::Supported);
        ASSERT_EQ(classification.getBoundaries().size(), 4);
        ASSERT_EQ(classification.getInsideSegments().size(), 5);
        for (i = 0; i < 5; ++i) EXPECT_EQ(classification.getInsideSegments().get(i), i % 2 == 1);

        ASSERT_EQ(firstHit, RayFirstHitStatus::Hit);
        EXPECT_NEAR(boundary.getT(), 1.25, 1e-9);
        EXPECT_NEAR(hit.getPoint().x(), -2.5, 1e-9);
        EXPECT_NEAR(hit.getNormal().x(), -1, 1e-9);
        EXPECT_EQ(besideTheTube, RayFirstHitStatus::Miss);
    }
}

TEST(PolynomialSurfaceTest, CertifiedContainmentAndUnboundedBounds) {
    // 1. Arrange
    const PolynomialSurface solid = ImplicitSolidTestFactory::createTorus(FALSE);

    // Action
    const GeometryContainment::Value insideBall = solid.classifyPointCertified(Vector3Dd(2, 0, 0), 0.1);
    const GeometryContainment::Value outsideBall = solid.classifyPointCertified(Vector3Dd(0, 0, 0), 0.1);
    const GeometryContainment::Value boundaryBall = solid.classifyPointCertified(Vector3Dd(2.5, 0, 0), 0.01);
    const GeometryContainment::Value insidePoint = solid.classifyPoint(Vector3Dd(0, 2, 0.2), 0);
    const GeometryContainment::Value outsideBox = solid.classifyBoxCertified(Vector3Dd(0, 0, 3), Vector3Dd(0.5, 0.5, 0.5));

    // Assert
    EXPECT_EQ(insideBall, GeometryContainment::Inside);
    EXPECT_EQ(outsideBall, GeometryContainment::Outside);
    EXPECT_EQ(boundaryBall, GeometryContainment::Boundary);
    EXPECT_EQ(insidePoint, GeometryContainment::Inside);
    EXPECT_EQ(outsideBox, GeometryContainment::Outside);

    // Action
    GeometryBounds bounds;
    solid.getBounds(bounds);

    // Assert
    EXPECT_EQ(bounds.getKind(), GeometryBounds::Kind::Unbounded);
}

TEST(PolynomialSurfaceTest, SexticUsesTheGeneralExpansion) {
    // 1. Arrange
    // |p|^6 - 1: the unit sphere written as an order 6 polynomial.
    PolynomialSurface solid(6, FALSE);
    double* a = solid.getCoefficients();
    a[PolynomialSurface::getTermIndex(6, 6, 0, 0)] = 1;
    a[PolynomialSurface::getTermIndex(6, 0, 6, 0)] = 1;
    a[PolynomialSurface::getTermIndex(6, 0, 0, 6)] = 1;
    a[PolynomialSurface::getTermIndex(6, 4, 2, 0)] = 3;
    a[PolynomialSurface::getTermIndex(6, 4, 0, 2)] = 3;
    a[PolynomialSurface::getTermIndex(6, 2, 4, 0)] = 3;
    a[PolynomialSurface::getTermIndex(6, 0, 4, 2)] = 3;
    a[PolynomialSurface::getTermIndex(6, 2, 0, 4)] = 3;
    a[PolynomialSurface::getTermIndex(6, 0, 2, 4)] = 3;
    a[PolynomialSurface::getTermIndex(6, 2, 2, 2)] = 6;
    a[PolynomialSurface::getTermIndex(6, 0, 0, 0)] = -1;
    RaySolidClassification classification;

    // Action
    const RaySolidQueryStatus::Value classified = solid.classifyRay(Ray(Vector3Dd(-3, 0.6, 0), Vector3Dd(1, 0, 0)),
        RayCrossingQuery(0, 10), classification);

    // Assert
    ASSERT_EQ(classified, RaySolidQueryStatus::Supported);
    ASSERT_EQ(classification.getBoundaries().size(), 2);
    EXPECT_NEAR(classification.getBoundaries().get(0).getT(), 2.2, 1e-8);
    EXPECT_NEAR(classification.getBoundaries().get(1).getT(), 3.8, 1e-8);

    // Action
    const RaySolidQueryStatus::Value unboundedQuery = solid.classifyRay(Ray(Vector3Dd(-3, 0, 0), Vector3Dd(1, 0, 0)),
        RayCrossingQuery(Double::NEGATIVE_INFINITY, 10), classification);

    // Assert
    EXPECT_EQ(unboundedQuery, RaySolidQueryStatus::Unsupported);
}

VITRAL_TEST_MAIN()
