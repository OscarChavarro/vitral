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
#include "vsdk/toolkit/environment/geometry/geometricProcessing/Voxelization.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelDistanceField.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"

static void fillAtRandom(VoxelVolume& volume, java::Random& random, double proportion)
{
    for ( int z = 0; z < volume.getZSize(); z++ ) {
        for ( int y = 0; y < volume.getYSize(); y++ ) {
            for ( int x = 0; x < volume.getXSize(); x++ ) {
                volume.putVoxel(x, y, z, random.nextDouble() < proportion ? (char)-1 : 0);
            }
        }
    }
}

static Vector3Dd randomPoint(java::Random& random, double halfSide)
{
    const double x = halfSide * (2 * random.nextDouble() - 1);
    const double y = halfSide * (2 * random.nextDouble() - 1);
    return Vector3Dd(x, y, halfSide * (2 * random.nextDouble() - 1));
}

/** The distance between the voxel centers of different kind, by comparing all of them */
static double searchNearest(const VoxelVolume& volume, int x, int y, int z)
{
    const bool filled = volume.isFilled(x, y, z);
    const Vector3Dd center = volume.getVoxelPosition(x, y, z);
    double nearest = java::Double::POSITIVE_INFINITY;
    for ( int k = -1; k <= volume.getZSize(); k++ ) {
        for ( int j = -1; j <= volume.getYSize(); j++ ) {
            for ( int i = -1; i <= volume.getXSize(); i++ ) {
                if ( volume.isFilled(i, j, k) != filled ) {
                    nearest = java::Math::min(nearest, volume.getVoxelPosition(i, j, k).subtract(center).length());
                }
            }
        }
    }
    return nearest;
}

TEST(VoxelDistanceFieldTest, given_randomVolumes_when_transforming_then_samplesAreTheExactDistances)
{
    // 1. Arrange: also with voxels that are not cubes
    const int sizes[3][3] = {{7, 7, 7}, {5, 9, 4}, {12, 3, 6}};
    java::Random random(11);
    for ( int v = 0; v < 3; v++ ) {
        VoxelVolume volume;
        volume.init(sizes[v][0], sizes[v][1], sizes[v][2]);
        fillAtRandom(volume, random, 0.1 + 0.4 * v);
        const double half = 1.0 / java::Math::max(sizes[v][0], java::Math::max(sizes[v][1], sizes[v][2]));

        // Action
        const VoxelDistanceField field(volume);

        // Assert
        for ( int z = 0; z < volume.getZSize(); z++ ) {
            for ( int y = 0; y < volume.getYSize(); y++ ) {
                for ( int x = 0; x < volume.getXSize(); x++ ) {
                    const double nearest = searchNearest(volume, x, y, z) - half;
                    EXPECT_NEAR(volume.isFilled(x, y, z) ? -nearest : nearest,
                        field.fieldAt(volume.getVoxelPosition(x, y, z)), 1e-6);
                }
            }
        }
    }
}

TEST(VoxelDistanceFieldTest, given_randomVolume_when_askingDistances_then_theyAreBoundsWithTheSlopeOfADistance)
{
    // 1. Arrange
    VoxelVolume volume;
    java::Random random(12);
    volume.init(8, 6, 7);
    fillAtRandom(volume, random, 0.3);
    volume.prepareSignedDistance();
    const VoxelDistanceField field(volume);
    int crossings = 0;

    for ( int i = 0; i < 20000; i++ ) {
        const Vector3Dd p = randomPoint(random, i % 2 == 0 ? 1.1 : 3);
        const Vector3Dd q = p.add(randomPoint(random, i % 3 == 0 ? 0.05 : 1));

        // Action
        const double a = volume.signedDistance(p);
        const double b = volume.signedDistance(q);

        // Assert: it changes less than the points, so the surface is not nearer than it says
        ASSERT_LE(java::Math::abs(a - b), p.subtract(q).length() * (1 + 1e-6) + 1e-9) << i;
        ASSERT_EQ(field.fieldAt(p) < 0, a < 0);
        if ( a < 0 ) {
            ASSERT_LE(java::Math::max(java::Math::abs(p.x()), java::Math::max(java::Math::abs(p.y()),
                java::Math::abs(p.z()))), 1.0); // The surface is inside the bounds of the volume
        }
        crossings += (a < 0) != (b < 0) ? 1 : 0;
    }
    EXPECT_GT(crossings, 1000);
    EXPECT_LE(field.getLipschitzConstant(), 2.0);
}

