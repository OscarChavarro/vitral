#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"

static Vector3Dd randomPoint(java::Random& random, double extent)
{
    const double x = (2 * random.nextDouble() - 1) * extent;
    const double y = (2 * random.nextDouble() - 1) * extent;
    return Vector3Dd(x, y, (2 * random.nextDouble() - 1) * extent);
}

static PolyhedralBoundedSolid* newBoxWithHole()
{
    Box box(2, 1.6, 1.2);
    Box hole(0.7, 0.5, 3);
    PolyhedralBoundedSolid* a = box.exportToPolyhedralBoundedSolid();
    PolyhedralBoundedSolid* b = hole.exportToPolyhedralBoundedSolid();
    PolyhedralBoundedSolid* result = PolyhedralBoundedSolidModeler::setOp(a, b, PolyhedralBoundedSolidModeler::SUBTRACT);
    delete a;
    delete b;
    return result;
}

static PolyhedralBoundedSolid* newSpike()
{
    return Cone(0.5, 0, 3).exportToPolyhedralBoundedSolid(); // Its tip has the sharpest angles
}

/** Each one has edges and vertices that the others do not have: concave, of holes, of two parts */
static PolyhedralBoundedSolid* newSolid(int index)
{
    switch ( index ) {
      case 0: return newBoxWithHole();
      case 1: return newSpike();
      case 2: return SimpleTestGeometryLibrary::createTestObjectAPPE1967_1();
      case 3: return SimpleTestGeometryLibrary::createTestObjectAPPE1967_2();
      case 4: return SimpleTestGeometryLibrary::createTestObjectAPPE1967_3();
      default: return SimpleTestGeometryLibrary::createTestObjectMANT1986_1();
    }
}
static const int SOLID_COUNT = 6;

/** Of its box */
static void findCenter(const PolyhedralBoundedSolid& solid, Vector3Dd& outCenter, double& outExtent)
{
    double* box = solid.getMinMax();
    outCenter = Vector3Dd(box[0] + box[3], box[1] + box[4], box[2] + box[5]).multiply(0.5);
    outExtent = 0.75 * java::Math::max(box[3] - box[0], java::Math::max(box[4] - box[1], box[5] - box[2]));
    delete[] box;
}

TEST(PolyhedralSignedDistanceTest, given_boxAsPolyhedron_when_measuring_then_distanceIsThatOfTheBox)
{
    // 1. Arrange
    Box box(1.2, 0.7, 2);
    PolyhedralBoundedSolid* solid = box.exportToPolyhedralBoundedSolid();
    EXPECT_EQ(SignedDistanceQuality::Unsupported, solid->getSignedDistanceQuality());
    EXPECT_TRUE(java::Double::isNaN(solid->signedDistance(Vector3Dd())));
    solid->prepareSignedDistance();
    java::Random random(31);

    // Action / Assert
    EXPECT_EQ(SignedDistanceQuality::Exact, solid->getSignedDistanceQuality());
    EXPECT_TRUE(solid->isSignedDistanceConvex());
    for ( int i = 0; i < 5000; i++ ) {
        const Vector3Dd p = randomPoint(random, 2);
        ASSERT_NEAR(box.signedDistance(p), solid->signedDistance(p), 1e-12);
    }
    delete solid;
}

TEST(PolyhedralSignedDistanceTest, given_solids_when_measuring_then_signIsThatOfTheContainmentTest)
{
    for ( int s = 0; s < SOLID_COUNT; s++ ) {
        SCOPED_TRACE(s);
        // 1. Arrange
        PolyhedralBoundedSolid* solid = newSolid(s);
        Vector3Dd center;
        double extent;
        findCenter(*solid, center, extent);
        solid->prepareSignedDistance();
        ASSERT_EQ(SignedDistanceQuality::Exact, solid->getSignedDistanceQuality());
        EXPECT_EQ(s == 1, solid->isSignedDistanceConvex());
        java::Random random(32);
        int inside = 0;
        int different = 0;

        // Action: half of the points are close to a vertex, where only the angle weighted normal is right
        for ( int i = 0; i < 2000; i++ ) {
            const int vertex = random.nextInt(solid->getVerticesList().size());
            const Vector3Dd p = i % 2 == 0 ? center.add(randomPoint(random, extent)) :
                solid->getVerticesList().get(vertex)->getPosition().add(randomPoint(random, 0.03 * extent));
            const double distance = solid->signedDistance(p);
            if ( java::Math::abs(distance) > 1e-4 * extent ) {
                const int containment = solid->doContainmentTest(p, 1e-6 * extent);
                different += (distance < 0) != (containment == Geometry::INSIDE) ? 1 : 0;
                inside += distance < 0 ? 1 : 0;
            }
        }

        // Assert
        EXPECT_EQ(0, different);
        EXPECT_GT(inside, 50);
        delete solid;
    }
}

