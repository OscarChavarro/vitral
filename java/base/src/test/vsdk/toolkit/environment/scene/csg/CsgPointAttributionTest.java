package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgPointAttributionTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgPointAttributionTest
{
    @Test
    void ReportsAllCoincidentOwnersAndDifferenceOrientation()
    {
        // 1. Arrange
        SimpleBody outer = new SimpleBody();
        SimpleBody inner = new SimpleBody();
        SimpleBody equalInner = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        inner.setGeometry(new Sphere(1));
        equalInner.setGeometry(new Sphere(1));
        CsgBodyOperand a = new CsgBodyOperand(outer);
        CsgBodyOperand b = new CsgBodyOperand(inner);
        CsgBodyOperand c = new CsgBodyOperand(equalInner);
        CsgTree united = new CsgTree(CsgOperation.UNION);
        CsgTree difference = new CsgTree(CsgOperation.DIFFERENCE);
        boolean unitedBAdded = united.addOperand(b);
        boolean unitedCAdded = united.addOperand(c);
        boolean aAdded = difference.addOperand(a);
        boolean differenceBAdded = difference.addOperand(b);
        boolean differenceCAdded = difference.addOperand(c);
        CsgPointAttribution owners = new CsgPointAttribution();

        // Action
        GeometryContainment unitedContainment =
            CsgPointClassification.classifyWithAttribution(united,new Vector3Dd(1,0,0),0.01,owners);

        // Assert
        expectTrue(unitedBAdded);
        expectTrue(unitedCAdded);
        expectTrue(aAdded);
        expectTrue(differenceBAdded);
        expectTrue(differenceCAdded);
        expectEq(GeometryContainment.Boundary, unitedContainment);
        expectTrue(owners.isComplete());
        expectEq(2, owners.getCount());
        expectEq(b, owners.getOwner(0).getOperand(0));
        expectEq(c, owners.getOwner(1).getOperand(0));
        expectFalse(owners.getOwner(0).isReversed());
        expectFalse(owners.getOwner(1).isReversed());

        // Action
        GeometryContainment differenceContainment =
            CsgPointClassification.classifyWithAttribution(difference,new Vector3Dd(1,0,0),0.01,owners);

        // Assert
        expectEq(GeometryContainment.Boundary, differenceContainment);
        expectEq(2, owners.getCount());
        expectTrue(owners.getOwner(0).isReversed());
        expectTrue(owners.getOwner(1).isReversed());
        expectEq(null, owners.getOwner(2));
    }

    @Test
    void ExcludesHiddenCancellationAndRejectsAmbiguity()
    {
        // 1. Arrange
        SimpleBody hidden = new SimpleBody();
        SimpleBody visible = new SimpleBody();
        SimpleBody nearby = new SimpleBody();
        hidden.setGeometry(new Sphere(1));
        visible.setGeometry(new Sphere(1));
        nearby.setGeometry(new Sphere(1));
        nearby.setPosition(new Vector3Dd(0.0001,0,0));
        CsgBodyOperand a = new CsgBodyOperand(hidden);
        CsgBodyOperand b = new CsgBodyOperand(visible);
        CsgBodyOperand c = new CsgBodyOperand(nearby);
        CsgTree cancelled = new CsgTree(CsgOperation.DIFFERENCE);
        boolean firstAAdded = cancelled.addOperand(a);
        boolean secondAAdded = cancelled.addOperand(a);
        CsgTree root = new CsgTree(CsgOperation.UNION);
        boolean cancelledAdded = root.addOperand(cancelled);
        boolean rootBAdded = root.addOperand(b);
        CsgPointAttribution owners = new CsgPointAttribution();

        // Action
        GeometryContainment rootContainment =
            CsgPointClassification.classifyWithAttribution(root,new Vector3Dd(1,0,0),0.01,owners);

        // Assert
        expectTrue(firstAAdded);
        expectTrue(secondAAdded);
        expectTrue(cancelledAdded);
        expectTrue(rootBAdded);
        expectEq(GeometryContainment.Boundary, rootContainment);
        expectEq(1, owners.getCount());
        expectEq(b, owners.getOwner(0).getOperand(0));

        // Action
        CsgTree ambiguous = new CsgTree(CsgOperation.UNION);
        boolean ambiguousBAdded = ambiguous.addOperand(b);
        boolean cAdded = ambiguous.addOperand(c);
        GeometryContainment ambiguousContainment =
            CsgPointClassification.classifyWithAttribution(ambiguous,new Vector3Dd(1,0,0),0.01,owners);

        // Assert
        expectTrue(ambiguousBAdded);
        expectTrue(cAdded);
        expectEq(GeometryContainment.Indeterminate, ambiguousContainment);
        expectFalse(owners.isComplete());
        expectEq(0, owners.getCount());
    }

    @Test
    void RetainsPlacedNestedDifferenceOwners()
    {
        // 1. Arrange
        SimpleBody outer = new SimpleBody();
        SimpleBody inner = new SimpleBody();
        SimpleBody duplicate = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        inner.setGeometry(new Sphere(1));
        duplicate.setGeometry(new Sphere(1));
        CsgBodyOperand a = new CsgBodyOperand(outer);
        CsgBodyOperand b = new CsgBodyOperand(inner);
        CsgBodyOperand c = new CsgBodyOperand(duplicate);
        CsgTree child = new CsgTree(CsgOperation.DIFFERENCE);
        boolean aAdded = child.addOperand(a);
        boolean bAdded = child.addOperand(b);
        boolean cAdded = child.addOperand(c);
        CsgPlacedExpression placed = new CsgPlacedExpression(child);
        AffinePlacementStatus placementStatus = placed.setAffinePlacement(
            new Matrix4x4d().translation(3,0,0).multiply(new Matrix4x4d().scale(2,1,1)),
            new Matrix4x4d().scale(0.5,1,1).multiply(new Matrix4x4d().translation(-3,0,0)));
        CsgTree root = new CsgTree(CsgOperation.UNION);
        boolean placedAdded = root.addOperand(placed);
        CsgPointAttribution owners = new CsgPointAttribution();

        // Action
        GeometryContainment containment =
            CsgPointClassification.classifyWithAttribution(root,new Vector3Dd(5,0,0),0.1,owners);

        // Assert
        expectTrue(aAdded);
        expectTrue(bAdded);
        expectTrue(cAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(placedAdded);
        expectEq(GeometryContainment.Boundary, containment);
        expectEq(2, owners.getCount());
        expectEq(placed, owners.getOwner(0).getOperand(0));
        expectEq(b, owners.getOwner(0).getOperand(1));
        expectEq(placed, owners.getOwner(1).getOperand(0));
        expectEq(c, owners.getOwner(1).getOperand(1));
        expectTrue(owners.getOwner(0).isReversed());
        expectTrue(owners.getOwner(1).isReversed());
    }
}
