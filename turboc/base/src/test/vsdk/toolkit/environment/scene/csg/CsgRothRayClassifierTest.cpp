#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryContainment.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/AffinePlacementStatus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeaf.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTestOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

static const Ray alongX = Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0));

TEST(CsgRothRayClassifierTest, CombinesTableThreeOperatorsWithOwners) {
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
    CsgRayClassification result;

    // Action
    const RaySolidQueryStatus::Value unionStatus = CsgRothRayClassifier::classify(unionTree,alongX,RayCrossingQuery(0,20),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, unionStatus);
    const RaySolidClassification& u=result.getSolid();
    ASSERT_EQ(2,u.getBoundaries().size());
    ASSERT_EQ(3,u.getInsideSegments().size());
    EXPECT_DOUBLE_EQ(2,u.getBoundaries().get(0).getT());
    EXPECT_DOUBLE_EQ(5.5,u.getBoundaries().get(1).getT());
    EXPECT_FALSE(u.getInsideSegments().get(0));
    EXPECT_TRUE(u.getInsideSegments().get(1));
    EXPECT_FALSE(u.getInsideSegments().get(2));
    ASSERT_EQ(2,result.getOwnerGroupCount());
    ASSERT_EQ(1,result.getOwnerCount(0));
    EXPECT_EQ(0,result.getOwner(0,0)->getLeafIndex());
    ASSERT_EQ(1,result.getOwnerCount(1));
    EXPECT_EQ(1,result.getOwner(1,0)->getLeafIndex());
    EXPECT_EQ(&a,result.getLeaves().get(0)->getPath().getOperand(0));

    // Action
    const RaySolidQueryStatus::Value intersectionStatus = CsgRothRayClassifier::classify(intersection,alongX,RayCrossingQuery(0,20),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, intersectionStatus);
    ASSERT_EQ(2,result.getSolid().getBoundaries().size());
    EXPECT_DOUBLE_EQ(3.5,result.getSolid().getBoundaries().get(0).getT());
    EXPECT_DOUBLE_EQ(4,result.getSolid().getBoundaries().get(1).getT());
    EXPECT_EQ(1,result.getOwner(0,0)->getLeafIndex());
    EXPECT_EQ(0,result.getOwner(1,0)->getLeafIndex());

    // Action
    const RaySolidQueryStatus::Value differenceStatus = CsgRothRayClassifier::classify(difference,alongX,RayCrossingQuery(0,20),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, differenceStatus);
    const RaySolidClassification& d=result.getSolid();
    ASSERT_EQ(2,d.getBoundaries().size());
    EXPECT_DOUBLE_EQ(2,d.getBoundaries().get(0).getT());
    EXPECT_DOUBLE_EQ(3.5,d.getBoundaries().get(1).getT());
    EXPECT_FALSE(d.getBoundaries().get(0).isNormalReversed());
    EXPECT_TRUE(d.getBoundaries().get(1).isNormalReversed());
    EXPECT_EQ(1,result.getOwner(1,0)->getLeafIndex());
    EXPECT_TRUE(result.getLeaves().get(1)->getPath().isReversed());
}

TEST(CsgRothRayClassifierTest, CoincidentEventsGiveRegularizedResult) {
    // 1. Arrange
    SimpleBody first, second, same;
    first.setGeometry(new Box(2,2,2));
    second.setGeometry(new Box(2,2,2));
    same.setGeometry(new Box(2,2,2));
    second.setPosition(Vector3Dd(2,0,0));
    CsgBodyOperand a(first), b(second), c(same);
    CsgRayClassification result;

    CsgTree touching(CsgOperation::UNION);
    ASSERT_TRUE(touching.addOperand(a));
    ASSERT_TRUE(touching.addOperand(b));
    CsgTree faceContact(CsgOperation::INTERSECTION);
    ASSERT_TRUE(faceContact.addOperand(a));
    ASSERT_TRUE(faceContact.addOperand(b));
    CsgTree identical(CsgOperation::INTERSECTION);
    ASSERT_TRUE(identical.addOperand(a));
    ASSERT_TRUE(identical.addOperand(c));
    CsgTree emptyDifference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(emptyDifference.addOperand(a));
    ASSERT_TRUE(emptyDifference.addOperand(c));

    // Action
    const RaySolidQueryStatus::Value touchingStatus = CsgRothRayClassifier::classify(touching,alongX,RayCrossingQuery(0,20),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, touchingStatus);
    ASSERT_EQ(4.0,result.getLeaves().get(0)->getClassification().getBoundaries().get(1).getT());
    ASSERT_EQ(4.0,result.getLeaves().get(1)->getClassification().getBoundaries().get(0).getT());
    ASSERT_EQ(2,result.getSolid().getBoundaries().size());
    EXPECT_DOUBLE_EQ(2,result.getSolid().getBoundaries().get(0).getT());
    EXPECT_DOUBLE_EQ(6,result.getSolid().getBoundaries().get(1).getT());

    // Action
    const RaySolidQueryStatus::Value faceContactStatus = CsgRothRayClassifier::classify(faceContact,alongX,RayCrossingQuery(0,20),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, faceContactStatus);
    EXPECT_EQ(0,result.getSolid().getBoundaries().size());
    ASSERT_EQ(1,result.getSolid().getInsideSegments().size());
    EXPECT_FALSE(result.getSolid().getInsideSegments().get(0));

    // Action
    const RaySolidQueryStatus::Value identicalStatus = CsgRothRayClassifier::classify(identical,alongX,RayCrossingQuery(0,20),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, identicalStatus);
    ASSERT_EQ(2,result.getSolid().getBoundaries().size());
    // No single face changes the intersection; both are joint owners.
    ASSERT_EQ(2,result.getOwnerCount(0));
    ASSERT_EQ(2,result.getOwnerCount(1));

    // Action
    const RaySolidQueryStatus::Value emptyDifferenceStatus = CsgRothRayClassifier::classify(emptyDifference,alongX,RayCrossingQuery(0,20),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, emptyDifferenceStatus);
    EXPECT_EQ(0,result.getSolid().getBoundaries().size());
    EXPECT_FALSE(result.getSolid().getInsideSegments().get(0));
}

