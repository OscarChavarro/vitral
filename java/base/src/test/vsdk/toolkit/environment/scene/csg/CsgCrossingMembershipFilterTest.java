package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.environment.scene.csg.CsgTestRays.alongX;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgCrossingMembershipFilterTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgCrossingMembershipFilterTest
{
    @Test
    void PovHeuristicKeepsUnionInternalSurfaces()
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
        CsgRaySurfaceEvents events = new CsgRaySurfaceEvents();
        final double[] unionT = {2,3.5,4,5.5};

        // Action
        final RaySolidQueryStatus unionTreeStatus = CsgCrossingMembershipFilter.select(
            unionTree,alongX,new RayCrossingQuery(0,20),1e-9,events);

        // Assert
        expectTrue(unionTreeAAdded);
        expectTrue(unionTreeBAdded);
        expectTrue(intersectionAAdded);
        expectTrue(intersectionBAdded);
        expectTrue(differenceAAdded);
        expectTrue(differenceBAdded);
        // Union keeps every operand event; Roth reports only 2 and 5.5.
        expectEq(RaySolidQueryStatus.Supported, unionTreeStatus);
        expectEq(4, events.size());
        for (int i=0;i<4;++i) expectDoubleEq(unionT[i], events.getT(i));

        // Action
        final RaySolidQueryStatus intersectionStatus = CsgCrossingMembershipFilter.select(
            intersection,alongX,new RayCrossingQuery(0,20),1e-9,events);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, intersectionStatus);
        expectEq(2, events.size());
        expectDoubleEq(3.5, events.getT(0));
        expectDoubleEq(4, events.getT(1));
        expectEq(1, events.get(0).getLeafIndex());
        expectEq(0, events.get(1).getLeafIndex());

        // Action
        final RaySolidQueryStatus differenceStatus = CsgCrossingMembershipFilter.select(
            difference,alongX,new RayCrossingQuery(0,20),1e-9,events);

        // Assert
        final CsgRayEventReference hole=events.get(1);
        expectEq(RaySolidQueryStatus.Supported, differenceStatus);
        expectEq(2, events.size());
        expectDoubleEq(2, events.getT(0));
        expectDoubleEq(3.5, events.getT(1));
        expectTrue(events.getLeaves().get(hole.getLeafIndex()).getClassification().getBoundaries().get((int)(hole.getBoundaryIndex())).isNormalReversed());
    }

    @Test
    void BoundaryMembershipKeepsCoincidentFacesAndUncertaintyFails()
    {
        // 1. Arrange
        // An uncertified sibling only matters to the certified membership test.
        final CsgMembershipTest previous=CsgCrossingMembershipFilter.getMembershipTest();
        CsgCrossingMembershipFilter.setMembershipTest(CsgMembershipTest.CERTIFIED_BALL);

        // Action / Assert
        try {
        SimpleBody first = new SimpleBody();
        SimpleBody same = new SimpleBody();
        first.setGeometry(new Box(2,2,2)); same.setGeometry(new Box(2,2,2));
        CsgBodyOperand a = new CsgBodyOperand(first);
        CsgBodyOperand c = new CsgBodyOperand(same);
        CsgTree identical = new CsgTree(CsgOperation.INTERSECTION);
        expectTrue(identical.addOperand(a)); expectTrue(identical.addOperand(c));
        CsgRaySurfaceEvents events = new CsgRaySurfaceEvents();
        // Both coincident faces satisfy the boundary-inclusive membership; Roth
        // reports a single boundary for each pair.
        expectEq(RaySolidQueryStatus.Supported, CsgCrossingMembershipFilter.select(
            identical,alongX,new RayCrossingQuery(0,20),1e-9,events));
        expectEq(4, events.size());
        expectDoubleEq(2, events.getT(0)); expectDoubleEq(2, events.getT(1));
        expectEq(0, events.get(0).getLeafIndex()); expectEq(1, events.get(1).getLeafIndex());

        UncertifiedTestBody opaque = new UncertifiedTestBody(); opaque.setGeometry(new Sphere(1));
        opaque.setPosition(new Vector3Dd(0.5,0,0));
        CsgBodyOperand u = new CsgBodyOperand(opaque);
        CsgTree uncertain = new CsgTree(CsgOperation.INTERSECTION);
        expectTrue(uncertain.addOperand(a)); expectTrue(uncertain.addOperand(u));
        expectEq(RaySolidQueryStatus.Unsupported, CsgCrossingMembershipFilter.select(
            uncertain,alongX,new RayCrossingQuery(0,20),1e-9,events));
        expectEq(0, events.size());

        // A proven exclusion by another sibling makes the uncertain one irrelevant.
        SimpleBody far = new SimpleBody(); far.setGeometry(new Sphere(0.5)); far.setPosition(new Vector3Dd(0,5,0));
        CsgBodyOperand f = new CsgBodyOperand(far);
        CsgTree excluded = new CsgTree(CsgOperation.INTERSECTION);
        expectTrue(excluded.addOperand(a)); expectTrue(excluded.addOperand(u)); expectTrue(excluded.addOperand(f));
        CsgTree probe = new CsgTree(CsgOperation.UNION);
        expectTrue(probe.addOperand(a));
        expectEq(RaySolidQueryStatus.Supported, CsgCrossingMembershipFilter.select(
            excluded,alongX,new RayCrossingQuery(0,20),1e-9,events));
        expectEq(0, events.size());
        expectEq(RaySolidQueryStatus.InvalidInput, CsgCrossingMembershipFilter.select(
            probe,alongX,new RayCrossingQuery(0,20),-1,events));
        } finally {
            CsgCrossingMembershipFilter.setMembershipTest(previous);
        }
    }
}
