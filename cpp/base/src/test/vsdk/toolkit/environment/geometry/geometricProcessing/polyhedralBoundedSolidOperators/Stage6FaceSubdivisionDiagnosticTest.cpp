#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetFinisher.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/CsgKurlanderBowlFixture.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/*
Stage-6 regression net (doc/plan-csg-boolean-fix-stage6.md): moons 23/28/33/38
(all at z=9.0, one per quadrant) visually showed spurious face subdivisions on
bowl faces far away from the moon imprint, caused by the unguarded vertex snap
in `_PolyhedralBoundedSolidSetIntersector` dragging remote vertices onto
extended face planes. This test takes an OK moon (21) and the four formerly
failing moons, with and without the post-process stage (maximizeFaces +
triangulateNonPlanarFaces), and asserts that no non-planar faces remain, that
finish() never needs to ear-clip, and that the bowl region antipodal to the
moon stays identical to the untouched operand.
C++ counterpart of Java's `Stage6FaceSubdivisionDiagnosticTest`, without the
listings that it prints.
*/
namespace {

typedef PolyhedralBoundedSolidModeler Modeler;

int countNonPlanarFaces(const SolidPtr& solid)
{
    int count = 0;
    for ( int i = 0; i < solid->getPolygonsList().size(); i++ ) {
        if ( !PolyhedralBoundedSolidGeometricValidator::validateFaceIsPlanar(
                 solid->getPolygonsList().get(i)) ) {
            count++;
        }
    }
    return count;
}

/**
Vertices whose cylindrical coordinates fall in the back-region window
(azimuth 20..70 degrees, z 1.0..1.7) where the spurious face subdivisions of
motifs 23/28/33/38 were observed, as sorted lines.
*/
std::vector<std::string> regionVertices(const SolidPtr& solid)
{
    std::vector<std::string> lines;
    for ( int i = 0; i < solid->getVerticesList().size(); i++ ) {
        Vector3Dd p = solid->getVerticesList().get(i)->getPosition();
        double azimuth = java::Math::toDegrees(std::atan2(p.y(), p.x()));
        if ( azimuth >= 20.0 && azimuth <= 70.0 && p.z() >= 1.0 && p.z() <= 1.7 ) {
            char line[200];
            snprintf(line, sizeof(line), "az=%8.3f p=<%.6f, %.6f, %.6f>",
                azimuth, p.x(), p.y(), p.z());
            lines.push_back(line);
        }
    }
    std::sort(lines.begin(), lines.end());
    return lines;
}

}

TEST(Stage6FaceSubdivisionDiagnosticTest, diagnose_faceStructurePerMotif)
{
    const int motifs[] = { 21, 23, 28, 33, 38 };
    for ( int motif : motifs ) {
        for ( bool maximizeResultFaces : { true, false } ) {
            SCOPED_TRACE(motif);

            // 1. Arrange
            SolidPair operands(
                CsgKurlanderBowlFixture::createBowlAndFirstStarOperands(motif));

            // Action
            SolidPtr result = operands.setOp(Modeler::SUBTRACT, maximizeResultFaces);

            // Assert
            ASSERT_NE(nullptr, result);
            EXPECT_EQ(0, _PolyhedralBoundedSolidSetFinisher::getLastTriangulatedFaceCount());
            EXPECT_GT(result->getPolygonsList().size(), 0);
            EXPECT_EQ(0, countNonPlanarFaces(result));
        }
    }
}

TEST(Stage6FaceSubdivisionDiagnosticTest, diagnose_bowlOperandPlanarityResiduals)
{
    // 1. Arrange
    SolidPair operands(CsgKurlanderBowlFixture::createBowlAndFirstStarOperands(23));

    // Action
    int nonPlanar = countNonPlanarFaces(operands.first);

    // Assert
    EXPECT_EQ(0, nonPlanar);
}

TEST(Stage6FaceSubdivisionDiagnosticTest, diagnose_backRegionVertexDisplacement)
{
    // 1. Arrange
    SolidPair reference(CsgKurlanderBowlFixture::createBowlAndFirstStarOperands(23));
    SolidPair operands(CsgKurlanderBowlFixture::createBowlAndFirstStarOperands(23));

    // Action
    SolidPtr result = operands.setOp(Modeler::SUBTRACT, false);

    // Assert
    // The bowl region diametrically opposite the moon imprint must be
    // identical to the untouched bowl operand. Before the stage-6 fix, the
    // Generate vertex snap moved the bowl vertex antipodal to the moon by
    // ~2e-5 onto an extended face plane of the moon cylinder.
    std::vector<std::string> expected = regionVertices(reference.first);
    EXPECT_FALSE(expected.empty());
    EXPECT_EQ(expected, regionVertices(result));
}
