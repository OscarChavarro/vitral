#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/Voxelization.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitor.h"

// Voxelization of a mesh in volumes with equal and different sizes.
static const double HEIGHT = 0.1;
static const double SLOPE = 0.8;

// Quadrilateral z = HEIGHT + SLOPE*x, for x and y from -0.9 to 0.9
static void buildSlopedSquare(TriangleMesh &mesh) {
    static const double X[4] = {-0.9, 0.9, 0.9, -0.9};
    static const double Y[4] = {-0.9, -0.9, 0.9, 0.9};
    static const int INDEXES[6] = {0, 1, 2, 0, 2, 3};
    mesh.initVertexPositionsArray(4);
    for ( int i = 0; i < 4; i++ ) {
        mesh.getVertexPositions().set(3*i, X[i]);
        mesh.getVertexPositions().set(3*i+1, Y[i]);
        mesh.getVertexPositions().set(3*i+2, HEIGHT + SLOPE*X[i]);
    }
    mesh.initTriangleArrays(2);
    for ( int j = 0; j < 6; j++ ) {
        mesh.getTriangleIndexes().set(j, INDEXES[j]);
    }
}

static int countMissedVoxels(int nx, int ny, int nz) {
    TriangleMesh mesh;
    buildSlopedSquare(mesh);
    VoxelVolume volume;
    volume.init(nx, ny, nz);
    Voxelization::doVoxelization(mesh, volume, Matrix4x4d::identityMatrix(), nullptr);
    int missed = 0;
    for ( int i = 0; i < 100; i++ ) {
        for ( int j = 0; j < 100; j++ ) {
            const double x = -0.89 + 0.0178*i;
            const double y = -0.89 + 0.0178*j;
            if ( volume.getVoxelAtPosition(x, y, HEIGHT + SLOPE*x) == 0 ) {
                missed++;
            }
        }
    }
    return missed;
}

TEST(VoxelizationTest, FillsEveryVoxelCrossedByTheMesh) {
    // 1. Arrange
    static const int SIZES[4][3] = {{16, 16, 16}, {32, 32, 3}, {3, 32, 32}, {32, 3, 32}};

    for ( int i = 0; i < 4; i++ ) {
        // Action
        const int missed = countMissedVoxels(SIZES[i][0], SIZES[i][1], SIZES[i][2]);

        // Assert
        EXPECT_EQ(0, missed);
    }
}

static int countFilled(const VoxelVolume &volume) {
    int count = 0;
    for ( int x = 0; x < volume.getXSize(); x++ ) {
        for ( int y = 0; y < volume.getYSize(); y++ ) {
            for ( int z = 0; z < volume.getZSize(); z++ ) {
                if ( volume.getVoxel(x, y, z) != 0 ) {
                    count++;
                }
            }
        }
    }
    return count;
}

// Quadrilateral z = height + slope*x, for x and y from -0.9 to 0.9
static void buildSquare(TriangleMesh &mesh, double height, double slope) {
    buildSlopedSquare(mesh);
    for ( int i = 0; i < 4; i++ ) {
        mesh.getVertexPositions().set(3*i+2, height + slope*mesh.getVertexPositions().get(3*i));
    }
}

// Every voxel which contains a point of the surface has to be filled
static void expectCoversSurface(const VoxelVolume &volume, double height, double slope) {
    int missed = 0;
    for ( double x = -0.89; x < 0.9; x += 0.0173 ) {
        for ( double y = -0.89; y < 0.9; y += 0.0173 ) {
            if ( volume.getVoxelAtPosition(x, y, height + slope*x) != 255 ) {
                missed++;
            }
        }
    }
    EXPECT_EQ(0, missed);
}

TEST(VoxelizationTest, given_aSphere_when_voxelized_then_theFilledVoxelsAreTheOnesInside) {
    // 1. Arrange
    const int n = 20;
    const double tolerance = 1.0/n;
    VoxelVolume volume;
    volume.init(n, n, n);
    Sphere sphere(0.5);

    // Action
    Voxelization::doVoxelization(sphere, volume, Matrix4x4d::identityMatrix(), nullptr);

    // Assert
    int wrong = 0;
    for ( int x = 0; x < n; x++ ) {
        for ( int y = 0; y < n; y++ ) {
            for ( int z = 0; z < n; z++ ) {
                const double distance = volume.getVoxelPosition(x, y, z).length();
                if ( std::fabs(distance - 0.5 - tolerance) > 1e-9 &&
                     (volume.getVoxel(x, y, z) != 0) != (distance < 0.5 + tolerance) ) {
                    wrong++;
                }
            }
        }
    }
    EXPECT_EQ(0, wrong);
    EXPECT_GT(countFilled(volume), 0);
}

