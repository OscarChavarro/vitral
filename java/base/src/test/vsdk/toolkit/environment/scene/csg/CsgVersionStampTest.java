package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.environment.scene.csg.CsgTestRays.alongX;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgVersionStampTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgVersionStampTest
{
    @Test
    void ResultsDetectEditsOfBorrowedOperands()
    {
        // 1. Arrange
        SimpleBody left = new SimpleBody();
        SimpleBody right = new SimpleBody();
        left.setGeometry(new Sphere(1));
        right.setGeometry(new Sphere(1));
        right.setPosition(new Vector3Dd(1.5,0,0));
        CsgBodyOperand a = new CsgBodyOperand(left);
        CsgBodyOperand b = new CsgBodyOperand(right);
        CsgTree inner = new CsgTree(CsgOperation.UNION);
        boolean innerAAdded = inner.addOperand(a);
        boolean bAdded = inner.addOperand(b);
        CsgPlacedExpression placed = new CsgPlacedExpression(inner);
        CsgTree root = new CsgTree(CsgOperation.UNION);
        boolean placedAdded = root.addOperand(placed);
        CsgRayClassification result = new CsgRayClassification();

        // Action
        RaySolidQueryStatus firstStatus =
            CsgRothRayClassifier.classify(root,alongX,new RayCrossingQuery(0,20),result);

        // Assert
        expectTrue(innerAAdded);
        expectTrue(bAdded);
        expectTrue(placedAdded);
        expectEq(RaySolidQueryStatus.Supported, firstStatus);
        expectTrue(result.getVersions().isComplete());
        expectTrue(result.getVersions().isCurrent());

        // Action
        right.setPosition(new Vector3Dd(1.4,0,0));

        // Assert
        expectFalse(result.getVersions().isCurrent());

        // Action
        RaySolidQueryStatus secondStatus =
            CsgRothRayClassifier.classify(root,alongX,new RayCrossingQuery(0,20),result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, secondStatus);
        expectTrue(result.getVersions().isCurrent());

        // Action
        AffinePlacementStatus placementStatus = placed.setAffinePlacement(
            new Matrix4x4d().translation(1,0,0),new Matrix4x4d().translation(-1,0,0));

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectFalse(result.getVersions().isCurrent());

        // Action
        RaySolidQueryStatus thirdStatus =
            CsgRothRayClassifier.classify(root,alongX,new RayCrossingQuery(0,20),result);
        SimpleBody extra = new SimpleBody();
        extra.setGeometry(new Sphere(0.5));
        CsgBodyOperand c = new CsgBodyOperand(extra);
        boolean cAdded = inner.addOperand(c);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, thirdStatus);
        expectTrue(cAdded);
        expectFalse(result.getVersions().isCurrent());

        // Action
        CsgPointProof proof = new CsgPointProof();
        GeometryContainment containment =
            CsgPointClassification.classifyWithProof(root,new Vector3Dd(1,0,0),0.01,proof);

        // Assert
        expectEq(GeometryContainment.Inside, containment);
        expectTrue(proof.isAvailable());
        expectTrue(proof.getVersions().isCurrent());

        // Action
        left.setPosition(new Vector3Dd(0,0.1,0));

        // Assert
        expectFalse(proof.getVersions().isCurrent());

        // Action
        CsgRaySurfaceEvents events = new CsgRaySurfaceEvents();
        RaySolidQueryStatus fourthStatus = CsgCrossingMembershipFilter.select(
            root,alongX,new RayCrossingQuery(0,20),1e-9,events);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, fourthStatus);
        expectTrue(events.getVersions().isCurrent());

        // Action
        extra.setPosition(new Vector3Dd(0,0.2,0));

        // Assert
        expectFalse(events.getVersions().isCurrent());

        // Action
        // A view that does not track its edits can never be proven current.
        CsgTestOperand untracked = new CsgTestOperand(GeometryContainment.Inside);
        CsgTree opaque = new CsgTree(CsgOperation.UNION);
        boolean opaqueAAdded = opaque.addOperand(a);
        boolean untrackedAdded = opaque.addOperand(untracked);
        CsgVersionStamp stamp = new CsgVersionStamp();
        boolean captured = stamp.capture(opaque);

        // Assert
        expectTrue(opaqueAAdded);
        expectTrue(untrackedAdded);
        expectTrue(captured);
        expectTrue(stamp.isCaptured());
        expectFalse(stamp.isComplete());
        expectFalse(stamp.isCurrent());
    }
}