TEST(PolyhedralSignedDistanceTest, given_solids_when_measuring_then_distanceIsExact)
{
    for ( int s = 0; s < SOLID_COUNT; s++ ) {
        SCOPED_TRACE(s);
        // 1. Arrange
        PolyhedralBoundedSolid* solid = newSolid(s);
        Vector3Dd center;
        double extent;
        findCenter(*solid, center, extent);
        solid->prepareSignedDistance();
        java::Random random(33);
        const double h = 1e-6 * extent;
        int landed = 0;
        int hits = 0;

        for ( int i = 0; i < 1500; i++ ) {
            // Action
            const Vector3Dd p = center.add(randomPoint(random, extent));
            const Vector3Dd q = center.add(randomPoint(random, extent));
            const double atP = solid->signedDistance(p);

            // Assert: it changes no more than the point, and no ray meets the surface before
            ASSERT_LE(java::Math::abs(atP - solid->signedDistance(q)), p.subtract(q).length() + 1e-10);
            const Ray ray(p, q.subtract(p));
            RayHit hit(RayHit::DETAIL_NONE, false);
            if ( solid->Geometry::doIntersectionFirstHit(ray, &hit, nullptr) ) {
                hits++;
                ASSERT_LE(java::Math::abs(atP), hit.getHitDistance() + 1e-5);
            }

            // Assert: there is a point of the surface at that distance, following the gradient
            const Vector3Dd gradient(
                (solid->signedDistance(p.add(Vector3Dd(h, 0, 0))) - solid->signedDistance(p.subtract(Vector3Dd(h, 0, 0)))) / (2 * h),
                (solid->signedDistance(p.add(Vector3Dd(0, h, 0))) - solid->signedDistance(p.subtract(Vector3Dd(0, h, 0)))) / (2 * h),
                (solid->signedDistance(p.add(Vector3Dd(0, 0, h))) - solid->signedDistance(p.subtract(Vector3Dd(0, 0, h)))) / (2 * h));
            landed += java::Math::abs(solid->signedDistance(p.subtract(gradient.multiply(atP)))) < 1e-5 * extent ? 1 : 0;
        }
        EXPECT_GT(landed, 1490); // All but those with two nearest points
        EXPECT_GT(hits, 100);
        delete solid;
    }
}

TEST(PolyhedralSignedDistanceTest, given_solid_when_itChanges_then_theDistanceIsThatOfTheLastPreparation)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = newBoxWithHole();
    solid->prepareSignedDistance();
    const Vector3Dd p(0.8, 0.1, 0.2);
    const double before = solid->signedDistance(p);

    // Action / Assert: with its faces looking inwards it is the same solid
    solid->revert();
    solid->prepareSignedDistance();
    EXPECT_NEAR(before, solid->signedDistance(p), 1e-12);
    EXPECT_LT(before, 0);

    // Action / Assert
    PolyhedralBoundedSolidModeler::applyTransformation(solid, Matrix4x4d().translation(5, 0, 0));
    solid->prepareSignedDistance();
    EXPECT_NEAR(before, solid->signedDistance(p.add(Vector3Dd(5, 0, 0))), 1e-12);
    EXPECT_GT(solid->signedDistance(p), 3);
    delete solid;
}

