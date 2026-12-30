#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/LipschitzField.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"

static Vector3Dd randomPoint(java::Random& random, double size)
{
    return Vector3Dd(2 * random.nextDouble() - 1, 2 * random.nextDouble() - 1, 2 * random.nextDouble() - 1)
        .multiply(size);
}

static BlobSolid* newBlob()
{
    BlobSolid* blob = new BlobSolid(0.6, true);
    blob->addComponent(BlobComponent(Vector3Dd(0.75, 0, 0), 1, 1));
    blob->addComponent(BlobComponent(Vector3Dd(-0.375, 0.64952, 0), 1, 1));
    blob->addComponent(BlobComponent(Vector3Dd(-0.375, -0.64952, 0), 1, 1.3));
    blob->addComponent(BlobComponent(Vector3Dd(0, 0, 0.4), 0.7, -0.5));
    return blob;
}

static SimpleBody* newBody(Geometry* geometry, const Vector3Dd& position)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(geometry);
    body->setPosition(position);
    return body;
}

static CsgBody* newConstructiveSolid(CsgOperation operation, Geometry* a, Geometry* b, const Vector3Dd& position)
{
    CsgBody* body = new CsgBody(operation, CsgBodyEvaluator::ROTH);
    body->addLeaf(0, newBody(a, Vector3Dd()));
    SimpleBody* second = newBody(b, position);
    second->setScale(Vector3Dd(0.8, 1.1, 0.6)); // The advances do not depend on the smallest scale
    body->addLeaf(0, second);
    return body;
}

TEST(SegmentTracingTest, given_fields_when_samplingASegment_then_theSlopesAreInsideTheLimits)
{
    // 1. Arrange
    PolynomialSurface* polynomial = new PolynomialSurface(4, true);
    const double terms[5][4] = {{1, 4, 0, 0}, {1, 0, 4, 0}, {-2, 1, 1, 1}, {1, 0, 0, 4}, {-1, 0, 0, 0}};
    for ( int i = 0; i < 5; i++ ) {
        polynomial->getCoefficients()[PolynomialSurface::getTermIndex(4, (int)terms[i][1], (int)terms[i][2],
            (int)terms[i][3])] = terms[i][0];
    }
    Geometry* geometries[5] = {new Sphere(0.9), newBlob(), polynomial,
        new QuadricSurface(Vector3Dd(1, -2, 0.5), Vector3Dd(0.3, 0.1, -0.4), Vector3Dd(0.2, 0, 0.1), -0.7),
        new PlanarHalfSpace(1, 2, -1, 0.3)};
    java::Random random(4);

    for ( int g = 0; g < 5; g++ ) {
        SCOPED_TRACE(g);
        const LipschitzField* field = geometries[g]->getLipschitzField();
        int bad = 0;
        int sides = 0;
        for ( int i = 0; i < 500; i++ ) {
            const Vector3Dd origin = randomPoint(random, 2);
            const Vector3Dd direction = randomPoint(random, 1.5);
            const double t = random.nextDouble();
            const double length = 0.01 + random.nextDouble() * random.nextDouble() * 2;
            double value;
            double lowest;
            double highest;

            // Action
            field->sampleSegment(origin, direction, t, length, value, lowest, highest);

            // Assert: by differences, of the function that the field gave
            sides += (value < 0) != (field->fieldAt(origin.add(direction.multiply(t))) < 0) ? 1 : 0;
            double last = value;
            for ( int k = 1; k <= 20; k++ ) {
                double next;
                double ignoredLow;
                double ignoredHigh;
                field->sampleSegment(origin, direction, t + length * k / 20, 0.001, next, ignoredLow, ignoredHigh);
                const double slope = (next - last) * 20 / length;
                bad += slope < lowest - 1e-6 || slope > highest + 1e-6 ? 1 : 0;
                last = next;
            }
        }
        EXPECT_EQ(0, bad);
        EXPECT_EQ(0, sides);
        delete geometries[g];
    }
}