TEST(VoxelizationTest, given_aTransformation_when_voxelized_then_itGoesFromTheVolumeToTheGeometry) {
    // 1. Arrange
    // The volume covers the cube of side 8 around the center
    const Matrix4x4d volumeToGeometry = Matrix4x4d().translation(Vector3Dd(10, 20, 30))
        .multiply(Matrix4x4d().scale(4, 4, 4));
    TriangleMesh mesh;
    buildSquare(mesh, 0.21, 0.5);
    java::ArrayList<double> &positions = mesh.getVertexPositions();
    for ( int i = 0; i < positions.size(); i += 3 ) {
        const Vector3Dd p = volumeToGeometry.multiply(
            Vector3Dd(positions.get(i), positions.get(i+1), positions.get(i+2)));
        positions.set(i, p.x());
        positions.set(i+1, p.y());
        positions.set(i+2, p.z());
    }
    VoxelVolume volume;
    volume.init(16, 16, 16);

    // Action
    Voxelization::doVoxelization(mesh, volume, volumeToGeometry, nullptr);

    // Assert
    expectCoversSurface(volume, 0.21, 0.5);
}

TEST(VoxelizationTest, given_aHorizontalSquare_when_voxelized_then_fillsOnlyItsLayer) {
    // 1. Arrange
    TriangleMesh mesh;
    buildSquare(mesh, 0.5, 0);
    VoxelVolume volume;
    volume.init(10, 10, 10);

    // Action
    Voxelization::doVoxelization(mesh, volume, Matrix4x4d::identityMatrix(), nullptr);

    // Assert
    EXPECT_EQ(100, countFilled(volume));
    EXPECT_EQ(255, volume.getVoxel(5, 5, volume.getNearestKFromZ(0.5)));
}

TEST(VoxelizationTest, given_aGroupOfMeshes_when_voxelized_then_allOfThemAreFilled) {
    // 1. Arrange
    TriangleMesh low;
    TriangleMesh high;
    buildSquare(low, -0.5, 0);
    buildSquare(high, 0.5, 0);
    TriangleMeshGroup group;
    group.addMesh(low);
    group.addMesh(high);
    VoxelVolume volume;
    volume.init(10, 10, 10);

    // Action
    Voxelization::doVoxelization(group, volume, Matrix4x4d::identityMatrix(), nullptr);

    // Assert
    EXPECT_EQ(200, countFilled(volume));
}

TEST(VoxelizationTest, given_aFunctionalSurface_when_voxelized_then_followsItsFunction) {
    // 1. Arrange
    FunctionalExplicitSurface surface("0.5*x");
    surface.setBounds(-1, -1, -1, 1, 1, 1);
    VoxelVolume volume;
    volume.init(16, 16, 16);

    // Action
    Voxelization::doVoxelization(surface, volume, Matrix4x4d::identityMatrix(), nullptr);

    // Assert
    expectCoversSurface(volume, 0, 0.5);
}

namespace {

class RecordingMonitor : public ProgressMonitor {
public:
    java::String calls;
    double last;

    RecordingMonitor() : last(0) {}
    void begin() override { calls += "begin "; }
    void end() override { calls += "end"; }
    void update(double, double maxValue, double currentValue) override {
        EXPECT_GE(currentValue, last);
        EXPECT_LE(currentValue, maxValue);
        last = currentValue;
    }
    double getCurrentPercent() override { return last; }
};

}

TEST(VoxelizationTest, given_aMonitor_when_aSolidIsVoxelized_then_itsProgressIsReported) {
    // 1. Arrange
    RecordingMonitor monitor;
    Sphere sphere(0.5);
    VoxelVolume volume;
    volume.init(6, 4, 2);

    // Action
    Voxelization::doVoxelization(sphere, volume, Matrix4x4d::identityMatrix(), &monitor);

    // Assert
    EXPECT_STREQ("begin end", monitor.calls.c_str());
    EXPECT_NEAR(20, monitor.last, 1e-9);
}
