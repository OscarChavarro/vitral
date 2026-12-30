#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgCrossingMembershipFilter.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRaySurfaceEvents.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.h"
#include "vsdk/toolkit/environment/scene/csg/CsgSegmentClassification.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

/*
Results of the CSG ray queries which are copied, and the small queries of the
bodies and views. C++ counterpart of Java's `CsgResultCopiesTest`.
*/
namespace {

/** Sphere of radius 1 minus the same sphere moved by 1.5 */
class CsgResultCopiesTest : public ::testing::Test
{
  protected:
    SimpleBody left;
    SimpleBody right;
    CsgBodyOperand leftOperand;
    CsgBodyOperand rightOperand;
    CsgTree difference;
    const Ray alongX;

    CsgResultCopiesTest()
        : leftOperand(left), rightOperand(right), difference(CsgOperation::DIFFERENCE),
          alongX(Ray::fromAffine(Vector3Dd(-3, 0, 0), Vector3Dd(1, 0, 0)))
    {
        left.setGeometry(new Sphere(1));
        right.setGeometry(new Sphere(1));
        right.setPosition(Vector3Dd(1.5, 0, 0));
        difference.addOperand(leftOperand);
        difference.addOperand(rightOperand);
    }

    void expectDifference(const CsgRayClassification& result) const
    {
        ASSERT_EQ(2, result.getSolid().getBoundaries().size());
        EXPECT_DOUBLE_EQ(2, result.getSolid().getBoundaries().get(0).getT());
        EXPECT_DOUBLE_EQ(3.5, result.getSolid().getBoundaries().get(1).getT());
        ASSERT_EQ(2, result.getLeaves().size());
        EXPECT_EQ(&rightOperand, result.getLeaves().get(1)->getPath().getOperand(0));
        ASSERT_EQ(2, result.getOwnerGroupCount());
        EXPECT_EQ(0, result.getOwner(0, 0)->getLeafIndex());
        EXPECT_EQ(1, result.getOwner(1, 0)->getLeafIndex());
        EXPECT_TRUE(result.getVersions().isCurrent());
    }

    static void expectEvents(const CsgRaySurfaceEvents& events)
    {
        ASSERT_EQ(2, events.size());
        EXPECT_DOUBLE_EQ(2, events.getT(0));
        EXPECT_DOUBLE_EQ(3.5, events.getT(1));
        EXPECT_EQ(2, events.getLeaves().size());
        EXPECT_EQ(1, events.get(1)->getLeafIndex());
        EXPECT_TRUE(events.getVersions().isCurrent());
    }
};

}

TEST_F(CsgResultCopiesTest, given_aClassification_when_copied_then_theCopyDoesNotDependOnIt)
{
    // 1. Arrange
    CsgRayClassification original;
    CsgRayClassification assigned;
    ASSERT_EQ(RaySolidQueryStatus::Supported,
        CsgRothRayClassifier::classify(difference, alongX, RayCrossingQuery(0, 20), original));

    // Action
    const CsgRayClassification copy(original);
    assigned = original;
    const CsgRayClassification& same = assigned;
    assigned = same;
    original.clear();

    // Assert
    expectDifference(copy);
    expectDifference(assigned);
    EXPECT_EQ(0, original.getLeaves().size());

    // Action
    right.setPosition(Vector3Dd(1.4, 0, 0));

    // Assert
    EXPECT_FALSE(copy.getVersions().isCurrent());
    EXPECT_FALSE(assigned.getVersions().isCurrent());
}

TEST_F(CsgResultCopiesTest, given_theSurfaceEvents_when_copied_then_theCopyDoesNotDependOnThem)
{
    // 1. Arrange
    CsgRaySurfaceEvents original;
    CsgRaySurfaceEvents assigned;
    ASSERT_EQ(RaySolidQueryStatus::Supported, CsgCrossingMembershipFilter::select(
        difference, alongX, RayCrossingQuery(0, 20), 1e-9, original));

    // Action
    const CsgRaySurfaceEvents copy(original);
    assigned = original;
    const CsgRaySurfaceEvents& same = assigned;
    assigned = same;
    original.clear();

    // Assert
    expectEvents(copy);
    expectEvents(assigned);
    EXPECT_EQ(0, original.size());
}