TEST(PolyhedralSignedDistanceTest, given_solidsThatEncloseNothing_when_prepared_then_theyHaveNoDistance)
{
    // 1. Arrange: no faces, and two faces of the same triangle
    PolyhedralBoundedSolid empty;
    PolyhedralBoundedSolid flat;
    PolyhedralBoundedSolidEulerOperators::mvfs(&flat, Vector3Dd(0, 0, 0), 1, 1);
    PolyhedralBoundedSolidEulerOperators::smev(&flat, 1, 1, 2, Vector3Dd(1, 0, 0));
    PolyhedralBoundedSolidEulerOperators::smev(&flat, 1, 2, 3, Vector3Dd(0, 1, 0));
    PolyhedralBoundedSolidEulerOperators::smef(&flat, 1, 3, 1, 2);

    // Action
    empty.prepareSignedDistance();
    flat.prepareSignedDistance();

    // Assert
    EXPECT_EQ(2, flat.getPolygonsList().size());
    EXPECT_EQ(SignedDistanceQuality::Unsupported, empty.getSignedDistanceQuality());
    EXPECT_EQ(SignedDistanceQuality::Unsupported, flat.getSignedDistanceQuality());
    EXPECT_TRUE(java::Double::isNaN(flat.signedDistance(Vector3Dd(1, 1, 1))));
}

TEST(PolyhedralSignedDistanceTest, given_placedSolid_when_marchingWithEveryMethod_then_hitsAndNormalsAreThoseOfTheRaytracer)
{
    // 1. Arrange
    SimpleBody* body = new SimpleBody();
    body->setGeometry(newBoxWithHole());
    body->setRotation(Matrix4x4d().eulerAnglesRotation(0.4, -0.7, 1.1));
    body->setScale(Vector3Dd(0.8, 1.2, 1));
    body->getGeometry()->prepareSignedDistance();
    SimpleScene scene;
    scene.addBody(body);
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    RayQueryWorkspace workspace;
    RayHit analytic(RayHit::DETAIL_NONE, false);
    RayHit hit(RayHit::DETAIL_NONE, false);
    RayHit scratch(RayHit::DETAIL_NONE, false);

    for ( int method = 0; method < RaymarchingMethodUtil::COUNT; method++ ) {
        SCOPED_TRACE(method);
        RaymarchingConfiguration configuration;
        configuration.setMethod(static_cast<RaymarchingMethod>(method));
        configuration.setStepSize(0.005);
        const RaymarchingIntersector marcher(prepared, configuration);
        java::Random random(34);
        int hits = 0;
        int misses = 0;
        int different = 0;
        int outside = 0;

        // Action
        for ( int i = 0; i < 1000; i++ ) {
            const Vector3Dd origin = randomPoint(random, 1).normalized().multiply(4);
            const Ray ray(origin, randomPoint(random, 1).subtract(origin));
            const bool expected = prepared.closestHit(ray, VSDK::EPSILON, &analytic, &scratch, &workspace);
            const bool found = marcher.closestHit(ray, VSDK::EPSILON, &hit, &scratch, &workspace);
            hits += found ? 1 : 0;
            misses += found ? 0 : 1;
            if ( found && expected ) {
                RayHit a(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, true);
                RayHit b(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, true);
                prepared.resolveSurface(ray.withT(analytic.getHitDistance()), analytic, RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, &a);
                marcher.resolveSurface(ray.withT(hit.getHitDistance()), hit, RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, &b);
                // The raytracer widens the faces by 2e-5, so its rays may hit out of the solid
                if ( java::Math::abs(body->signedDistance(a.getPoint())) > 1e-6 ) {
                    outside++;
                    continue;
                }
                different += a.getPoint().subtract(b.getPoint()).length() > 0.03 ||
                    a.getNormal().dotProduct(b.getNormal()) < 0.999999 ? 1 : 0;
            }
            else {
                different += found != expected ? 1 : 0;
            }
        }

        // Assert: the methods with a large error change the face near an edge
        const bool precise = method != (int)RaymarchingMethod::FIXED_STEP &&
            !RaymarchingMethodUtil::stopsAtPixelSize(static_cast<RaymarchingMethod>(method));
        EXPECT_LE(different, precise ? 0 : 20);
        EXPECT_LE(outside, 3);
        EXPECT_GT(hits, 300);
        EXPECT_GT(misses, 100);
    }
}
