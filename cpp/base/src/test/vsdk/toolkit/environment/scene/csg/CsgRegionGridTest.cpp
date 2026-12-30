#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRegionGrid.h"
#include "vsdk/toolkit/environment/scene/csg/CsgSolidBounds.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"

static SimpleBody* newLeaf(Geometry* geometry, const Vector3Dd& position)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(geometry);
    body->setPosition(position);
    return body;
}

static Vector3Dd randomPoint(java::Random& random, double size)
{
    return Vector3Dd(2 * random.nextDouble() - 1, 2 * random.nextDouble() - 1, 2 * random.nextDouble() - 1)
        .multiply(size);
}

/** All the operations, nested, with solids whose distance is exact, a bound, and one with a relative error */
static CsgBody* newMixedSolid()
{
    CsgBody* body = new CsgBody(CsgOperation::UNION, CsgBodyEvaluator::ROTH);
    const long int plate = body->addNode(0, CsgOperation::DIFFERENCE);
    body->addLeaf(plate, newLeaf(new Box(Vector3Dd(2, 2, 0.6)), Vector3Dd(0, 0, 0)));
    const long int cutter = body->addNode(plate, CsgOperation::DIFFERENCE);
    body->addLeaf(cutter, newLeaf(new Sphere(0.6), Vector3Dd(0.4, 0.4, 0.3)));
    body->addLeaf(cutter, newLeaf(new Sphere(0.35), Vector3Dd(0.4, 0.4, 0.3)));
    SimpleBody* ellipsoid = newLeaf(new Sphere(0.4), Vector3Dd(-0.6, -0.5, 0.3));
    ellipsoid->setScale(Vector3Dd(1, 0.5, 1.4));
    body->addLeaf(plate, ellipsoid);
    const long int lens = body->addNode(0, CsgOperation::INTERSECTION);
    body->addLeaf(lens, newLeaf(new QuadricSurface(Vector3Dd(1, 1, 0.3), Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 0),
        -0.16), Vector3Dd(-0.4, 0.5, 0.2)));
    body->addLeaf(lens, newLeaf(new Box(Vector3Dd(1.5, 1.5, 1.6)), Vector3Dd(-0.4, 0.5, 0.2)));
    BlobSolid* blob = new BlobSolid(0.3, true);
    blob->addComponent(BlobComponent(Vector3Dd(0.2, 0, 0), 0.6, 1));
    blob->addComponent(BlobComponent(Vector3Dd(-0.2, 0.1, 0), 0.5, 1));
    body->addLeaf(0, newLeaf(blob, Vector3Dd(0.4, -0.5, 0.7)));
    body->addLeaf(0, newLeaf(new Torus(0.3, 0.08), Vector3Dd(-0.7, -0.6, 0.9)));
    return body;
}

/** A row of separate balls */
static CsgBody* newRow(int count)
{
    CsgBody* body = new CsgBody(CsgOperation::UNION, CsgBodyEvaluator::ROTH);
    for ( int i = 0; i < count; i++ ) {
        body->addLeaf(0, newLeaf(new Sphere(0.4), Vector3Dd(i, 0, 0)));
    }
    return body;
}

static CsgRegionGrid* newGrid(const CsgBody& body, int levels)
{
    GeometryBounds bounds;
    CsgSolidBounds::query(body.getExpression(), bounds);
    return CsgRegionGrid::create(body.getExpression(), bounds, levels);
}

static const CsgTree& treeOf(const CsgBody& body)
{
    return dynamic_cast<const CsgTree&>(body.getExpression());
}

TEST(CsgRegionGridTest, given_aSolid_when_askingInTheCells_then_theDistanceIsThatOfTheExpressionOrABound)
{
    // 1. Arrange
    CsgBody* body = newMixedSolid();
    const CsgTree& tree = treeOf(*body);

    for ( int levels = 1; levels <= CsgRegionGrid::MAXIMUM_LEVELS; levels++ ) {
        SCOPED_TRACE(levels);
        CsgRegionGrid* grid = newGrid(*body, levels);
        ASSERT_NE(grid, nullptr);
        ASSERT_EQ(grid->getLevels(), levels);
        java::Random random(7);
        int nearPoints = 0;
        int farPoints = 0;
        int outside = 0;
        for ( int i = 0; i < 60000; i++ ) {
            const Vector3Dd p = randomPoint(random, 1.6);
            const int cell = grid->cellAt(p);

            // 2. Act
            const double value = grid->signedDistance(p);

            // 3. Assert
            const double expected = tree.signedDistance(p);
            if ( cell >= 0 && grid->getCells().get(cell) >= 0 ) {
                ASSERT_EQ(value, expected);
                nearPoints++;
            }
            else if ( cell >= 0 ) {
                ASSERT_GT(value * expected, 0);
                ASSERT_LE(java::Math::abs(value), java::Math::abs(expected));
                ASSERT_GT(java::Math::abs(value), 0.99 * grid->getCellRadius());
                farPoints++;
            }
            else {
                ASSERT_GT(value, 0);
                outside++;
            }
        }
        EXPECT_GT(nearPoints, 100);
        EXPECT_GT(outside, 100);
        EXPECT_TRUE(levels < 2 || farPoints > 100);
        delete grid;
    }
    delete body;
}

