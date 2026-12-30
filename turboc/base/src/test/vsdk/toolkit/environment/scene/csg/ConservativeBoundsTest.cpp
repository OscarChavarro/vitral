#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/AffinePlacementStatus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgSolidBounds.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

/*
Certified containment for the basic solid families (stage F-1). Expected
results come from independent closed-form distances; placed cases are also
checked for soundness by sampling the world tolerance ball in long double.
*/

TEST(ConservativeBoundsTest, PlacedBoundsEncloseExactCornersAndStayExactWhenRepresentable) {
    // 1. Arrange
    GeometryBounds local;
    ASSERT_TRUE(local.setFinite(Vector3Dd(-0.1,-0.3,0.7), Vector3Dd(0.2,0.9,1.3)));
    const Matrix4x4d placement = Matrix4x4d().translation(0.1,-0.7,0.3).multiply(
        Matrix4x4d::identityMatrix().withVal(0,1,0.3).withVal(1,2,-0.7).withVal(2,0,0.1));
    GeometryBounds unit;
    ASSERT_TRUE(unit.setFinite(Vector3Dd(-1,-1,-1), Vector3Dd(1,1,1)));

    // Action
    const GeometryBounds placed = local.transformed(placement);
    const GeometryBounds shifted = unit.transformed(Matrix4x4d().translation(10,0,0).multiply(Matrix4x4d().scale(2,3,1)));

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite, placed.getKind());
    const double lo[3] = {placed.getMinimum().x(), placed.getMinimum().y(), placed.getMinimum().z()};
    const double hi[3] = {placed.getMaximum().x(), placed.getMaximum().y(), placed.getMaximum().z()};
    for (int corner = 0; corner < 8; ++corner) {
        const double p[3] = {corner & 1 ? 0.2 : -0.1, corner & 2 ? 0.9 : -0.3, corner & 4 ? 1.3 : 0.7};
        for (int row = 0; row < 3; ++row) {
            long double value = placement.get(row,3);
            for (int column = 0; column < 3; ++column) value += (long double)placement.get(row,column) * p[column];
            EXPECT_LE((long double)lo[row], value);
            EXPECT_GE((long double)hi[row], value);
        }
    }
    EXPECT_EQ(8, shifted.getMinimum().x());
    EXPECT_EQ(12, shifted.getMaximum().x());
    EXPECT_EQ(-3, shifted.getMinimum().y());
    EXPECT_EQ(3, shifted.getMaximum().y());
}

TEST(ConservativeBoundsTest, IntersectionInflationAndBallExclusionStayConservative) {
    // 1. Arrange
    GeometryBounds a, b, unknown, unbounded, empty;
    ASSERT_TRUE(a.setFinite(Vector3Dd(0,0,0), Vector3Dd(2,2,2)));
    ASSERT_TRUE(b.setFinite(Vector3Dd(1,1,1), Vector3Dd(3,3,3)));
    unbounded.setUnbounded();
    empty.setEmpty();
    GeometryBounds distant;
    ASSERT_TRUE(distant.setFinite(Vector3Dd(5,5,5), Vector3Dd(6,6,6)));

    // Action
    const GeometryBounds both = a.intersecting(b);
    const GeometryBounds grown = a.inflated(0.1);
    const GeometryBounds withUnknown = a.intersecting(unknown);
    const GeometryBounds withUnbounded = unbounded.intersecting(a);
    const GeometryBounds bothUnknown = unknown.intersecting(unknown);
    const GeometryBounds withDistant = a.intersecting(distant);
    const BOOLEAN excludesOuterBall = a.excludesBall(Vector3Dd(2.2,1,1), 0.1);
    const BOOLEAN excludesTouchingBall = a.excludesBall(Vector3Dd(2.05,1,1), 0.1);
    const BOOLEAN excludesInnerBall = a.excludesBall(Vector3Dd(1,1,1), 0.1);
    const BOOLEAN excludesCornerBall = a.excludesBall(Vector3Dd(2.08,2.08,1), 0.1);
    const BOOLEAN emptyExcludes = empty.excludesBall(Vector3Dd(), 1);
    const BOOLEAN unboundedExcludes = unbounded.excludesBall(Vector3Dd(100,0,0), 0.1);
    const BOOLEAN unknownExcludes = unknown.excludesBall(Vector3Dd(100,0,0), 0.1);

    // Assert
    EXPECT_EQ(1, both.getMinimum().x());
    EXPECT_EQ(2, both.getMaximum().x());
    EXPECT_EQ(GeometryBounds::Kind::Finite, withUnknown.getKind());
    EXPECT_EQ(GeometryBounds::Kind::Finite, withUnbounded.getKind());
    EXPECT_EQ(GeometryBounds::Kind::Unsupported, bothUnknown.getKind());
    EXPECT_EQ(GeometryBounds::Kind::Empty, withDistant.getKind());
    EXPECT_LE(grown.getMinimum().x(), -0.1);
    EXPECT_GE(grown.getMaximum().x(), 2.1);
    EXPECT_TRUE(excludesOuterBall);
    EXPECT_FALSE(excludesTouchingBall);
    EXPECT_FALSE(excludesInnerBall);
    // Corner distance sqrt(2)*0.08 = 0.113 exceeds 0.1; per-axis checks would not.
    EXPECT_TRUE(excludesCornerBall);
    EXPECT_TRUE(emptyExcludes);
    EXPECT_FALSE(unboundedExcludes);
    EXPECT_FALSE(unknownExcludes);
}

