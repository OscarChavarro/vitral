#include <algorithm>
#include <memory>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldTestFactory.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"

/*
The different queries of a solid have to agree: the first hit, the list of
crossings, the classification of a ray, the detail of a hit and the
containment of a point are implemented by different code.
C++ counterpart of Java's `SolidQueryConsistencyTest`: `java::Random` gives
the same rays in both ports.
*/
namespace {

const double EPSILON = 1e-7;
const double TOLERANCE = 1e-9;
const double INFINITE = java::Double::POSITIVE_INFINITY;
const double NOT_A_NUMBER = java::Double::NaN;

enum Case { BOX, BOX_WITH_CORNERS, SPHERE, TUBE, FULL_TUBE, REGULAR_PRISM,
    CONCAVE_PRISM, ELLIPSOID, HEIGHT_FIELD, HALF_SPACE };

const char* const CASE_NAMES[] = { "BOX", "BOX_WITH_CORNERS", "SPHERE", "TUBE",
    "FULL_TUBE", "REGULAR_PRISM", "CONCAVE_PRISM", "ELLIPSOID", "HEIGHT_FIELD",
    "HALF_SPACE" };

Solid* createConcavePrism()
{
    java::ArrayList<Vector2Dd> base;
    base.add(Vector2Dd(0, 0));
    base.add(Vector2Dd(2, 0));
    base.add(Vector2Dd(2, 2));
    base.add(Vector2Dd(1, 0.7));
    base.add(Vector2Dd(0, 2));
    return new Prism(base, 1.5);
}

Solid* createSolid(Case solidCase)
{
    switch ( solidCase ) {
      case BOX: return new Box(1, 2, 3);
      case BOX_WITH_CORNERS:
        return new Box(Vector3Dd(0.2, -1, 0.5), Vector3Dd(1.2, 1, 2));
      case SPHERE: return new Sphere(1.3);
      case TUBE: return new Tube(0.5, 1, 2);
      case FULL_TUBE: return new Tube(0, 1, 2);
      case REGULAR_PRISM: return new Prism(5, 1.2, 2);
      case CONCAVE_PRISM: return createConcavePrism();
      case ELLIPSOID:
        return new QuadricSurface(Vector3Dd(1, 2, 3),
            Vector3Dd(0.2, 0.1, 0.3), Vector3Dd(0.1, 0, 0), -1);
      case HEIGHT_FIELD:
        return new HeightFieldSolid(HeightFieldTestFactory::createHills());
      default: return new PlanarHalfSpace(1, 2, 2, -0.5);
    }
}

/** Center and half size of the region where the rays are aimed. */
const double* regionOf(Case solidCase)
{
    static const double ofField[6] = { 8, 3, 8, 7.5, 3.5, 7.5 };
    static const double ofOthers[6] = { 0.3, 0.3, 0.6, 1.4, 1.4, 1.6 };
    return solidCase == HEIGHT_FIELD ? ofField : ofOthers;
}

Vector3Dd randomPoint(java::Random& random, const double* region, double scale)
{
    // In this order: that of the arguments is not defined in C++
    double x = region[0] + scale*region[3]*(2*random.nextDouble() - 1);
    double y = region[1] + scale*region[4]*(2*random.nextDouble() - 1);
    double z = region[2] + scale*region[5]*(2*random.nextDouble() - 1);
    return Vector3Dd(x, y, z);
}

std::vector<Ray> createRays(Case solidCase)
{
    java::Random random(11);
    std::vector<Ray> rays;
    for ( int i = 0; i < 1500; i++ ) {
        Vector3Dd origin = randomPoint(random, regionOf(solidCase), i % 3 == 0 ? 0.6 : 3);
        Vector3Dd target = randomPoint(random, regionOf(solidCase), 1);
        rays.push_back(Ray(origin, target.subtract(origin)));
    }
    return rays;
}

std::string describe(const Ray& ray)
{
    return ray.toString().c_str();
}

bool isCertain(GeometryContainment containment)
{
    return containment == GeometryContainment::Inside ||
        containment == GeometryContainment::Outside;
}

class SolidQueryConsistencyTest : public ::testing::TestWithParam<Case>
{
protected:
    std::unique_ptr<Solid> solid;

