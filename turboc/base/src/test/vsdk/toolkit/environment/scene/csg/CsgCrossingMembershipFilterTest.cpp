#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgCrossingMembershipFilter.h"
#include "vsdk/toolkit/environment/scene/csg/CsgMembershipTest.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayEventReference.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRaySurfaceEvents.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"
#include "vsdk/toolkit/environment/scene/csg/UncertifiedTestBody.h"

static const Ray alongX = Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0));

TEST(CsgCrossingMembershipFilterTest, PovHeuristicKeepsUnionInternalSurfaces) {
    // 1. Arrange
    SimpleBody left, right;
    left.setGeometry(new Sphere(1));
    right.setGeometry(new Sphere(1));
    right.setPosition(Vector3Dd(1.5,0,0));
    CsgBodyOperand a(left), b(right);
    CsgTree unionTree(CsgOperation::UNION), intersection(CsgOperation::INTERSECTION),
        difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(unionTree.addOperand(a));
    ASSERT_TRUE(unionTree.addOperand(b));
    ASSERT_TRUE(intersection.addOperand(a));
    ASSERT_TRUE(intersection.addOperand(b));
    ASSERT_TRUE(difference.addOperand(a));
    ASSERT_TRUE(difference.addOperand(b));
    CsgRaySurfaceEvents events;

    // Action
    // Union keeps every operand event; Roth reports only 2 and 5.5.
    const RaySolidQueryStatus::Value unionStatus = CsgCrossingMembershipFilter::select(
        unionTree,alongX,RayCrossingQuery(0,20),1e-9,events);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, unionStatus);
    ASSERT_EQ(4,events.size());
    const double unionT[4]={2,3.5,4,5.5};
    for (int i=0;i<4;++i) EXPECT_DOUBLE_EQ(unionT[i],events.getT(i));

    // Action
    const RaySolidQueryStatus::Value intersectionStatus = CsgCrossingMembershipFilter::select(
        intersection,alongX,RayCrossingQuery(0,20),1e-9,events);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, intersectionStatus);
    ASSERT_EQ(2,events.size());
    EXPECT_DOUBLE_EQ(3.5,events.getT(0));
    EXPECT_DOUBLE_EQ(4,events.getT(1));
    EXPECT_EQ(1,events.get(0)->getLeafIndex());
    EXPECT_EQ(0,events.get(1)->getLeafIndex());

    // Action
    const RaySolidQueryStatus::Value differenceStatus = CsgCrossingMembershipFilter::select(
        difference,alongX,RayCrossingQuery(0,20),1e-9,events);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, differenceStatus);
    ASSERT_EQ(2,events.size());
    EXPECT_DOUBLE_EQ(2,events.getT(0));
    EXPECT_DOUBLE_EQ(3.5,events.getT(1));
    const CsgRayEventReference* hole=events.get(1);
    EXPECT_TRUE(events.getLeaves().get(hole->getLeafIndex())->getClassification().getBoundaries().get(hole->getBoundaryIndex()).isNormalReversed());
}

// Selects a membership test of the POV crossing filter for the life of the
// object, restoring the previous one even when an assertion ends the test.
class MembershipTestScope {
public:
    explicit MembershipTestScope(CsgMembershipTest::Value test) :
        previous(CsgCrossingMembershipFilter::getMembershipTest())
    { CsgCrossingMembershipFilter::setMembershipTest(test); }
    ~MembershipTestScope() { CsgCrossingMembershipFilter::setMembershipTest(previous); }
private:
    CsgMembershipTest::Value previous;
};

TEST(CsgCrossingMembershipFilterTest, BoundaryMembershipKeepsCoincidentFacesAndUncertaintyFails) {
    // 1. Arrange
    // An uncertified sibling only matters to the certified membership test.
    MembershipTestScope certified(CsgMembershipTest::CERTIFIED_BALL);
    SimpleBody first, same;
    first.setGeometry(new Box(2,2,2));
    same.setGeometry(new Box(2,2,2));
    CsgBodyOperand a(first), c(same);
    CsgTree identical(CsgOperation::INTERSECTION);
    ASSERT_TRUE(identical.addOperand(a));
    ASSERT_TRUE(identical.addOperand(c));
    CsgRaySurfaceEvents events;
    UncertifiedTestBody opaque;
    opaque.setGeometry(new Sphere(1));
    opaque.setPosition(Vector3Dd(0.5,0,0));
    CsgBodyOperand u(opaque);
    CsgTree uncertain(CsgOperation::INTERSECTION);
    ASSERT_TRUE(uncertain.addOperand(a));
    ASSERT_TRUE(uncertain.addOperand(u));
    // A proven exclusion by another sibling makes the uncertain one irrelevant.
    SimpleBody distant;
    distant.setGeometry(new Sphere(0.5));
    distant.setPosition(Vector3Dd(0,5,0));
    CsgBodyOperand f(distant);
    CsgTree excluded(CsgOperation::INTERSECTION);
    ASSERT_TRUE(excluded.addOperand(a));
    ASSERT_TRUE(excluded.addOperand(u));
    ASSERT_TRUE(excluded.addOperand(f));
    CsgTree probe(CsgOperation::UNION);
    ASSERT_TRUE(probe.addOperand(a));

    // Action
    // Both coincident faces satisfy the boundary-inclusive membership; Roth
    // reports a single boundary for each pair.
    const RaySolidQueryStatus::Value identicalStatus = CsgCrossingMembershipFilter::select(
        identical,alongX,RayCrossingQuery(0,20),1e-9,events);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, identicalStatus);
    ASSERT_EQ(4,events.size());
    EXPECT_DOUBLE_EQ(2,events.getT(0));
    EXPECT_DOUBLE_EQ(2,events.getT(1));
    EXPECT_EQ(0,events.get(0)->getLeafIndex());
    EXPECT_EQ(1,events.get(1)->getLeafIndex());

    // Action
    const RaySolidQueryStatus::Value uncertainStatus = CsgCrossingMembershipFilter::select(
        uncertain,alongX,RayCrossingQuery(0,20),1e-9,events);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Unsupported, uncertainStatus);
    EXPECT_EQ(0,events.size());

    // Action
    const RaySolidQueryStatus::Value excludedStatus = CsgCrossingMembershipFilter::select(
        excluded,alongX,RayCrossingQuery(0,20),1e-9,events);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Supported, excludedStatus);
    EXPECT_EQ(0,events.size());

    // Action
    const RaySolidQueryStatus::Value negativeTolerance = CsgCrossingMembershipFilter::select(
        probe,alongX,RayCrossingQuery(0,20),-1,events);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::InvalidInput, negativeTolerance);
}

VITRAL_TEST_MAIN()