TEST(CsgRegionGridTest, given_pointsOutsideTheGrid_when_asking_then_thereIsNoSurfaceCloser)
{
    CsgBody* body = newRow(5);
    CsgRegionGrid* grid = newGrid(*body, 2);
    java::Random random(3);
    for ( int i = 0; i < 5000; i++ ) {
        const Vector3Dd p = randomPoint(random, 9);
        if ( grid->cellAt(p) < 0 ) {
            // The distances of the balls, and of their union, are exact
            ASSERT_LE(grid->signedDistance(p), treeOf(*body).signedDistance(p));
            ASSERT_GT(grid->signedDistance(p), 0);
        }
    }
    delete grid;
    delete body;
}

TEST(CsgRegionGridTest, given_rays_when_advancing_then_theyDoNotCrossTheSurface)
{
    // 1. Arrange
    CsgBody* body = newMixedSolid();
    const CsgTree& tree = treeOf(*body);
    java::Random random(11);
    int longAdvances = 0;
    for ( int levels = 1; levels <= CsgRegionGrid::MAXIMUM_LEVELS; levels++ ) {
        SCOPED_TRACE(levels);
        CsgRegionGrid* grid = newGrid(*body, levels);
        for ( int i = 0; i < 4000; i++ ) {
            const Vector3Dd origin = randomPoint(random, 1.7);
            const Vector3Dd direction = i % 5 == 0 ? Vector3Dd(0, i % 2 == 0 ? 1 : -1, 0) : randomPoint(random, 1);
            const Ray ray = Ray::fromAffine(origin, direction);
            const double t = random.nextDouble();
            const double length = 3 * random.nextDouble();

            // 2. Act
            const double advance = grid->signedAdvance(ray, t, length);

            // 3. Assert
            const bool inside = tree.signedDistance(origin.add(direction.multiply(t))) < 0;
            ASSERT_EQ(advance < 0, inside);
            const double size = java::Math::abs(advance);
            ASSERT_LE(size, length);
            for ( int k = 1; k < 40; k++ ) {
                const double distance = tree.signedDistance(
                    origin.add(direction.multiply(t + 0.999999 * size * k / 39)));
                ASSERT_TRUE((distance < 0) == inside || java::Math::abs(distance) < 1e-9) << i << " " << k;
            }
            longAdvances += size > 6 * grid->getCellRadius() ? 1 : 0;
        }
        delete grid;
    }
    EXPECT_GT(longAdvances, 1000);
    delete body;
}

TEST(CsgRegionGridTest, given_separateOperands_when_building_then_theCellsHaveAlmostOneLeaf)
{
    CsgBody* body = newRow(12);
    CsgRegionGrid* coarse = newGrid(*body, 1);
    CsgRegionGrid* fine = newGrid(*body, 3);
    EXPECT_EQ(fine->getNumberOfLeaves(), 12);
    EXPECT_EQ(fine->getSize(0), 64);
    EXPECT_EQ(fine->getSize(1), 16);
    EXPECT_LT(coarse->getMeanLeaves(), 12);
    // Two where the cell is between two balls
    EXPECT_LT(fine->getMeanLeaves(), 1.5);
    EXPECT_GE(fine->getMeanLeaves(), 1);
    delete coarse;
    delete fine;
    delete body;
}

/** The solid is around the second operand: only its opposite is left */
TEST(CsgRegionGridTest, given_aDifference_when_theFirstOperandDoesNotCount_then_theSecondChangesItsSign)
{
    CsgBody* body = new CsgBody(CsgOperation::DIFFERENCE, CsgBodyEvaluator::ROTH);
    body->addLeaf(0, newLeaf(new Sphere(2), Vector3Dd(0, 0, 0)));
    body->addLeaf(0, newLeaf(new Sphere(0.5), Vector3Dd(0, 0, 0)));
    CsgRegionGrid* grid = newGrid(*body, 3);
    const Vector3Dd p(0.51, 0, 0);
    const int content = grid->getCells().get(grid->cellAt(p));
    ASSERT_GE(content, 0);
    ASSERT_EQ(grid->getCodes().get(content), 2);
    EXPECT_EQ(grid->getCodes().get(content + 1), 1);
    EXPECT_EQ(grid->getCodes().get(content + 2), (int)CsgRegionGrid::COMPLEMENT);
    EXPECT_EQ(grid->signedDistance(p), treeOf(*body).signedDistance(p));
    delete grid;
    delete body;
}

TEST(CsgRegionGridTest, given_aConvexSolid_when_building_then_thereIsNoFarField)
{
    CsgBody* body = new CsgBody(CsgOperation::INTERSECTION, CsgBodyEvaluator::ROTH);
    body->addLeaf(0, newLeaf(new Sphere(1), Vector3Dd(0, 0, 0)));
    body->addLeaf(0, newLeaf(new Sphere(1), Vector3Dd(1, 0, 0)));
    CsgRegionGrid* grid = newGrid(*body, 3);
    EXPECT_TRUE(grid->isConvex());
    EXPECT_EQ(grid->getConstants().size(), 0);
    java::Random random(5);
    for ( int i = 0; i < 2000; i++ ) {
        const Vector3Dd p = randomPoint(random, 4);
        ASSERT_EQ(grid->signedDistance(p), treeOf(*body).signedDistance(p));
    }
    delete grid;
    delete body;
}