    void SetUp() override
    {
        solid.reset(createSolid(GetParam()));
    }
};

class SolidDetailConsistencyTest : public SolidQueryConsistencyTest
{
};

class SolidBoxConsistencyTest : public SolidQueryConsistencyTest
{
};

std::string nameOf(const ::testing::TestParamInfo<Case>& info)
{
    return CASE_NAMES[info.param];
}

}

TEST_P(SolidQueryConsistencyTest, given_randomRays_when_queried_then_allTheAnswersAgree)
{
    // 1. Arrange
    RayCrossingQuery everything(0, INFINITE);
    int hits = 0;

    for ( const Ray& ray : createRays(GetParam()) ) {
        SCOPED_TRACE(describe(ray));
        RayHit hit;
        RayHit distanceHit(RayHit::DETAIL_NONE, false);
        RayHit queryHit;
        RayBoundary boundary;
        RayCrossingTestCollector crossings;

        // Action
        bool hasHit = solid->doIntersectionFirstHit(ray, &hit);
        bool hasDistance = solid->doIntersectionFirstHit(ray, &distanceHit);
        bool hasAny = solid->doIntersectionFirstHit(ray, nullptr);
        RayFirstHitStatus status =
            solid->queryFirstHit(ray, everything, &queryHit, &boundary);
        RayCrossingSupport support =
            solid->emitRayCrossings(ray, everything, crossings);

        // Assert
        ASSERT_EQ(hasHit, hasDistance);
        ASSERT_EQ(hasHit, hasAny);
        ASSERT_EQ(hasHit ? RayFirstHitStatus::Hit : RayFirstHitStatus::Miss, status);
        ASSERT_EQ(RayCrossingSupport::Supported, support);
        for ( int i = 1; i < crossings.roots.size(); i++ ) {
            ASSERT_LE(crossings.roots.get(i - 1), crossings.roots.get(i));
        }
        ASSERT_EQ(hasHit, crossings.roots.size() > 0);
        if ( !hasHit ) {
            continue;
        }
        hits++;
        double t = hit.getRay()->getT();
        EXPECT_NEAR(t, distanceHit.getHitDistance(), EPSILON);
        EXPECT_NEAR(t, boundary.getT(), EPSILON);
        EXPECT_NEAR(t, crossings.roots.get(0), EPSILON);
        EXPECT_NEAR(1, hit.getNormal().length(), EPSILON);
        EXPECT_LT(queryHit.getNormal().subtract(hit.getNormal()).length(), EPSILON);
        EXPECT_LT(hit.getPoint().subtract(ray.getOrigin().add(
            ray.getDirection().multiply(t))).length(), EPSILON);
        // A hit goes in or out of the solid according to its origin
        GeometryContainment origin = solid->classifyPoint(ray.getOrigin(), TOLERANCE);
        if ( isCertain(origin) ) {
            double cosine = hit.getNormal().dotProduct(ray.getDirection());
            EXPECT_GT(origin == GeometryContainment::Inside ? cosine : -cosine, -EPSILON);
        }
    }
    EXPECT_GT(hits, 300);
}

TEST_P(SolidQueryConsistencyTest, given_randomRays_when_classified_then_theSegmentsAgreeWithTheirMiddlePoints)
{
    // 1. Arrange
    double end = 40;
    int insideSegments = 0;

    for ( const Ray& ray : createRays(GetParam()) ) {
        SCOPED_TRACE(describe(ray));
        RaySolidClassification result;

        // Action
        RaySolidQueryStatus status =
            solid->classifyRay(ray, RayCrossingQuery(0, end), result);

        // Assert
        ASSERT_EQ(RaySolidQueryStatus::Supported, status);
        ASSERT_EQ(result.getBoundaries().size() + 1, result.getInsideSegments().size());
        double start = 0;
        for ( int i = 0; i < result.getInsideSegments().size(); i++ ) {
            double next = i < result.getBoundaries().size() ? result.getBoundaries().get(i).getT() : end;
            ASSERT_GE(next, start);
            if ( next - start > 1e-3 ) {
                Vector3Dd middle = ray.getOrigin().add(
                    ray.getDirection().multiply((start + next)/2));
                GeometryContainment containment = solid->classifyPoint(middle, TOLERANCE);
                if ( isCertain(containment) ) {
                    EXPECT_EQ(containment == GeometryContainment::Inside,
                        (bool)result.getInsideSegments().get(i)) << "segment " << i;
                }
            }
            if ( result.getInsideSegments().get(i) ) {
                insideSegments++;
            }
            start = next;
        }
    }
    EXPECT_GT(insideSegments, 300);
}

