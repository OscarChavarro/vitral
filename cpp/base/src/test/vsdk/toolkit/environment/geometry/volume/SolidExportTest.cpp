#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>
#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobComponent.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/BrepMeasures.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Boundary representations exported by the solids: they are valid, their faces
look outwards and they have the volume and the box of the solid.
C++ counterpart of Java's `SolidExportTest`.
*/
namespace {

typedef std::unique_ptr<PolyhedralBoundedSolid> SolidPtr;
typedef PolyhedralBoundedSolidValidationEngine Engine;

/// Each case has its exact volume, the relative error allowed and the solid
struct Case {
    const char* name;
    double volume;
    double error;
    std::function<PolyhedralBoundedSolid*()> exporter;
    double minMax[6];
};

void PrintTo(const Case& solidCase, std::ostream* out)
{
    *out << solidCase.name;
}

PolyhedralBoundedSolid* exportPrism(bool clockwise)
{
    std::vector<Vector2Dd> corners = { Vector2Dd(0, 0), Vector2Dd(2, 0),
        Vector2Dd(2, 2), Vector2Dd(1, 0.7), Vector2Dd(0, 2) };
    if ( clockwise ) {
        std::reverse(corners.begin(), corners.end());
    }
    java::ArrayList<Vector2Dd> base;
    for ( const Vector2Dd& corner : corners ) {
        base.add(corner);
    }
    return Prism(base, 1.5).exportToPolyhedralBoundedSolid();
}

/** The height field h = 1 + x/4 in the box [0,4]x[-1,3]x[0,4]. */
PolyhedralBoundedSolid* exportWedge()
{
    HeightFieldSolid solid(5, 5, Vector3Dd(0, -1, 0), Vector3Dd(4, 3, 4));
    for ( long z = 0; z < 5; z++ ) {
        for ( long x = 0; x < 5; x++ ) {
            solid.setHeight(x, z, 1 + 0.25*x);
        }
    }
    solid.updateBlocks();
    return solid.exportToPolyhedralBoundedSolid();
}

const double PI = java::Math::PI;

const Case CASES[] = {
    { "BOX", 6, 1e-12,
        [] { return Box(1, 2, 3).exportToPolyhedralBoundedSolid(); },
        { -0.5, -1, -1.5, 0.5, 1, 1.5 } },
    { "BOX_WITH_CORNERS", 3, 1e-12,
        [] { return Box(Vector3Dd(0.2, -1, 0.5), Vector3Dd(1.2, 1, 2))
            .exportToPolyhedralBoundedSolid(); },
        { 0.2, -1, 0.5, 1.2, 1, 2 } },
    { "SPHERE", 4*PI/3, 0.01,
        [] { return Sphere(1).exportToPolyhedralBoundedSolid(60, 30); },
        { -1, -1, -1, 1, 1, 1 } },
    { "TORUS", 2*PI*PI*1.5*0.25, 0.01,
        [] { return Torus(1.5, 0.5).exportToPolyhedralBoundedSolid(80, 40); },
        { -2, -2, -0.5, 2, 2, 0.5 } },
    { "DEFAULT_TORUS", 2*PI*PI*1.5*0.25, 0.06,
        [] { return Torus(1.5, 0.5).exportToPolyhedralBoundedSolid(); },
        { -2, -2, -0.5, 2, 2, 0.5 } },
    { "TUBE", PI*0.75*2, 0.01,
        [] { return Tube(0.5, 1, 2).exportToPolyhedralBoundedSolid(); },
        { -1, -1, 0, 1, 1, 2 } },
    { "CONCAVE_PRISM", 2.7*1.5, 1e-9, [] { return exportPrism(false); },
        { 0, 0, 0, 2, 2, 1.5 } },
    { "CLOCKWISE_PRISM", 2.7*1.5, 1e-9, [] { return exportPrism(true); },
        { 0, 0, 0, 2, 2, 1.5 } },
    { "HALF_SPACE", 2*2*3, 1e-12,
        [] { return PlanarHalfSpace(0, 0, -2, 1)
            .exportToPolyhedralBoundedSolid(1, 3); },
        { -1, -1, 0.5, 1, 1, 3.5 } },
    { "ELLIPSOID", 4*PI/3/2, 0.03,
        [] { return QuadricSurface(Vector3Dd(1, 4, 1), Vector3Dd(), Vector3Dd(),
            -1).exportToPolyhedralBoundedSolid(24); },
        { -1, -0.5, -1, 1, 0.5, 1 } },
    { "WEDGE", 16*2.5, 1e-9, exportWedge, { 0, -1, 0, 4, 2, 4 } }
};

class SolidExportCasesTest : public ::testing::TestWithParam<Case>
{
};

}

