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
#include "vsdk/toolkit/environment/geometry/volume/VoxelCellSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelDistanceField.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"

static Vector3Dd randomPoint(java::Random& random, double halfSide)
{
    const double x = halfSide * (2 * random.nextDouble() - 1);
    const double y = halfSide * (2 * random.nextDouble() - 1);
    return Vector3Dd(x, y, halfSide * (2 * random.nextDouble() - 1));
}

static void fillBall(VoxelVolume& volume, int size, double radius)
{
    volume.init(size, size, size);
    for ( int z = 0; z < size; z++ ) {
        for ( int y = 0; y < size; y++ ) {
            for ( int x = 0; x < size; x++ ) {
                volume.putVoxel(x, y, z, volume.getVoxelPosition(x, y, z).length() < radius ? (char)-1 : 0);
            }
        }
    }
    volume.prepareSignedDistance();
}

static double interpolate(const double* corners, const Vector3Dd& p)
{
    double sum = 0;
    for ( int i = 0; i < 8; i++ ) {
        sum += corners[i] * ((i & 1) != 0 ? p.x() : 1 - p.x()) * ((i & 2) != 0 ? p.y() : 1 - p.y()) *
            ((i & 4) != 0 ? p.z() : 1 - p.z());
    }
    return sum;
}

TEST(VoxelCrossingTest, given_randomCells_when_crossingThem_then_itIsTheFirstZeroOfTheTrilinearFunction)
{
    // 1. Arrange: also rays along an axis or in a plane, where the terms of higher degree are zero
    java::Random random(3);
    int crossings = 0;
    int bad = 0;
    for ( int i = 0; i < 20000; i++ ) {
        double corners[8];
        for ( int k = 0; k < 8; k++ ) {
            corners[k] = 2 * random.nextDouble() - 1;
        }
        const VoxelCellSurface cell(corners);
        const Vector3Dd origin = randomPoint(random, 0.5).add(Vector3Dd(0.5, 0.5, 0.5));
        Vector3Dd direction = randomPoint(random, 1);
        direction = Vector3Dd(i % 3 == 0 ? 0 : direction.x(), i % 5 == 0 ? 0 : direction.y(), direction.z());
        const double first = interpolate(corners, origin);
        const double length = random.nextDouble();

        // Action
        const double t = cell.firstCrossing(origin, direction, length, first < 0);

        // Assert
        const double end = java::Math::min(t, length);
        bad += java::Math::abs(cell.evaluate(origin) - first) > 1e-14 ? 1 : 0;
        bad += t <= length && java::Math::abs(interpolate(corners, origin.add(direction.multiply(t)))) > 1e-13 ? 1 : 0;
        for ( int k = 0; k < 100; k++ ) {
            const double value = interpolate(corners, origin.add(direction.multiply(0.999999 * end * k / 100)));
            bad += (value < 0) != (first < 0) && java::Math::abs(value) > 1e-12 ? 1 : 0;
        }
        crossings += t <= length ? 1 : 0;
        EXPECT_EQ(0, cell.firstCrossing(origin, direction, length, !(first < 0))); // Lost before this cell
    }
    EXPECT_EQ(0, bad);
    EXPECT_GT(crossings, 2000);
}

TEST(VoxelCrossingTest, given_randomVolumes_when_crossingThem_then_theSideDoesNotChangeBefore)
{
    // 1. Arrange
    java::Random random(21);
    const int sizes[3][3] = {{6, 5, 7}, {9, 3, 4}, {16, 16, 16}};
    for ( int v = 0; v < 3; v++ ) {
        SCOPED_TRACE(v);
        VoxelVolume volume;
        volume.init(sizes[v][0], sizes[v][1], sizes[v][2]);
        for ( int z = 0; z < sizes[v][2]; z++ ) {
            for ( int y = 0; y < sizes[v][1]; y++ ) {
                for ( int x = 0; x < sizes[v][0]; x++ ) {
                    volume.putVoxel(x, y, z, random.nextDouble() < 0.15 * (v + 1) ? (char)-1 : 0);
                }
            }
        }
        volume.prepareSignedDistance();
        const VoxelDistanceField& field = *volume.getVoxelDistanceField();
        int bad = 0;
        int fromInside = 0;
        int misses = 0;
        for ( int i = 0; i < 3000; i++ ) {
            const Vector3Dd origin = randomPoint(random, 1);
            const Vector3Dd direction = i % 7 == 0 ? Vector3Dd(0, 0, 0.7) : randomPoint(random, 1);
            const bool inside = field.fieldAt(origin) < 0;
            int cells;
            double lastT;

            // Action
            const double t = field.firstCrossing(origin, direction, 0, 20, inside, 1000, cells, lastT);

            // Assert
            const bool found = java::Double::isFinite(t);
            fromInside += inside ? 1 : 0;
            misses += found ? 0 : 1;
            bad += java::Double::isFinite(lastT) || (inside && !found) ? 1 : 0;
            bad += found && java::Math::abs(field.fieldAt(origin.add(direction.multiply(t)))) > 1e-12 ? 1 : 0;
            for ( int k = 0; k < 300; k++ ) {
                const double value = field.fieldAt(origin.add(direction.multiply((found ? t : 20.0) * k / 300)));
                bad += (value < 0) != inside && java::Math::abs(value) > 1e-12 ? 1 : 0;
            }
        }
        EXPECT_EQ(0, bad);
        EXPECT_GT(fromInside, 100);
        EXPECT_GT(misses, 100);
    }
}