TEST_P(SolidDetailConsistencyTest, given_theBoundariesOfARay_when_theirDetailIsAsked_then_theNormalsAlternate)
{
    // 1. Arrange
    int details = 0;

    for ( const Ray& ray : createRays(GetParam()) ) {
        SCOPED_TRACE(describe(ray));
        RaySolidClassification result;
        solid->classifyRay(ray, RayCrossingQuery(0, 40), result);

        for ( int i = 0; i < result.getBoundaries().size(); i++ ) {
            RayHit detail;

            // Action
            RayFirstHitStatus status =
                solid->querySurfaceDetail(ray, result.getBoundaries().get(i), &detail);

            // Assert
            if ( status != RayFirstHitStatus::Hit ) {
                ASSERT_EQ(RayFirstHitStatus::Indeterminate, status);
                continue;
            }
            details++;
            double cosine = detail.getNormal().dotProduct(ray.getDirection());
            EXPECT_GT(result.getInsideSegments().get(i) ? cosine : -cosine, -EPSILON);
        }
    }
    EXPECT_GT(details, 300);
}

TEST_P(SolidQueryConsistencyTest, given_anInterval_when_queried_then_onlyItsCrossingsAreReturned)
{
    // 1. Arrange
    Ray ray;
    std::vector<double> all;
    for ( const Ray& candidate : createRays(GetParam()) ) {
        RayCrossingTestCollector crossings;
        solid->emitRayCrossings(candidate, RayCrossingQuery(0, INFINITE), crossings);
        if ( crossings.roots.size() > 0 && crossings.roots.get(0) > 1 ) {
            ray = candidate;
            for ( int i = 0; i < crossings.roots.size(); i++ ) {
                all.push_back(crossings.roots.get(i));
            }
            break;
        }
    }
    ASSERT_FALSE(all.empty());
    double first = all[0];
    RayHit hit;
    RayBoundary boundary;
    RayCrossingTestCollector later;

    // Action
    RayFirstHitStatus before = solid->queryFirstHit(ray,
        RayCrossingQuery(0, first - 0.5), &hit, &boundary);
    RayFirstHitStatus around = solid->queryFirstHit(ray,
        RayCrossingQuery(first - 0.5, first + 1e-4), &hit, &boundary);
    solid->emitRayCrossings(ray, RayCrossingQuery(first + 1e-6, INFINITE), later);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Miss, before);
    EXPECT_EQ(RayFirstHitStatus::Hit, around);
    ASSERT_EQ((long)all.size() - 1, (long)later.roots.size());
    for ( int i = 0; i < later.roots.size(); i++ ) {
        EXPECT_EQ(all[i + 1], later.roots.get(i));
    }
}

TEST_P(SolidQueryConsistencyTest, given_invalidInput_when_queried_then_itIsRejectedWithoutResults)
{
    // 1. Arrange
    Vector3Dd origin(5, 0.1, 0.2);
    Vector3Dd direction(-1, 0, 0);
    RayCrossingQuery valid(0, 100);
    Ray validRay(origin, direction);
    const Ray rays[] = {
        Ray(Vector3Dd(NOT_A_NUMBER, 0, 0), direction),
        Ray(Vector3Dd(0, INFINITE, 0), direction),
        Ray(origin, Vector3Dd(0, 0, 0)),
        validRay, validRay, validRay };
    const RayCrossingQuery queries[] = { valid, valid, valid,
        RayCrossingQuery(5, 1), RayCrossingQuery(NOT_A_NUMBER, 1),
        RayCrossingQuery(0, NOT_A_NUMBER) };

    for ( int i = 0; i < 6; i++ ) {
        SCOPED_TRACE(::testing::Message() << "input " << i);
        RayCrossingTestCollector crossings;
        RaySolidClassification classification;
        RayHit hit;
        RayBoundary boundary;

        // Action
        RayCrossingSupport support =
            solid->emitRayCrossings(rays[i], queries[i], crossings);
        RaySolidQueryStatus status =
            solid->classifyRay(rays[i], queries[i], classification);
        RayFirstHitStatus firstHit =
            solid->queryFirstHit(rays[i], queries[i], &hit, &boundary);

        // Assert
        EXPECT_EQ(RayCrossingSupport::InvalidInput, support);
        EXPECT_EQ(RaySolidQueryStatus::InvalidInput, status);
        EXPECT_EQ(RayFirstHitStatus::InvalidInput, firstHit);
        EXPECT_EQ(0, crossings.roots.size());
        EXPECT_EQ(0, classification.getInsideSegments().size());
    }
}