// The leaves are a, b and c in the order of the traversal of a - (b + c)
TEST_F(CsgResultCopiesTest, given_theStateOfTheLeaves_when_evaluated_then_isTheOneOfTheExpression)
{
    // 1. Arrange
    CsgTree holes(CsgOperation::UNION);
    CsgTree root(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(holes.addOperand(leftOperand));
    ASSERT_TRUE(holes.addOperand(rightOperand));
    ASSERT_TRUE(root.addOperand(leftOperand));
    ASSERT_TRUE(root.addOperand(holes));

    for ( int state = 0; state < 8; state++ ) {
        const bool inA = (state & 1) != 0;
        const bool inB = (state & 2) != 0;
        const bool inC = (state & 4) != 0;
        java::ArrayList<bool> states;
        states.add(inA);
        states.add(inB);
        states.add(inC);

        // Action
        const bool isInside = CsgRothRayClassifier::isInside(root, states);

        // Assert
        EXPECT_EQ(inA && !(inB || inC), isInside) << state;
    }
}

TEST_F(CsgResultCopiesTest, given_views_when_theirPlacementIsAsked_then_onlyThePlacedOneMoves)
{
    // 1. Arrange
    CsgPlacedExpression placed(difference);
    ASSERT_EQ(AffinePlacementStatus::Valid, placed.setAffinePlacement(
        Matrix4x4d().translation(3, 0, 0), Matrix4x4d().translation(-3, 0, 0)));

    // Action
    const Matrix4x4d ofTheTree = difference.getAffinePlacement();
    const Matrix4x4d ofTheView = placed.getAffinePlacement();

    // Assert
    EXPECT_DOUBLE_EQ(0, ofTheTree.get(0, 3));
    EXPECT_DOUBLE_EQ(3, ofTheView.get(0, 3));
    EXPECT_EQ(nullptr, placed.getGeometry());
    EXPECT_EQ(nullptr, difference.getGeometry());
}

TEST_F(CsgResultCopiesTest, given_aBody_when_itsToleranceIsInvalid_then_itKeepsTheOneItHad)
{
    // 1. Arrange
    CsgBody body(CsgOperation::UNION, CsgBodyEvaluator::CROSSING_MEMBERSHIP);

    // Action
    const bool isSet = body.setMembershipTolerance(0.25);
    const bool isNegativeSet = body.setMembershipTolerance(-1);
    const bool isNanSet = body.setMembershipTolerance(java::Double::NaN);

    // Assert
    EXPECT_TRUE(isSet);
    EXPECT_FALSE(isNegativeSet);
    EXPECT_FALSE(isNanSet);
    EXPECT_DOUBLE_EQ(0.25, body.getMembershipTolerance());
    EXPECT_EQ(CsgBodyEvaluator::CROSSING_MEMBERSHIP, body.getEvaluator());
}

// The appearance 0 is the one of the body, and there is one for each leaf
TEST_F(CsgResultCopiesTest, given_aBodyWithTwoLeaves_when_itsAppearancesAreAsked_then_theOthersAreItsOwn)
{
    // 1. Arrange
    CsgBody body(CsgOperation::UNION, CsgBodyEvaluator::ROTH);
    SimpleBody* leaf = new SimpleBody();
    SimpleBody* other = new SimpleBody();
    RayQueryWorkspace workspace;
    RayHit hit(RayHit::DETAIL_POINT, false);
    body.setMaterial(new SimpleMaterial());
    leaf->setGeometry(new Sphere(1));
    leaf->setMaterial(new SimpleMaterial());
    other->setGeometry(new Sphere(1));
    other->setPosition(Vector3Dd(5, 0, 0));
    other->setMaterial(nullptr);
    ASSERT_TRUE(body.addLeaf(0, leaf));
    ASSERT_TRUE(body.addLeaf(0, other));

    // Action
    const bool isHit = body.doIntersectionFirstHit(alongX, &hit, &workspace);

    // Assert
    EXPECT_EQ(3, body.getNumberOfAppearances());
    EXPECT_EQ(body.getMaterial(), body.getAppearance(0).getMaterial());
    EXPECT_EQ(leaf->getMaterial(), body.getAppearance(1).getMaterial());
    EXPECT_EQ(body.getMaterial(), body.getAppearance(2).getMaterial());
    EXPECT_EQ(body.getMaterial(), body.getAppearance(3).getMaterial());
    ASSERT_TRUE(isHit);
    EXPECT_NEAR(2, hit.getHitDistance(), 1e-12);
    EXPECT_EQ(leaf->getMaterial(), body.getAppearance(hit.getMaterialIndex()).getMaterial());
}