TEST(VoxelDistanceFieldTest, given_field_when_askingTheGradient_then_itIsTheSlopeInsideEachCell)
{
    // 1. Arrange
    VoxelVolume volume;
    java::Random random(13);
    volume.init(6, 6, 6);
    fillAtRandom(volume, random, 0.4);
    const VoxelDistanceField field(volume);
    const double e = 1e-5;

    for ( int i = 0; i < 500; i++ ) {
        // Action: at the central part of a cell
        const Vector3Dd corner = volume.getVoxelPosition(random.nextInt(5), random.nextInt(5), random.nextInt(5));
        const Vector3Dd p = corner.add(Vector3Dd(0.1, 0.1, 0.1)).add(randomPoint(random, 0.06));
        const Vector3Dd gradient = field.gradientAt(p);

        // Assert
        EXPECT_NEAR((field.fieldAt(p.add(Vector3Dd(e, 0, 0))) - field.fieldAt(p.subtract(Vector3Dd(e, 0, 0)))) / (2 * e),
            gradient.x(), 1e-6);
        EXPECT_NEAR((field.fieldAt(p.add(Vector3Dd(0, e, 0))) - field.fieldAt(p.subtract(Vector3Dd(0, e, 0)))) / (2 * e),
            gradient.y(), 1e-6);
        EXPECT_NEAR((field.fieldAt(p.add(Vector3Dd(0, 0, e))) - field.fieldAt(p.subtract(Vector3Dd(0, 0, e)))) / (2 * e),
            gradient.z(), 1e-6);
    }
}

TEST(VoxelDistanceFieldTest, given_voxelizedSphere_when_thereAreMoreVoxels_then_theSurfaceApproachesTheSphere)
{
    // 1. Arrange: the volume takes the voxels at half a voxel of the sphere as part of it
    double previous = 1;
    for ( int size = 8; size <= 64; size *= 2 ) {
        Sphere sphere(0.7);
        VoxelVolume volume;
        volume.init(size, size, size);
        Voxelization::doVoxelization(sphere, volume, Matrix4x4d().scale(0.7, 0.7, 0.7).multiply(
            Matrix4x4d().scale(1.25, 1.25, 1.25)), nullptr);
        volume.prepareSignedDistance();
        const double scale = 0.7 * 1.25;
        java::Random random(14);
        double largest = 0;

        // Action: the radius where each direction meets the surface
        for ( int i = 0; i < 300; i++ ) {
            const Vector3Dd direction = randomPoint(random, 1).normalized();
            double inside = 0;
            double outside = 1;
            for ( int k = 0; k < 40; k++ ) {
                const double middle = 0.5 * (inside + outside);
                (volume.signedDistance(direction.multiply(middle)) < 0 ? inside : outside) = middle;
            }
            largest = java::Math::max(largest, java::Math::abs(inside * scale - 0.7));
        }

        // Assert: an error of about a voxel
        EXPECT_LT(largest, 1.6 * 2 * scale / size) << size;
        EXPECT_LT(largest, previous);
        previous = largest;
    }
}

TEST(VoxelDistanceFieldTest, given_volume_when_itChanges_then_theDistanceIsUnsupportedUntilPrepared)
{
    // 1. Arrange
    VoxelVolume volume;
    const Vector3Dd center(0, 0, 0);
    const double infinite = java::Double::POSITIVE_INFINITY;
    EXPECT_EQ(SignedDistanceQuality::Unsupported, volume.getSignedDistanceQuality());
    volume.prepareSignedDistance();
    EXPECT_EQ(SignedDistanceQuality::Unsupported, volume.getSignedDistanceQuality()); // It has no voxels
    volume.init(3, 3, 3);
    EXPECT_TRUE(java::Double::isNaN(volume.signedDistance(center)));

    // Action / Assert
    volume.prepareSignedDistance();
    EXPECT_EQ(SignedDistanceQuality::Bound, volume.getSignedDistanceQuality());
    EXPECT_EQ(infinite, volume.signedDistance(center)); // Nothing is filled
    volume.putVoxel(1, 1, 1, 100);
    EXPECT_EQ(SignedDistanceQuality::Unsupported, volume.getSignedDistanceQuality());
    volume.prepareSignedDistance();
    EXPECT_EQ(infinite, volume.signedDistance(center)); // Below the threshold
    volume.setThreshold(50);
    EXPECT_EQ(SignedDistanceQuality::Unsupported, volume.getSignedDistanceQuality());
    volume.prepareSignedDistance();
    EXPECT_LT(volume.signedDistance(center), 0);
    EXPECT_GT(volume.signedDistance(Vector3Dd(0.9, 0, 0)), 0);
    volume.init(2, 2, 2);
    EXPECT_EQ(SignedDistanceQuality::Unsupported, volume.getSignedDistanceQuality());
}