TEST(ConservativeBoundsTest, CsgBoundsFollowBooleanOperationsAndPlacement) {
    // 1. Arrange
    SimpleBody left, right, plane, mesh;
    left.setGeometry(new Sphere(1));
    right.setGeometry(new Sphere(1));
    right.setPosition(Vector3Dd(1.5,0,0));
    plane.setGeometry(new PlanarHalfSpace(1,0,0,0));
    mesh.setGeometry(new TriangleMesh());
    CsgBodyOperand a(left), b(right), c(plane), m(mesh);
    GeometryBounds bounds;
    CsgTree join(CsgOperation::UNION), meet(CsgOperation::INTERSECTION), cut(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(join.addOperand(a));
    ASSERT_TRUE(join.addOperand(b));
    ASSERT_TRUE(meet.addOperand(a));
    ASSERT_TRUE(meet.addOperand(b));
    ASSERT_TRUE(meet.addOperand(c));
    ASSERT_TRUE(cut.addOperand(b));
    ASSERT_TRUE(cut.addOperand(c));
    CsgPlacedExpression placed(join);
    const Matrix4x4d forward = Matrix4x4d().translation(0,10,0).multiply(Matrix4x4d().scale(1,2,1));
    ASSERT_EQ(AffinePlacementStatus::Valid, placed.setAffinePlacement(forward, forward.inverse()));
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(placed));
    // A surface has no solid bounds; a union with it stays unknown.
    CsgTree withSurface(CsgOperation::UNION);
    ASSERT_TRUE(withSurface.addOperand(a));
    ASSERT_TRUE(withSurface.addOperand(m));

    // Action
    CsgSolidBounds::query(join, bounds);

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    EXPECT_LE(bounds.getMinimum().x(), -1);
    EXPECT_GE(bounds.getMaximum().x(), 2.5);

    // Action
    CsgSolidBounds::query(meet, bounds);

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    EXPECT_LE(bounds.getMinimum().x(), 0.5);
    EXPECT_GE(bounds.getMaximum().x(), 1);
    EXPECT_LT(bounds.getMaximum().x(), 1.01);

    // Action
    CsgSolidBounds::query(cut, bounds);

    // Assert
    EXPECT_LE(bounds.getMinimum().x(), 0.5);
    EXPECT_GE(bounds.getMaximum().x(), 2.5);

    // Action
    CsgSolidBounds::query(root, bounds);

    // Assert
    EXPECT_LE(bounds.getMinimum().y(), 8);
    EXPECT_GE(bounds.getMaximum().y(), 12);

    // Action
    CsgSolidBounds::query(withSurface, bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Unsupported, bounds.getKind());
}

TEST(ConservativeBoundsTest, LeafCullingDecidesOnlyProvenDisjointSolids) {
    // 1. Arrange
    SimpleBody cone, mesh;
    cone.setGeometry(new Cone(1,1,1));
    mesh.setGeometry(new TriangleMesh());
    CsgBodyOperand c(cone), m(mesh);
    CsgTree solid(CsgOperation::UNION), surface(CsgOperation::UNION);
    ASSERT_TRUE(solid.addOperand(c));
    ASSERT_TRUE(surface.addOperand(m));

    // Action
    const GeometryContainment::Value outsideCone = CsgPointClassification::classify(solid, Vector3Dd(10,0,0), 0.1);
    const GeometryContainment::Value insideCone = CsgPointClassification::classify(solid, Vector3Dd(0,0,0.5), 0.1);
    const GeometryContainment::Value besideSurface = CsgPointClassification::classify(surface, Vector3Dd(10,0,0), 0.1);

    // Assert
    // The cone has no certified containment, but its certified bounds prove
    // that a distant ball is outside.
    EXPECT_EQ(GeometryContainment::Outside, outsideCone);
    EXPECT_EQ(GeometryContainment::Unsupported, insideCone);
    // An open surface never acquires an exterior from its bounds.
    EXPECT_EQ(GeometryContainment::Unsupported, besideSurface);
}

VITRAL_TEST_MAIN()
