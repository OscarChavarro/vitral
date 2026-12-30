#include <initializer_list>
#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/validation/_PolyhedralBoundedSolidFaceValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"

// C++ counterpart of Java's `_PolyhedralBoundedSolidFaceValidatorTest`.
typedef _PolyhedralBoundedSolidFaceValidator Validator;
typedef PolyhedralBoundedSolidEulerOperators Euler;

/** Lamina with the given contour, which is that of its face 1 */
static SolidPtr createLamina(std::initializer_list<Vector3Dd> contour)
{
    SolidPtr solid(new PolyhedralBoundedSolid());
    const Vector3Dd* p = contour.begin();
    int n = (int)contour.size();
    Euler::mvfs(solid.get(), p[0], 1, 1);
    for ( int i = 1; i < n; i++ ) {
        Euler::smev(solid.get(), 1, i, i + 1, p[i]);
    }
    Euler::mef(solid.get(), 1, 1, n, n - 1, 1, 2, 2);
    return solid;
}

TEST(_PolyhedralBoundedSolidFaceValidatorTest, given_theFacesOfABox_when_validated_then_areRight)
{
    // 1. Arrange
    SolidPtr solid(Box(1, 2, 3).exportToPolyhedralBoundedSolid());
    double area = 0;

    for ( int i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);

        // Action
        area += Validator::faceArea(face);
        bool degenerate = Validator::isSurfaceDegenerate(face);

        // Assert
        EXPECT_FALSE(degenerate) << "face " << i;
    }
    EXPECT_NEAR(22, area, 1e-9);
}

TEST(_PolyhedralBoundedSolidFaceValidatorTest, given_aWarpedFace_when_validated_then_isDegenerate)
{
    // 1. Arrange
    SolidPtr solid = createLamina({ Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0),
        Vector3Dd(1, 1, 0.5), Vector3Dd(0, 1, 0) });

    // Action
    bool degenerate = Validator::isSurfaceDegenerate(solid->findFace(1));

    // Assert
    EXPECT_TRUE(degenerate);
}

TEST(_PolyhedralBoundedSolidFaceValidatorTest, given_aFaceWithoutArea_when_validated_then_isDegenerate)
{
    // 1. Arrange
    SolidPtr solid = createLamina({ Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0),
        Vector3Dd(2, 0, 0) });

    // Action
    bool degenerate = Validator::isSurfaceDegenerate(solid->findFace(1));

    // Assert
    EXPECT_TRUE(degenerate);
}

/**
Square with a notch which goes from the top side to the given height over
the bottom side
*/
TEST(_PolyhedralBoundedSolidFaceValidatorTest, given_aNotchNearTheOppositeSide_when_validated_then_isDegenerateIfTheyTouch)
{
    const struct { double gap; bool expected; } samples[] = {
        { 0.5, false }, { 0.01, false }, { 0.0000001, true } };
    for ( const auto& sample : samples ) {
        // 1. Arrange
        SolidPtr solid = createLamina({ Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0),
            Vector3Dd(1, 1, 0), Vector3Dd(0.7, 1, 0),
            Vector3Dd(0.5, sample.gap, 0), Vector3Dd(0.3, 1, 0),
            Vector3Dd(0, 1, 0) });

        // Action
        bool degenerate = Validator::isSurfaceDegenerate(solid->findFace(1));

        // Assert
        EXPECT_EQ(sample.expected, degenerate) << "gap " << sample.gap;
    }
}

// A square of side 2 with the points (1,0) and (2,1) twice: the edges without
// length are far from each other, and touch only their neighbours
TEST(_PolyhedralBoundedSolidFaceValidatorTest, given_edgesWithoutLength_when_validated_then_onlyTheirDistanceToTheOthersMatters)
{
    // 1. Arrange
    SolidPtr solid = createLamina({ Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0),
        Vector3Dd(1, 0, 0), Vector3Dd(2, 0, 0), Vector3Dd(2, 1, 0),
        Vector3Dd(2, 1, 0), Vector3Dd(2, 2, 0), Vector3Dd(0, 2, 0) });
    _PolyhedralBoundedSolidFace* face = solid->findFace(1);
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forFace(face);

    // Action
    bool isClose = Validator::hasCloseNonAdjacentEdges(face, context);

    // Assert
    EXPECT_FALSE(isClose);
    EXPECT_NEAR(4, Validator::faceArea(face), 1e-9);
}