TEST(CsgRothRayClassifierTest, InteriorStartUnboundedOperandAndFailures) {
    // 1. Arrange
    SimpleBody ball, half;
    ball.setGeometry(new Sphere(1));
    half.setGeometry(new PlanarHalfSpace(1,0,0,0));
    CsgBodyOperand a(ball), h(half);
    CsgRayClassification result;
    CsgTree inside(CsgOperation::UNION);
    ASSERT_TRUE(inside.addOperand(a));
    CsgTree cut(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(cut.addOperand(h));
    ASSERT_TRUE(cut.addOperand(a));
    CsgTestOperand uncertain(GeometryContainment::Indeterminate);
    CsgTree partial(CsgOperation::UNION);
    ASSERT_TRUE(partial.addOperand(a));
    ASSERT_TRUE(partial.addOperand(uncertain));

    // Action
    const RaySolidQueryStatus::Value insideStatus = CsgRothRayClassifier::classify(inside,
        Ray::fromAffine(Vector3Dd(0,0,0),Vector3Dd(1,0,0)),RayCrossingQuery(0,5),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, insideStatus);
    ASSERT_EQ(1,result.getSolid().getBoundaries().size());
    EXPECT_TRUE(result.getSolid().getInsideSegments().get(0));
    EXPECT_DOUBLE_EQ(1,result.getSolid().getBoundaries().get(0).getT());

    // Action
    const RaySolidQueryStatus::Value cutStatus = CsgRothRayClassifier::classify(cut,alongX,RayCrossingQuery(0,20),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, cutStatus);
    const BOOLEAN halfStartsInside=result.getLeaves().get(0)->getClassification().getInsideSegments().get(0);
    EXPECT_EQ(halfStartsInside,result.getSolid().getInsideSegments().get(0));
    for (long int i=0;i+1<result.getSolid().getInsideSegments().size();++i)
        EXPECT_NE(result.getSolid().getInsideSegments().get(i),result.getSolid().getInsideSegments().get(i+1));

    // Action
    const RaySolidQueryStatus::Value uncertainStatus = CsgRothRayClassifier::classify(partial,alongX,RayCrossingQuery(0,20),result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Unsupported, uncertainStatus);
    EXPECT_EQ(0,result.getSolid().getInsideSegments().size());
    EXPECT_EQ(0,result.getLeaves().size());

    // Action
    const RaySolidQueryStatus::Value emptyRangeStatus = CsgRothRayClassifier::classify(inside,alongX,RayCrossingQuery(2,2),result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::InvalidInput, emptyRangeStatus);
}

TEST(CsgRothRayClassifierTest, PlacedNestedDifferenceKeepsLeafProvenance) {
    // 1. Arrange
    SimpleBody outer, hole;
    outer.setGeometry(new Sphere(2));
    hole.setGeometry(new Sphere(1));
    CsgBodyOperand a(outer), b(hole);
    CsgTree shell(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(shell.addOperand(a));
    ASSERT_TRUE(shell.addOperand(b));
    CsgPlacedExpression placed(shell);
    ASSERT_EQ(AffinePlacementStatus::Valid,placed.setAffinePlacement(
        Matrix4x4d().translation(3,0,0).multiply(Matrix4x4d().scale(2,1,1)),
        Matrix4x4d().scale(0.5,1,1).multiply(Matrix4x4d().translation(-3,0,0))));
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(placed));
    CsgRayClassification result;

    // Action
    const RaySolidQueryStatus::Value status = CsgRothRayClassifier::classify(root,
        Ray::fromAffine(Vector3Dd(-5,0,0),Vector3Dd(1,0,0)),RayCrossingQuery(0,20),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status);
    const RaySolidClassification& s=result.getSolid();
    ASSERT_EQ(4,s.getBoundaries().size());
    const double expected[4]={4,6,10,12};
    for (int i=0;i<4;++i) EXPECT_DOUBLE_EQ(expected[i],s.getBoundaries().get(i).getT());
    EXPECT_FALSE(s.getBoundaries().get(0).isNormalReversed());
    EXPECT_TRUE(s.getBoundaries().get(1).isNormalReversed());
    EXPECT_TRUE(s.getBoundaries().get(2).isNormalReversed());
    EXPECT_FALSE(s.getBoundaries().get(3).isNormalReversed());
    const CsgRayLeaf* holeLeaf=result.getLeaves().get(result.getOwner(1,0)->getLeafIndex());
    ASSERT_EQ(2,holeLeaf->getPath().getLength());
    EXPECT_EQ(&placed,holeLeaf->getPath().getOperand(0));
    EXPECT_EQ(&b,holeLeaf->getPath().getOperand(1));
    ASSERT_EQ(1,holeLeaf->getPlacementCount());
}

// Independent check: each segment's membership must match the certified point
// classification of the expression at the segment midpoint.
TEST(CsgRothRayClassifierTest, SegmentsMatchPointClassificationOnRandomTrees) {
    // 1. Arrange
    unsigned int seed=12345;
    const int bodyCount=6;
    SimpleBody bodies[bodyCount];
    for (int i=0;i<bodyCount;++i) {
        if (i%2==0) bodies[i].setGeometry(new Sphere(0.6+0.1*i));
        else bodies[i].setGeometry(new Box(1.0+0.2*i,1.4,0.9+0.1*i));
    }
    long int checked=0;
    for (int trial=0;trial<200;++trial) { long i;
        for (i =0;i<bodyCount;++i) {
            seed=seed*1103515245u+12345u;
            const double x=((seed>>8)%2000)/1000.0-1.0;
            seed=seed*1103515245u+12345u;
            const double y=((seed>>8)%2000)/2000.0-0.5;
            bodies[i].setPosition(Vector3Dd(x,y,0.1*i-0.25));
        }
        CsgBodyOperand o0(bodies[0]), o1(bodies[1]), o2(bodies[2]), o3(bodies[3]), o4(bodies[4]), o5(bodies[5]);
        const CsgOperation::Value ops[3]={CsgOperation::UNION,CsgOperation::INTERSECTION,CsgOperation::DIFFERENCE};
        CsgTree inner(ops[trial%3]), middle(ops[(trial/3)%3]), root(ops[(trial/9)%3]);
        ASSERT_TRUE(inner.addOperand(o0));
        ASSERT_TRUE(inner.addOperand(o1));
        ASSERT_TRUE(inner.addOperand(o2));
        ASSERT_TRUE(middle.addOperand(o3));
        ASSERT_TRUE(middle.addOperand(inner));
        ASSERT_TRUE(root.addOperand(middle));
        ASSERT_TRUE(root.addOperand(o4));
        ASSERT_TRUE(root.addOperand(o5));
        seed=seed*1103515245u+12345u;
        const double oy=((seed>>8)%1000)/1000.0-0.5;
        const Ray ray=Ray::fromAffine(Vector3Dd(-4,oy,0.05),Vector3Dd(1,0.03,-0.02));
        const double minT=0, maxT=8;
        CsgRayClassification result;

        // Action
        const RaySolidQueryStatus::Value status = CsgRothRayClassifier::classify(root,ray,RayCrossingQuery(minT,maxT),result);

        // Assert
        ASSERT_EQ(RaySolidQueryStatus::Supported, status);
        const RaySolidClassification& s=result.getSolid();
        ASSERT_EQ(s.getBoundaries().size()+1,s.getInsideSegments().size());
        for (i =0;i<s.getInsideSegments().size();++i) {
            const double a=i==0 ? minT : s.getBoundaries().get(i-1).getT();
            const double b=i==s.getBoundaries().size() ? maxT : s.getBoundaries().get(i).getT();
            if (b-a<1e-6) continue;
            const double t=0.5*(a+b);
            const Vector3Dd p=ray.getOrigin().add(ray.getDirection().multiply(t));
            const GeometryContainment::Value c=CsgPointClassification::classify(root,p,0);
            if (c!=GeometryContainment::Inside && c!=GeometryContainment::Outside) continue;
            EXPECT_EQ(c==GeometryContainment::Inside,s.getInsideSegments().get(i));
            ++checked;
        }
        for (i =0;i<s.getBoundaries().size();++i) {
            EXPECT_GT(result.getOwnerCount(i),0);
        }
    }
    EXPECT_GT(checked,400);
}

VITRAL_TEST_MAIN()