TEST(VoxelDistanceFieldTest, given_placedVolume_when_askingSurfaceData_then_theyAreThoseOfTheDistance)
{
    // 1. Arrange: one voxel is a rounded solid, and the ray goes near its corner
    VoxelVolume* volume = new VoxelVolume();
    volume->init(3, 3, 3);
    volume->putVoxel(1, 1, 1, (char)-1);
    volume->prepareSignedDistance();
    SimpleBody body;
    body.setGeometry(volume);
    body.setPosition(Vector3Dd(5, 0, 0));
    body.setScale(Vector3Dd(3, 3, 3));
    const Vector3Dd direction = Vector3Dd(-1, -1, -1).normalized();
    const Vector3Dd origin = Vector3Dd(5, 0, 0).subtract(direction.multiply(4));
    double t = 0;
    for ( int i = 0; i < 200; i++ ) {
        t += body.signedDistance(origin.add(direction.multiply(t)));
    }
    RayHit hit;
    hit.setRay(Ray(origin, direction, t));

    // Action
    body.doSignedDistanceInformation(Ray(origin, direction, t), t, &hit);

    // Assert: the normal of a corner and not that of a face
    EXPECT_NEAR(0, body.signedDistance(hit.getPoint()), 1e-9);
    EXPECT_NEAR(-1, hit.getNormal().dotProduct(direction), 1e-6);
    EXPECT_NEAR(0, hit.getNormal().dotProduct(hit.getTangent()), 1e-9);
    EXPECT_LT(hit.getPoint().subtract(Vector3Dd(5, 0, 0)).length(), 1.7); // The corner of the voxel is at 1.73
}

TEST(VoxelDistanceFieldTest, given_placedVolume_when_marchingWithEveryMethod_then_hitsAreTheFirstZerosOfTheField)
{
    // 1. Arrange
    VoxelVolume* volume = new VoxelVolume();
    java::Random random(15);
    volume->init(6, 5, 7);
    fillAtRandom(*volume, random, 0.15);
    volume->prepareSignedDistance();
    SimpleBody* body = new SimpleBody();
    body->setGeometry(volume);
    body->setRotation(Matrix4x4d().eulerAnglesRotation(0.4, -0.7, 1.1));
    body->setScale(Vector3Dd(0.8, 1.2, 1));
    SimpleScene scene;
    scene.addBody(body);
    const PreparedSimpleScene prepared(scene.getSimpleBodies());
    RayQueryWorkspace workspace;
    RayHit hit(RayHit::DETAIL_NONE, false);
    RayHit scratch(RayHit::DETAIL_NONE, false);

    for ( int method = 0; method < RaymarchingMethodUtil::COUNT; method++ ) {
        SCOPED_TRACE(method);
        RaymarchingConfiguration configuration;
        configuration.setMethod(static_cast<RaymarchingMethod>(method));
        configuration.setStepSize(0.005);
        const RaymarchingIntersector marcher(prepared, configuration);
        java::Random rays(16);
        int hits = 0;
        int misses = 0;
        int different = 0;

        // Action: against the first change of sign among close points of the ray
        for ( int i = 0; i < 300; i++ ) {
            const Vector3Dd origin = randomPoint(rays, 1).normalized().multiply(4);
            const Ray ray(origin, randomPoint(rays, 0.8).subtract(origin));
            double expected = java::Double::POSITIVE_INFINITY;
            for ( double t = 1.5; t < 6.5 && expected > t; t += 0.002 ) {
                if ( body->signedDistance(origin.add(ray.getDirection().multiply(t))) < 0 ) {
                    expected = t;
                }
            }
            const bool found = marcher.closestHit(ray, VSDK::EPSILON, &hit, &scratch, &workspace);
            hits += found ? 1 : 0;
            misses += found ? 0 : 1;
            different += found != (expected < 7) || (found && java::Math::abs(hit.getHitDistance() - expected) > 0.02) ? 1 : 0;
        }

        // Assert: some rays graze the surface
        EXPECT_LE(different, 6);
        EXPECT_GT(hits, 100);
        EXPECT_GT(misses, 20);
    }
}