TEST(CsgRegionGridTest, given_solidsWithoutAGrid_when_building_then_thereIsNone)
{
    // Without a box
    CsgBody* infinite = new CsgBody(CsgOperation::UNION, CsgBodyEvaluator::ROTH);
    infinite->addLeaf(0, newLeaf(new PlanarHalfSpace(0, 0, 1, 0), Vector3Dd(0, 0, 0)));
    infinite->addLeaf(0, newLeaf(new Sphere(1), Vector3Dd(0, 0, 0)));
    EXPECT_EQ(newGrid(*infinite, 3), nullptr);
    delete infinite;

    CsgBody* body = newRow(2);
    EXPECT_EQ(newGrid(*body, 0), nullptr);
    delete body;

    // Single precision can not find the small cells so far away
    CsgBody* distant = new CsgBody(CsgOperation::UNION, CsgBodyEvaluator::ROTH);
    distant->addLeaf(0, newLeaf(new Sphere(1), Vector3Dd(100, 0, 0)));
    distant->addLeaf(0, newLeaf(new Sphere(1), Vector3Dd(101, 0, 0)));
    CsgRegionGrid* grid = newGrid(*distant, 3);
    ASSERT_NE(grid, nullptr);
    EXPECT_LT(grid->getLevels(), 3);
    delete grid;
    delete distant;
}

TEST(CsgRegionGridTest, given_aBody_when_preparingAndEditing_then_theGridFollowsIt)
{
    CsgBody* body = newRow(3);
    const Vector3Dd p(5, 0.1, 0);
    body->prepareSignedDistance(2);
    ASSERT_NE(body->getRegionGrid(), nullptr);
    const CsgRegionGrid* first = body->getRegionGrid();
    body->prepareSignedDistance(2);
    EXPECT_EQ(body->getRegionGrid(), first);
    body->addLeaf(0, newLeaf(new Sphere(0.4), Vector3Dd(5, 0, 0)));
    EXPECT_EQ(body->getRegionGrid(), nullptr);
    EXPECT_LT(body->signedDistance(p), 0);
    body->prepareSignedDistance(3);
    EXPECT_EQ(body->getRegionGrid()->getLevels(), 3);
    EXPECT_LT(body->signedDistance(p), 0);
    body->prepareSignedDistance(0);
    EXPECT_EQ(body->getRegionGrid(), nullptr);
    delete body;
}

TEST(CsgRegionGridTest, given_theMethods_when_marchingWithRegions_then_theHitsAreTheSame)
{
    // 1. Arrange
    const RaymarchingMethod methods[4] = {RaymarchingMethod::SPHERE_TRACING, RaymarchingMethod::PLANAR_SPHERE_TRACING,
        RaymarchingMethod::SEGMENT_TRACING, RaymarchingMethod::UNBOUNDING_SPHERES};
    SimpleScene scene;
    CsgBody* body = newMixedSolid();
    body->setPosition(Vector3Dd(0.3, -0.2, 0.1));
    body->setScale(Vector3Dd(1.2, 0.9, 1));
    scene.addBody(body);
    PreparedSimpleScene prepared(scene.getSimpleBodies());
    for ( int m = 0; m < 4; m++ ) {
        SCOPED_TRACE(m);
        RaymarchingConfiguration configuration;
        configuration.setMethod(methods[m]);
        configuration.setClarityProportion(1e-6);
        const RaymarchingIntersector marcher(prepared, configuration);
        java::ArrayList<Ray> rays;
        java::ArrayList<double> expected; // -1 without a hit
        java::Random random(21);
        for ( int i = 0; i < 3000; i++ ) {
            const Vector3Dd origin = randomPoint(random, 1).normalized().multiply(i % 6 == 0 ? 0.4 : 5);
            rays.add(Ray(origin, randomPoint(random, 1).subtract(origin).normalized()));
        }
        int hits = 0;
        for ( int regionLevels = 0; regionLevels <= CsgRegionGrid::MAXIMUM_LEVELS; regionLevels += 3 ) {
            body->prepareSignedDistance(regionLevels);
            for ( long int i = 0; i < rays.size(); i++ ) {
                RayQueryWorkspace workspace;
                RayHit hit;

                // 2. Act
                const bool isHit = marcher.closestHit(rays.get(i), 1e-6, &hit, nullptr, &workspace);
                const double distance = isHit ? hit.getHitDistance() : -1;

                // 3. Assert
                if ( regionLevels == 0 ) {
                    expected.add(distance);
                    hits += isHit ? 1 : 0;
                }
                else {
                    ASSERT_NEAR(distance, expected.get(i), 2e-4) << i;
                }
            }
        }
        EXPECT_GT(hits, 300);
    }
}
