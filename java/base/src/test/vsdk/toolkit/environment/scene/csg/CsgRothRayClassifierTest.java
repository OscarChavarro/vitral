package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.PlanarHalfSpace;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.environment.scene.csg.CsgTestRays.alongX;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgRothRayClassifierTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgRothRayClassifierTest
{
    @Test
    void CombinesTableThreeOperatorsWithOwners()
    {
        // 1. Arrange
        SimpleBody left = new SimpleBody();
        SimpleBody right = new SimpleBody();
        left.setGeometry(new Sphere(1));
        right.setGeometry(new Sphere(1));
        right.setPosition(new Vector3Dd(1.5,0,0));
        CsgBodyOperand a = new CsgBodyOperand(left);
        CsgBodyOperand b = new CsgBodyOperand(right);
        CsgTree unionTree = new CsgTree(CsgOperation.UNION), intersection = new CsgTree(CsgOperation.INTERSECTION),
            difference = new CsgTree(CsgOperation.DIFFERENCE);
        final boolean unionTreeAAdded = unionTree.addOperand(a);
        final boolean unionTreeBAdded = unionTree.addOperand(b);
        final boolean intersectionAAdded = intersection.addOperand(a);
        final boolean intersectionBAdded = intersection.addOperand(b);
        final boolean differenceAAdded = difference.addOperand(a);
        final boolean differenceBAdded = difference.addOperand(b);
        CsgRayClassification result = new CsgRayClassification();

        // Action
        final RaySolidQueryStatus unionTreeStatus =
            CsgRothRayClassifier.classify(unionTree,alongX,new RayCrossingQuery(0,20),result);

        // Assert
        final RaySolidClassification u =result.getSolid();
        expectTrue(unionTreeAAdded);
        expectTrue(unionTreeBAdded);
        expectTrue(intersectionAAdded);
        expectTrue(intersectionBAdded);
        expectTrue(differenceAAdded);
        expectTrue(differenceBAdded);
        expectEq(RaySolidQueryStatus.Supported, unionTreeStatus);
        expectEq(2, u.getBoundaries().size());
        expectEq(3, u.getInsideSegments().size());
        expectDoubleEq(2, u.getBoundaries().get(0).getT());
        expectDoubleEq(5.5, u.getBoundaries().get(1).getT());
        expectFalse(u.getInsideSegments().get(0));
        expectTrue(u.getInsideSegments().get(1));
        expectFalse(u.getInsideSegments().get(2));
        expectEq(2, result.getOwnerGroupCount());
        expectEq(1, result.getOwnerCount(0));
        expectEq(0, result.getOwner(0,0).getLeafIndex());
        expectEq(1, result.getOwnerCount(1));
        expectEq(1, result.getOwner(1,0).getLeafIndex());
        expectEq(a, result.getLeaves().get(0).getPath().getOperand(0));

        // Action
        final RaySolidQueryStatus intersectionStatus =
            CsgRothRayClassifier.classify(intersection,alongX,new RayCrossingQuery(0,20),result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, intersectionStatus);
        expectEq(2, result.getSolid().getBoundaries().size());
        expectDoubleEq(3.5, result.getSolid().getBoundaries().get(0).getT());
        expectDoubleEq(4, result.getSolid().getBoundaries().get(1).getT());
        expectEq(1, result.getOwner(0,0).getLeafIndex());
        expectEq(0, result.getOwner(1,0).getLeafIndex());

        // Action
        final RaySolidQueryStatus differenceStatus =
            CsgRothRayClassifier.classify(difference,alongX,new RayCrossingQuery(0,20),result);

        // Assert
        final RaySolidClassification d =result.getSolid();
        expectEq(RaySolidQueryStatus.Supported, differenceStatus);
        expectEq(2, d.getBoundaries().size());
        expectDoubleEq(2, d.getBoundaries().get(0).getT());
        expectDoubleEq(3.5, d.getBoundaries().get(1).getT());
        expectFalse(d.getBoundaries().get(0).isNormalReversed());
        expectTrue(d.getBoundaries().get(1).isNormalReversed());
        expectEq(1, result.getOwner(1,0).getLeafIndex());
        expectTrue(result.getLeaves().get(1).getPath().isReversed());
    }

    @Test
    void CoincidentEventsGiveRegularizedResult()
    {
        // 1. Arrange
        SimpleBody first = new SimpleBody();
        SimpleBody second = new SimpleBody();
        SimpleBody same = new SimpleBody();
        first.setGeometry(new Box(2,2,2));
        second.setGeometry(new Box(2,2,2));
        same.setGeometry(new Box(2,2,2));
        second.setPosition(new Vector3Dd(2,0,0));
        CsgBodyOperand a = new CsgBodyOperand(first);
        CsgBodyOperand b = new CsgBodyOperand(second);
        CsgBodyOperand c = new CsgBodyOperand(same);
        CsgRayClassification result = new CsgRayClassification();

        CsgTree touching = new CsgTree(CsgOperation.UNION);
        final boolean touchingAAdded = touching.addOperand(a);
        final boolean touchingBAdded = touching.addOperand(b);

        // Action
        final RaySolidQueryStatus touchingStatus =
            CsgRothRayClassifier.classify(touching,alongX,new RayCrossingQuery(0,20),result);

        CsgTree faceContact = new CsgTree(CsgOperation.INTERSECTION);
        final boolean faceContactAAdded = faceContact.addOperand(a);
        final boolean faceContactBAdded = faceContact.addOperand(b);

        // Assert
        expectTrue(touchingAAdded);
        expectTrue(touchingBAdded);
        expectEq(RaySolidQueryStatus.Supported, touchingStatus);
        expectEq(4.0, result.getLeaves().get(0).getClassification().getBoundaries().get(1).getT());
        expectEq(4.0, result.getLeaves().get(1).getClassification().getBoundaries().get(0).getT());
        expectEq(2, result.getSolid().getBoundaries().size());
        expectDoubleEq(2, result.getSolid().getBoundaries().get(0).getT());
        expectDoubleEq(6, result.getSolid().getBoundaries().get(1).getT());
        expectTrue(faceContactAAdded);
        expectTrue(faceContactBAdded);

        // Action
        final RaySolidQueryStatus faceContactStatus =
            CsgRothRayClassifier.classify(faceContact,alongX,new RayCrossingQuery(0,20),result);

        CsgTree identical = new CsgTree(CsgOperation.INTERSECTION);
        final boolean identicalAAdded = identical.addOperand(a);
        final boolean identicalCAdded = identical.addOperand(c);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, faceContactStatus);
        expectEq(0, result.getSolid().getBoundaries().size());
        expectEq(1, result.getSolid().getInsideSegments().size());
        expectFalse(result.getSolid().getInsideSegments().get(0));
        expectTrue(identicalAAdded);
        expectTrue(identicalCAdded);

        // Action
        final RaySolidQueryStatus identicalStatus =
            CsgRothRayClassifier.classify(identical,alongX,new RayCrossingQuery(0,20),result);

        CsgTree emptyDifference = new CsgTree(CsgOperation.DIFFERENCE);
        final boolean emptyDifferenceAAdded = emptyDifference.addOperand(a);
        final boolean emptyDifferenceCAdded = emptyDifference.addOperand(c);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, identicalStatus);
        expectEq(2, result.getSolid().getBoundaries().size());
        // No single face changes the intersection; both are joint owners.
        expectEq(2, result.getOwnerCount(0));
        expectEq(2, result.getOwnerCount(1));
        expectTrue(emptyDifferenceAAdded);
        expectTrue(emptyDifferenceCAdded);

        // Action
        final RaySolidQueryStatus emptyDifferenceStatus =
            CsgRothRayClassifier.classify(emptyDifference,alongX,new RayCrossingQuery(0,20),result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, emptyDifferenceStatus);
        expectEq(0, result.getSolid().getBoundaries().size());
        expectFalse(result.getSolid().getInsideSegments().get(0));
    }

    @Test
    void InteriorStartUnboundedOperandAndFailures()
    {
        // 1. Arrange
        SimpleBody ball = new SimpleBody();
        SimpleBody half = new SimpleBody();
        ball.setGeometry(new Sphere(1));
        half.setGeometry(new PlanarHalfSpace(1,0,0,0));
        CsgBodyOperand a = new CsgBodyOperand(ball);
        CsgBodyOperand h = new CsgBodyOperand(half);
        CsgRayClassification result = new CsgRayClassification();
        CsgTree inside = new CsgTree(CsgOperation.UNION);
        final boolean insideAAdded = inside.addOperand(a);

        // Action
        final RaySolidQueryStatus firstStatus = CsgRothRayClassifier.classify(inside,
            Ray.fromAffine(new Vector3Dd(0,0,0),new Vector3Dd(1,0,0)),new RayCrossingQuery(0,5),result);

        CsgTree cut = new CsgTree(CsgOperation.DIFFERENCE);
        final boolean hAdded = cut.addOperand(h);
        final boolean cutAAdded = cut.addOperand(a);

        // Assert
        expectTrue(insideAAdded);
        expectEq(RaySolidQueryStatus.Supported, firstStatus);
        expectEq(1, result.getSolid().getBoundaries().size());
        expectTrue(result.getSolid().getInsideSegments().get(0));
        expectDoubleEq(1, result.getSolid().getBoundaries().get(0).getT());
        expectTrue(hAdded);
        expectTrue(cutAAdded);

        // Action
        final RaySolidQueryStatus secondStatus =
            CsgRothRayClassifier.classify(cut,alongX,new RayCrossingQuery(0,20),result);
        final boolean halfStartsInside=result.getLeaves().get(0).getClassification().getInsideSegments().get(0);

        CsgTestOperand uncertain = new CsgTestOperand(GeometryContainment.Indeterminate);
        CsgTree partial = new CsgTree(CsgOperation.UNION);
        final boolean partialAAdded = partial.addOperand(a);
        final boolean uncertainAdded = partial.addOperand(uncertain);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, secondStatus);
        expectEq(halfStartsInside, result.getSolid().getInsideSegments().get(0));
        for (long i=0;i+1<result.getSolid().getInsideSegments().size();++i)
            expectNe(result.getSolid().getInsideSegments().get((int)(i)), result.getSolid().getInsideSegments().get((int)(i+1)));
        expectTrue(partialAAdded);
        expectTrue(uncertainAdded);

        // Action
        final RaySolidQueryStatus thirdStatus =
            CsgRothRayClassifier.classify(partial,alongX,new RayCrossingQuery(0,20),result);

        // Assert
        expectEq(RaySolidQueryStatus.Unsupported, thirdStatus);
        expectEq(0, result.getSolid().getInsideSegments().size());
        expectEq(0, result.getLeaves().size());

        // Action
        final RaySolidQueryStatus fourthStatus =
            CsgRothRayClassifier.classify(inside,alongX,new RayCrossingQuery(2,2),result);

        // Assert
        expectEq(RaySolidQueryStatus.InvalidInput, fourthStatus);
    }

    @Test
    void PlacedNestedDifferenceKeepsLeafProvenance()
    {
        // 1. Arrange
        SimpleBody outer = new SimpleBody();
        SimpleBody hole = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        hole.setGeometry(new Sphere(1));
        CsgBodyOperand a = new CsgBodyOperand(outer);
        CsgBodyOperand b = new CsgBodyOperand(hole);
        CsgTree shell = new CsgTree(CsgOperation.DIFFERENCE);
        final boolean aAdded = shell.addOperand(a);
        final boolean bAdded = shell.addOperand(b);
        CsgPlacedExpression placed = new CsgPlacedExpression(shell);
        final AffinePlacementStatus placementStatus = placed.setAffinePlacement(
            new Matrix4x4d().translation(3,0,0).multiply(new Matrix4x4d().scale(2,1,1)),
            new Matrix4x4d().scale(0.5,1,1).multiply(new Matrix4x4d().translation(-3,0,0)));
        CsgTree root = new CsgTree(CsgOperation.UNION);
        final boolean placedAdded = root.addOperand(placed);
        CsgRayClassification result = new CsgRayClassification();
        final double[] expected = {4,6,10,12};

        // Action
        final RaySolidQueryStatus status = CsgRothRayClassifier.classify(root,
            Ray.fromAffine(new Vector3Dd(-5,0,0),new Vector3Dd(1,0,0)),new RayCrossingQuery(0,20),result);

        // Assert
        final RaySolidClassification s =result.getSolid();
        final CsgRayLeaf holeLeaf=result.getLeaves().get(result.getOwner(1,0).getLeafIndex());
        expectTrue(aAdded);
        expectTrue(bAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(placedAdded);
        expectEq(RaySolidQueryStatus.Supported, status);
        expectEq(4, s.getBoundaries().size());
        for (int i=0;i<4;++i) expectDoubleEq(expected[i], s.getBoundaries().get((int)(i)).getT());
        expectFalse(s.getBoundaries().get(0).isNormalReversed());
        expectTrue(s.getBoundaries().get(1).isNormalReversed());
        expectTrue(s.getBoundaries().get(2).isNormalReversed());
        expectFalse(s.getBoundaries().get(3).isNormalReversed());
        expectEq(2, holeLeaf.getPath().getLength());
        expectEq(placed, holeLeaf.getPath().getOperand(0));
        expectEq(b, holeLeaf.getPath().getOperand(1));
        expectEq(1, holeLeaf.getPlacementCount());
    }

// Independent check: each segment's membership must match the certified point
// classification of the expression at the segment midpoint.
    @Test
    void SegmentsMatchPointClassificationOnRandomTrees()
    {
        // 1. Arrange
        int seed=12345;
        final int bodyCount=6;
        SimpleBody[] bodies = new SimpleBody[bodyCount];
        for (int i=0;i<bodyCount;++i) bodies[i] = new SimpleBody();
        for (int i=0;i<bodyCount;++i) {
            if (i%2==0) bodies[i].setGeometry(new Sphere(0.6+0.1*i));
            else bodies[i].setGeometry(new Box(1.0+0.2*i,1.4,0.9+0.1*i));
        }
        long checked=0;

        for (int trial=0;trial<200;++trial) {
            for (int i=0;i<bodyCount;++i) {
                seed=seed*1103515245+12345; final double x=((seed>>>8)%2000)/1000.0-1.0;
                seed=seed*1103515245+12345; final double y=((seed>>>8)%2000)/2000.0-0.5;
                bodies[i].setPosition(new Vector3Dd(x,y,0.1*i-0.25));
            }
            CsgBodyOperand o0 = new CsgBodyOperand(bodies[0]);
            CsgBodyOperand o1 = new CsgBodyOperand(bodies[1]);
            CsgBodyOperand o2 = new CsgBodyOperand(bodies[2]);
            CsgBodyOperand o3 = new CsgBodyOperand(bodies[3]);
            CsgBodyOperand o4 = new CsgBodyOperand(bodies[4]);
            CsgBodyOperand o5 = new CsgBodyOperand(bodies[5]);
            final CsgOperation[] ops = {CsgOperation.UNION,CsgOperation.INTERSECTION,CsgOperation.DIFFERENCE};
            CsgTree inner = new CsgTree(ops[trial%3]);
            CsgTree middle = new CsgTree(ops[(trial/3)%3]);
            CsgTree root = new CsgTree(ops[(trial/9)%3]);
            final boolean o0Added = inner.addOperand(o0);
            final boolean o1Added = inner.addOperand(o1);
            final boolean o2Added = inner.addOperand(o2);
            final boolean o3Added = middle.addOperand(o3);
            final boolean innerAdded = middle.addOperand(inner);
            final boolean middleAdded = root.addOperand(middle);
            final boolean o4Added = root.addOperand(o4);
            final boolean o5Added = root.addOperand(o5);
            seed=seed*1103515245+12345;
            final double oy=((seed>>>8)%1000)/1000.0-0.5;
            final Ray ray=Ray.fromAffine(new Vector3Dd(-4,oy,0.05),new Vector3Dd(1,0.03,-0.02));
            final double minT=0, maxT=8;
            CsgRayClassification result = new CsgRayClassification();

            // Action
            final RaySolidQueryStatus status =
                CsgRothRayClassifier.classify(root,ray,new RayCrossingQuery(minT,maxT),result);

            // Assert
            final RaySolidClassification s =result.getSolid();
            expectTrue(o0Added);
            expectTrue(o1Added);
            expectTrue(o2Added);
            expectTrue(o3Added);
            expectTrue(innerAdded);
            expectTrue(middleAdded);
            expectTrue(o4Added);
            expectTrue(o5Added);
            expectEq(RaySolidQueryStatus.Supported, status);
            expectEq(s.getBoundaries().size()+1, s.getInsideSegments().size());
            for (long i=0;i<s.getInsideSegments().size();++i) {
                final double a=i==0 ? minT : s.getBoundaries().get((int)(i-1)).getT();
                final double b=i==s.getBoundaries().size() ? maxT : s.getBoundaries().get((int)(i)).getT();
                if (b-a<1e-6) continue;
                final double t=0.5*(a+b);
                final Vector3Dd p=ray.getOrigin().add(ray.getDirection().multiply(t));
                final GeometryContainment c=CsgPointClassification.classify(root,p,0);
                if (c!=GeometryContainment.Inside && c!=GeometryContainment.Outside) continue;
                expectEq(c==GeometryContainment.Inside, s.getInsideSegments().get((int)(i)), "" + "trial " + trial + " segment " + i);
                ++checked;
            }
            for (long i=0;i<s.getBoundaries().size();++i) {
                expectGt(result.getOwnerCount(i), 0);
            }
        }

        // Assert
        expectGt(checked, 400);
    }
}