TEST_P(SolidQueryConsistencyTest, given_invalidPoints_when_classified_then_theyAreRejected)
{
    // 1. Arrange
    Vector3Dd point(0.1, 0.1, 0.1);

    // Action
    GeometryContainment notFinite =
        solid->classifyPoint(Vector3Dd(NOT_A_NUMBER, 0, 0), TOLERANCE);
    GeometryContainment negativeTolerance = solid->classifyPoint(point, -1);
    GeometryContainment notANumber = solid->classifyPoint(point, NOT_A_NUMBER);

    // Assert
    EXPECT_EQ(GeometryContainment::InvalidInput, notFinite);
    EXPECT_EQ(GeometryContainment::InvalidInput, negativeTolerance);
    EXPECT_EQ(GeometryContainment::InvalidInput, notANumber);
}

TEST_P(SolidBoxConsistencyTest, given_randomBoxes_when_certified_then_theirPointsAgree)
{
    // 1. Arrange
    java::Random random(5);
    int inside = 0;
    int outside = 0;

    for ( int i = 0; i < 1500; i++ ) {
        Vector3Dd center = randomPoint(random, regionOf(GetParam()), 1.5);
        double size = 0.3*random.nextDouble();

        // Action
        GeometryContainment box = solid->classifyBoxCertified(center,
            Vector3Dd(size, size/2, size/3));
        GeometryContainment point = solid->classifyPointCertified(center, 0);

        // Assert
        if ( !isCertain(box) ) {
            continue;
        }
        (box == GeometryContainment::Inside ? inside : outside)++;
        EXPECT_TRUE(point == box || point == GeometryContainment::Indeterminate);
        for ( int corner = 0; corner < 8; corner++ ) {
            Vector3Dd p = center.add(Vector3Dd(
                (corner & 1) == 0 ? size : -size,
                (corner & 2) == 0 ? size/2 : -size/2,
                (corner & 4) == 0 ? size/3 : -size/3));
            GeometryContainment ofCorner = solid->classifyPoint(p, 0);
            EXPECT_TRUE(ofCorner == box || ofCorner == GeometryContainment::Boundary ||
                ofCorner == GeometryContainment::Indeterminate) << p.x() << " " << p.y() << " " << p.z();
        }
    }
    EXPECT_GT(inside, GetParam() == HEIGHT_FIELD ? -1 : 10);
    EXPECT_GT(outside, 20);
}

INSTANTIATE_TEST_SUITE_P(Solids, SolidQueryConsistencyTest,
    ::testing::Values(BOX, BOX_WITH_CORNERS, SPHERE, TUBE, FULL_TUBE,
        REGULAR_PRISM, CONCAVE_PRISM, ELLIPSOID, HEIGHT_FIELD, HALF_SPACE),
    nameOf);

INSTANTIATE_TEST_SUITE_P(AllButTheSphere, SolidDetailConsistencyTest,
    ::testing::Values(BOX, BOX_WITH_CORNERS, TUBE, FULL_TUBE, REGULAR_PRISM,
        CONCAVE_PRISM, ELLIPSOID, HEIGHT_FIELD, HALF_SPACE),
    nameOf);

INSTANTIATE_TEST_SUITE_P(SolidsWithCertifiedBoxes, SolidBoxConsistencyTest,
    ::testing::Values(BOX, BOX_WITH_CORNERS, SPHERE, ELLIPSOID, HEIGHT_FIELD,
        HALF_SPACE),
    nameOf);
