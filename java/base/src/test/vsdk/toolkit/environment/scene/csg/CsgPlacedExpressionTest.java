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
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgPlacedExpressionTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgPlacedExpressionTest
{
    @Test
    void PreservesWorldToleranceUnderShearAndReflection()
    {
        // 1. Arrange
        SimpleBody sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1));
        CsgBodyOperand leaf = new CsgBodyOperand(sphere);
        CsgTree child = new CsgTree(CsgOperation.UNION);
        final boolean leafAdded = child.addOperand(leaf);
        CsgPlacedExpression placed = new CsgPlacedExpression(child);
        final Matrix4x4d shear=Matrix4x4d.identityMatrix().withVal(0,1,0.5);
        final Matrix4x4d unshear=Matrix4x4d.identityMatrix().withVal(0,1,-0.5);
        final Matrix4x4d forward=new Matrix4x4d().translation(4,-1,2).multiply(shear).multiply(new Matrix4x4d().scale(-2,1,0.5));
        final Matrix4x4d inverse=new Matrix4x4d().scale(-0.5,1,2).multiply(unshear).multiply(new Matrix4x4d().translation(-4,1,-2));
        final AffinePlacementStatus firstPlacementStatus = placed.setAffinePlacement(forward,inverse);
        CsgTree root = new CsgTree(CsgOperation.UNION);
        final boolean rootPlacedAdded = root.addOperand(placed);

        // Action
        final GeometryContainment firstContainment =
            CsgPointClassification.classify(root,forward.multiply(new Vector3Dd()),0.05);
        final GeometryContainment secondContainment =
            CsgPointClassification.classify(root,forward.multiply(new Vector3Dd()),0);
        final GeometryContainment thirdContainment =
            CsgPointClassification.classify(root,forward.multiply(new Vector3Dd(2,0,0)),0.05);
        final GeometryContainment fourthContainment =
            CsgPointClassification.classify(root,forward.multiply(new Vector3Dd(2,0,0)),0);
        final GeometryContainment fifthContainment =
            CsgPointClassification.classify(root,forward.multiply(new Vector3Dd(1,0,0)),0);
        final GeometryContainment sixthContainment =
            CsgPointClassification.classify(root,forward.multiply(new Vector3Dd(1.01,0,0)),0.1);
        final AffinePlacementStatus secondPlacementStatus =
            placed.setAffinePlacement(new Matrix4x4d().scale(0,1,1),new Matrix4x4d());
        final GeometryContainment seventhContainment =
            CsgPointClassification.classify(root,forward.multiply(new Vector3Dd()),0.05);
        final boolean childPlacedAdded = child.addOperand(placed);

        // Assert
        expectTrue(leafAdded);
        expectEq(AffinePlacementStatus.Valid, firstPlacementStatus);
        expectTrue(rootPlacedAdded);
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Inside, secondContainment);
        expectEq(GeometryContainment.Outside, thirdContainment);
        expectEq(GeometryContainment.Outside, fourthContainment);
        expectEq(GeometryContainment.Indeterminate, fifthContainment);
        expectEq(GeometryContainment.Boundary, sixthContainment);
        expectEq(AffinePlacementStatus.Invalid, secondPlacementStatus);
        expectEq(GeometryContainment.Inside, seventhContainment);
        expectFalse(childPlacedAdded);
    }

    @Test
    void NestedDifferenceUsesOrderedOrientation()
    {
        // 1. Arrange
        SimpleBody big = new SimpleBody();
        SimpleBody small = new SimpleBody();
        big.setGeometry(new Sphere(2));
        small.setGeometry(new Sphere(1));
        CsgBodyOperand a = new CsgBodyOperand(big);
        CsgBodyOperand b = new CsgBodyOperand(small);
        CsgTree difference = new CsgTree(CsgOperation.DIFFERENCE);
        final boolean aAdded = difference.addOperand(a);
        final boolean bAdded = difference.addOperand(b);
        CsgPlacedExpression placed = new CsgPlacedExpression(difference);
        final Matrix4x4d forward=new Matrix4x4d().translation(10,0,0).multiply(new Matrix4x4d().scale(2,1,1));
        final Matrix4x4d inverse=new Matrix4x4d().scale(0.5,1,1).multiply(new Matrix4x4d().translation(-10,0,0));
        final AffinePlacementStatus placementStatus = placed.setAffinePlacement(forward,inverse);
        CsgTree root = new CsgTree(CsgOperation.INTERSECTION);
        final boolean placedAdded = root.addOperand(placed);

        // Action
        final GeometryContainment firstContainment =
            CsgPointClassification.classify(root,new Vector3Dd(10,0,0),0.05);
        final GeometryContainment secondContainment =
            CsgPointClassification.classify(root,new Vector3Dd(13,0,0),0.05);
        final GeometryContainment thirdContainment =
            CsgPointClassification.classify(root,new Vector3Dd(15,0,0),0.05);

        // Assert
        expectTrue(aAdded);
        expectTrue(bAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(placedAdded);
        expectEq(GeometryContainment.Outside, firstContainment);
        expectEq(GeometryContainment.Inside, secondContainment);
        expectEq(GeometryContainment.Outside, thirdContainment);
    }

    @Test
    void TraversesMultiplePlacementsAndRetainsWitnessPath()
    {
        // 1. Arrange
        SimpleBody sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1));
        CsgBodyOperand leaf = new CsgBodyOperand(sphere);
        CsgTree inner = new CsgTree(CsgOperation.UNION);
        final boolean leafAdded = inner.addOperand(leaf);
        CsgPlacedExpression first = new CsgPlacedExpression(inner);
        final AffinePlacementStatus firstPlacementStatus = first.setAffinePlacement(
            new Matrix4x4d().translation(2,0,0),new Matrix4x4d().translation(-2,0,0));
        CsgTree middle = new CsgTree(CsgOperation.UNION);
        final boolean firstAdded = middle.addOperand(first);
        CsgPlacedExpression second = new CsgPlacedExpression(middle);
        final AffinePlacementStatus secondPlacementStatus = second.setAffinePlacement(
            new Matrix4x4d().scale(-2,1,1),new Matrix4x4d().scale(-0.5,1,1));
        CsgTree root = new CsgTree(CsgOperation.UNION);
        final boolean secondAdded = root.addOperand(second);
        CsgPointWitness witness = new CsgPointWitness();

        // Action
        final GeometryContainment firstContainment =
            CsgPointClassification.classifyWithWitness(root,new Vector3Dd(-4,0,0),0.1,witness);
        final GeometryContainment secondContainment =
            CsgPointClassification.classify(root,new Vector3Dd(2,0,0),0.1);
        final GeometryContainment thirdContainment =
            CsgPointClassification.classify(root,new Vector3Dd(-6.01,0,0),0.1);

        // Assert
        expectTrue(leafAdded);
        expectEq(AffinePlacementStatus.Valid, firstPlacementStatus);
        expectTrue(firstAdded);
        expectEq(AffinePlacementStatus.Valid, secondPlacementStatus);
        expectTrue(secondAdded);
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(3, witness.getLength());
        expectEq(second, witness.getOperand(0));
        expectEq(first, witness.getOperand(1));
        expectEq(leaf, witness.getOperand(2));
        expectEq(GeometryContainment.Outside, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
    }

    @Test
    void RotatedBoundaryKeepsItsWitness()
    {
        // 1. Arrange
        SimpleBody sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1));
        CsgBodyOperand leaf = new CsgBodyOperand(sphere);
        CsgTree child = new CsgTree(CsgOperation.UNION);
        final boolean leafAdded = child.addOperand(leaf);
        CsgPlacedExpression placed = new CsgPlacedExpression(child);
        final Matrix4x4d rotation=Matrix4x4d.identityMatrix().withVal(0,0,0).withVal(0,1,-1)
            .withVal(1,0,1).withVal(1,1,0);
        final Matrix4x4d inverseRotation=rotation.transpose();
        final Matrix4x4d forward=new Matrix4x4d().translation(2,3,0).multiply(rotation).multiply(new Matrix4x4d().scale(2,1,1));
        final Matrix4x4d inverse=new Matrix4x4d().scale(0.5,1,1).multiply(inverseRotation).multiply(new Matrix4x4d().translation(-2,-3,0));
        final AffinePlacementStatus placementStatus = placed.setAffinePlacement(forward,inverse);
        CsgTree root = new CsgTree(CsgOperation.UNION);
        final boolean placedAdded = root.addOperand(placed);
        CsgPointWitness witness = new CsgPointWitness();

        // Action
        final GeometryContainment containment = CsgPointClassification.classifyWithWitness(
            root,forward.multiply(new Vector3Dd(1,0,0)),0.1,witness);

        // Assert
        expectTrue(leafAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(placedAdded);
        expectEq(GeometryContainment.Boundary, containment);
        expectEq(2, witness.getLength());
        expectEq(placed, witness.getOperand(0));
        expectEq(leaf, witness.getOperand(1));
        expectFalse(witness.isReversed());
    }

    @Test
    void InnerProbeDoesNotHideErrors()
    {
        // 1. Arrange
        CsgTestOperand invalid = new CsgTestOperand(GeometryContainment.Indeterminate,GeometryContainment.InvalidInput,0.08);
        CsgTestOperand unsupported = new CsgTestOperand(GeometryContainment.Indeterminate,GeometryContainment.Unsupported,0.08);
        CsgTree invalidChild = new CsgTree(CsgOperation.UNION);
        CsgTree unsupportedChild = new CsgTree(CsgOperation.UNION);
        final boolean invalidAdded = invalidChild.addOperand(invalid);
        final boolean unsupportedAdded = unsupportedChild.addOperand(unsupported);
        CsgPlacedExpression placedInvalid = new CsgPlacedExpression(invalidChild);
        CsgPlacedExpression placedUnsupported = new CsgPlacedExpression(unsupportedChild);
        final Matrix4x4d forward=new Matrix4x4d().scale(2,1,1), inverse=new Matrix4x4d().scale(0.5,1,1);
        final AffinePlacementStatus placedInvalidPlacementStatus =
            placedInvalid.setAffinePlacement(forward,inverse);
        final AffinePlacementStatus placedUnsupportedPlacementStatus =
            placedUnsupported.setAffinePlacement(forward,inverse);
        CsgTree rootInvalid = new CsgTree(CsgOperation.UNION);
        CsgTree rootUnsupported = new CsgTree(CsgOperation.UNION);
        final boolean placedInvalidAdded = rootInvalid.addOperand(placedInvalid);
        final boolean placedUnsupportedAdded = rootUnsupported.addOperand(placedUnsupported);

        // Action
        final GeometryContainment rootInvalidContainment =
            CsgPointClassification.classify(rootInvalid,new Vector3Dd(),0.1);
        final GeometryContainment rootUnsupportedContainment =
            CsgPointClassification.classify(rootUnsupported,new Vector3Dd(),0.1);

        // Assert
        expectTrue(invalidAdded);
        expectTrue(unsupportedAdded);
        expectEq(AffinePlacementStatus.Valid, placedInvalidPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, placedUnsupportedPlacementStatus);
        expectTrue(placedInvalidAdded);
        expectTrue(placedUnsupportedAdded);
        expectEq(GeometryContainment.InvalidInput, rootInvalidContainment);
        expectEq(GeometryContainment.Unsupported, rootUnsupportedContainment);
    }
}