TEST(VoxelCrossingTest, given_volume_when_theCellsAreLimited_then_theEndIsReported)
{
    VoxelVolume volume;
    fillBall(volume, 32, 0.4);
    int cells;
    double lastT;
    const double t = volume.getVoxelDistanceField()->firstCrossing(
        Vector3Dd(-1, 0.38, 0), Vector3Dd(1, 0, 0), 0, 5, false, 2, cells, lastT);
    EXPECT_FALSE(java::Double::isFinite(t));
    EXPECT_EQ(2, cells);
    EXPECT_GT(lastT, 0);
    EXPECT_LT(lastT, 1);
}

TEST(VoxelCrossingTest, given_ball_when_askingNormals_then_theyAreContinuousAcrossTheCells)
{
    // 1. Arrange
    VoxelVolume volume;
    fillBall(volume, 24, 0.8);
    const VoxelDistanceField& field = *volume.getVoxelDistanceField();
    java::Random random(6);
    double largestJump = 0;
    double largestGradientJump = 0;
    double error = 0;
    double gradientError = 0;
    for ( int i = 0; i < 2000; i++ ) {
        // A point of a face between two cells: the samples are half a voxel from the faces of the voxels
        const Vector3Dd p = randomPoint(random, 1).normalized().multiply(0.8);
        const Vector3Dd onFace(java::Math::floor(p.x() * 12) / 12 + 1.0 / 24, p.y(), p.z());
        const Vector3Dd step(1e-9, 0, 0);

        // Action
        const Vector3Dd before = field.normalAt(onFace.subtract(step));
        const Vector3Dd after = field.normalAt(onFace.add(step));

        // Assert
        largestJump = java::Math::max(largestJump, before.subtract(after).length());
        largestGradientJump = java::Math::max(largestGradientJump, field.gradientAt(onFace.subtract(step))
            .normalized().subtract(field.gradientAt(onFace.add(step)).normalized()).length());
        EXPECT_NEAR(1, before.length(), 1e-12);
        error += before.subtract(onFace.normalized()).length();
        gradientError += field.gradientAt(onFace.add(step)).normalized().subtract(onFace.normalized()).length();
    }
    EXPECT_LT(largestJump, 1e-6);
    EXPECT_GT(largestGradientJump, 0.1);
    EXPECT_LT(error, gradientError);
}

TEST(VoxelCrossingTest, given_placedVolume_when_marching_then_hitsAreThoseOfSphereTracingInFewerSteps)
{
    // 1. Arrange
    VoxelVolume* volume = new VoxelVolume();
    fillBall(*volume, 40, 0.9);
    SimpleBody* body = new SimpleBody();
    body->setGeometry(volume);
    body->setRotation(Matrix4x4d().eulerAnglesRotation(0.4, -0.7, 1.1));
    body->setScale(Vector3Dd(0.8, 1.2, 1));
    SimpleScene scene;
    scene.addBody(body);
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    RaymarchingConfiguration configuration;
    configuration.setMethod(RaymarchingMethod::SPHERE_TRACING);
    const RaymarchingIntersector spheres(prepared, configuration);
    configuration.setMethod(RaymarchingMethod::ANALYTIC_VOXELS);
    const RaymarchingIntersector cells(prepared, configuration);
    RayQueryWorkspace sphereWork;
    RayQueryWorkspace cellWork;
    RayHit expected(RayHit::DETAIL_NONE, false);
    RayHit hit(RayHit::DETAIL_NONE, false);
    RayHit scratch(RayHit::DETAIL_NONE, false);
    java::Random random(8);
    int different = 0;
    int hits = 0;
    for ( int i = 0; i < 2000; i++ ) {
        const Vector3Dd origin = randomPoint(random, 1).normalized().multiply(i % 4 == 0 ? 0.3 : 4);
        const Ray ray(origin, randomPoint(random, 1.1).subtract(origin));

        // Action
        const bool isHit = cells.closestHit(ray, VSDK::EPSILON, &hit, &scratch, &cellWork);

        // Assert
        const bool isExpected = spheres.closestHit(ray, VSDK::EPSILON, &expected, &scratch, &sphereWork);
        hits += isHit ? 1 : 0;
        different += isHit != isExpected ||
            (isHit && java::Math::abs(hit.getHitDistance() - expected.getHitDistance()) > 1e-4) ? 1 : 0;
    }
    EXPECT_LE(different, 3); // Sphere tracing stops before the surface in a ray almost tangent
    EXPECT_GT(hits, 500);
    EXPECT_LT(2 * cellWork.getRaymarchingStatistics().getSteps(), sphereWork.getRaymarchingStatistics().getSteps());
    std::printf("steps: %lld spheres, %lld cells\n", sphereWork.getRaymarchingStatistics().getSteps(),
        cellWork.getRaymarchingStatistics().getSteps());
}