TEST_P(SolidExportCasesTest, given_aSolid_when_exported_then_isValidWithItsVolumeAndItsBox)
{
    // 1. Arrange
    const Case& solidCase = GetParam();

    // Action
    SolidPtr solid(solidCase.exporter());

    // Assert
    EXPECT_TRUE(Engine::validateStrict(solid.get()));
    BrepMeasures measures(solid.get());
    EXPECT_NEAR(solidCase.volume, measures.volume, solidCase.error*solidCase.volume);
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_NEAR(solidCase.minMax[i], measures.minMax[i], 0.03) << "bound " << i;
    }
}

INSTANTIATE_TEST_SUITE_P(SolidExportTest, SolidExportCasesTest,
    ::testing::ValuesIn(CASES),
    [](const ::testing::TestParamInfo<Case>& info) {
        return std::string(info.param.name);
    });

TEST(SolidExportTest, given_aVoxelizedSphere_when_exported_then_theVolumeIsNearThatOfItsVoxels)
{
    // 1. Arrange
    VoxelVolume volume;
    volume.init(40, 40, 40);
    int filled = 0;
    for ( int x = 0; x < 40; x++ ) {
        for ( int y = 0; y < 40; y++ ) {
            for ( int z = 0; z < 40; z++ ) {
                if ( volume.getVoxelPosition(x, y, z).length() < 0.7 ) {
                    volume.putVoxel(x, y, z, (char)255);
                    filled++;
                }
            }
        }
    }
    double expected = filled*std::pow(2/40.0, 3);

    // Action
    // The default export has at most 32 samples along each axis
    SolidPtr byDefault(volume.exportToPolyhedralBoundedSolid());
    SolidPtr coarse(volume.exportToPolyhedralBoundedSolid(4));

    // Assert
    EXPECT_TRUE(Engine::validateIntermediate(byDefault.get(), false));
    EXPECT_NEAR(expected, BrepMeasures(byDefault.get()).volume, 0.1*expected);
    EXPECT_NEAR(expected, BrepMeasures(coarse.get()).volume, 0.2*expected);
    EXPECT_LT(coarse->getPolygonsList().size(), byDefault->getPolygonsList().size());
    EXPECT_EQ(nullptr, VoxelVolume().exportToPolyhedralBoundedSolid(0));
}

TEST(SolidExportTest, given_implicitSolids_when_exported_then_theVerticesAreOnTheirSurface)
{
    // 1. Arrange
    BlobSolid blob(0.5, false);
    blob.addComponent(BlobComponent(Vector3Dd(0, 0, 0), 1, 1));
    blob.addComponent(BlobComponent(Vector3Dd(0.8, 0, 0), 1, 1));

    // Action
    SolidPtr solid(blob.exportToPolyhedralBoundedSolid());

    // Assert
    EXPECT_GT(BrepMeasures(solid.get()).volume, 0);
    for ( int i = 0; i < solid->getVerticesList().size(); i++ ) {
        EXPECT_NEAR(0, blob.evaluateField(
            solid->getVerticesList().get(i)->getPosition()), 0.05);
    }
}