TEST(SegmentTracingTest, given_solids_when_askingTheAdvance_then_theRayDoesNotChangeOfSideInIt)
{
    // 1. Arrange
    SimpleBody* bodies[6] = {newBody(newBlob(), Vector3Dd(0.1, 0, 0)),
        newConstructiveSolid(CsgOperation::UNION, new Sphere(0.8), new Box(1, 1, 1), Vector3Dd(0.7, 0, 0)),
        newConstructiveSolid(CsgOperation::INTERSECTION, new Sphere(1), newBlob(), Vector3Dd(0.2, 0, 0)),
        newConstructiveSolid(CsgOperation::DIFFERENCE, new Box(1.6, 1.6, 1.6), new Sphere(1), Vector3Dd(0.5, 0.5, 0.5)),
        newConstructiveSolid(CsgOperation::DIFFERENCE, new Torus(0.8, 0.4), new Cone(0.5, 0.2, 1.2), Vector3Dd(0.8, 0, -0.5)),
        newBody(new Box(1, 1.5, 0.7), Vector3Dd())};
    java::Random random(12);

    for ( int b = 0; b < 6; b++ ) {
        SCOPED_TRACE(b);
        bodies[b]->setRotation(Matrix4x4d().eulerAnglesRotation(0.4, -0.7, 1.1));
        int crossings = 0;
        int tooLong = 0;
        int longer = 0;
        for ( int i = 0; i < 2000; i++ ) {
            const Ray ray(randomPoint(random, 1.5), randomPoint(random, 1));
            const double length = 3 * random.nextDouble();

            // Action
            const double advance = bodies[b]->signedAdvance(ray, 0.2, length);

            // Assert
            const double distance = bodies[b]->signedDistance(ray.getOrigin().add(ray.getDirection().multiply(0.2)));
            tooLong += java::Math::abs(advance) > length || (advance < 0) != (distance < 0) ? 1 : 0;
            longer += java::Math::abs(advance) > 1.001 * java::Math::abs(distance) ? 1 : 0;
            for ( int k = 0; k < 40; k++ ) {
                const double t = 0.2 + java::Math::abs(advance) * k / 40;
                crossings +=
                    (bodies[b]->signedDistance(ray.getOrigin().add(ray.getDirection().multiply(t))) < 0) != (distance < 0) ?
                    1 : 0;
            }
        }
        EXPECT_EQ(0, crossings);
        EXPECT_EQ(0, tooLong);
        EXPECT_GT(longer, b == 4 ? 20 : 500); // Nothing is known of a torus
        delete bodies[b];
    }
}

/** @return the steps of 3000 rays, whose hits must be those of the precise solution of phase 4 or of the raytracer */
static long long stepsWithAnalyticHits(const PreparedSimpleScene& prepared, RaymarchingMethod method, double tolerance)
{
    RaymarchingConfiguration configuration;
    configuration.setMethod(method);
    configuration.setConvexityUsed(false);
    const RaymarchingIntersector marcher(prepared, configuration);
    RayQueryWorkspace workspace;
    RayHit analytic(RayHit::DETAIL_NONE, false);
    RayHit hit(RayHit::DETAIL_NONE, false);
    RayHit scratch(RayHit::DETAIL_NONE, false);
    java::Random random(9);
    int different = 0;
    int hits = 0;
    for ( int i = 0; i < 3000; i++ ) {
        const bool fromInside = i % 5 == 0;
        const Vector3Dd origin = randomPoint(random, 1).normalized().multiply(fromInside ? 0.3 : 4);
        const Ray ray(origin, randomPoint(random, 1.2).subtract(origin));
        const bool expected = prepared.closestHit(ray, VSDK::EPSILON, &analytic, &scratch, &workspace);
        const bool found = marcher.closestHit(ray, VSDK::EPSILON, &hit, &scratch, &workspace);
        hits += found ? 1 : 0;
        different += expected != found ||
            (found && java::Math::abs(hit.getHitDistance() - analytic.getHitDistance()) > tolerance) ? 1 : 0;
    }
    EXPECT_LE(different, 2); // A ray almost tangent may be a hit of only one
    EXPECT_GT(hits, 500);
    EXPECT_EQ(0, workspace.getRaymarchingStatistics().getRaysAtStepLimit());
    return workspace.getRaymarchingStatistics().getSteps();
}

TEST(SegmentTracingTest, given_blobAndConstructiveSolids_when_marching_then_hitsAreTheAnalyticOnesInFewerSteps)
{
    SimpleBody* bodies[5] = {newBody(newBlob(), Vector3Dd()),
        newConstructiveSolid(CsgOperation::UNION, new Sphere(0.8), new Box(1, 1, 1), Vector3Dd(0.7, 0, 0)),
        newConstructiveSolid(CsgOperation::INTERSECTION, new Sphere(1), new Box(1.4, 1.4, 1.4), Vector3Dd(0.2, 0, 0)),
        newConstructiveSolid(CsgOperation::DIFFERENCE, new Box(1.6, 1.6, 1.6), new Sphere(1), Vector3Dd(0.5, 0.5, 0.5)),
        newBody(new QuadricSurface(Vector3Dd(1, 2, 0.5), Vector3Dd(0.3, 0.1, -0.4), Vector3Dd(0.2, 0, 0.1),
            -0.7), Vector3Dd())};
    for ( int b = 0; b < 5; b++ ) {
        SCOPED_TRACE(b);
        // 1. Arrange
        SimpleScene scene;
        scene.addBody(bodies[b]);
        const PreparedSimpleScene prepared(scene.getSimpleBodies());

        // Action / Assert
        const long long planar = stepsWithAnalyticHits(prepared, RaymarchingMethod::PLANAR_SPHERE_TRACING, 1e-3);
        const long long segments = stepsWithAnalyticHits(prepared, RaymarchingMethod::SEGMENT_TRACING, 1e-3);
        EXPECT_LT(segments, planar);
        std::printf("steps of solid %d: %lld planar, %lld segments\n", b, planar, segments);
    }
}
