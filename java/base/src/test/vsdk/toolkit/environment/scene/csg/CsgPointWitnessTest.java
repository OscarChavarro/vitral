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
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgPointWitnessTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgPointWitnessTest
{
    @Test
    void RecordsDecisivePathAndDifferenceOrientation()
    {
        // 1. Arrange
        SimpleBody outer = new SimpleBody();
        SimpleBody inner = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        inner.setGeometry(new Sphere(1));
        CsgBodyOperand a = new CsgBodyOperand(outer);
        CsgBodyOperand b = new CsgBodyOperand(inner);
        CsgTree difference = new CsgTree(CsgOperation.DIFFERENCE);
        final boolean aAdded = difference.addOperand(a);
        final boolean bAdded = difference.addOperand(b);
        CsgPlacedExpression placed = new CsgPlacedExpression(difference);
        final Matrix4x4d forward=new Matrix4x4d().translation(3,0,0);
        final AffinePlacementStatus placementStatus =
            placed.setAffinePlacement(forward,new Matrix4x4d().translation(-3,0,0));
        CsgTree root = new CsgTree(CsgOperation.UNION);
        final boolean placedAdded = root.addOperand(placed);
        CsgPointWitness witness = new CsgPointWitness();

        // Action
        final GeometryContainment firstContainment =
            CsgPointClassification.classifyWithWitness(root,new Vector3Dd(3,0,0),0.1,witness);

        // Assert
        expectTrue(aAdded);
        expectTrue(bAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(placedAdded);
        expectEq(GeometryContainment.Outside, firstContainment);
        expectEq(2, witness.getLength());
        expectEq(placed, witness.getOperand(0));
        expectEq(b, witness.getOperand(1));
        expectTrue(witness.isReversed());
        expectEq(null, witness.getOperand(-1));
        expectEq(null, witness.getOperand(2));

        // Action
        final GeometryContainment secondContainment =
            CsgPointClassification.classifyWithWitness(root,new Vector3Dd(4.5,0,0),0.05,witness);

        // Assert
        // Inside a difference requires both operands, so a single-leaf proof is unavailable.
        expectEq(GeometryContainment.Inside, secondContainment);
        expectFalse(witness.isAvailable());
        expectFalse(witness.isReversed());

        // Action
        final GeometryContainment thirdContainment =
            CsgPointClassification.classifyWithWitness(root,new Vector3Dd(),-1,witness);

        // Assert
        expectEq(GeometryContainment.InvalidInput, thirdContainment);
        expectFalse(witness.isAvailable());
    }

    @Test
    void CertifiesOnlyExposedBoundaries()
    {
        // 1. Arrange
        SimpleBody outer = new SimpleBody();
        SimpleBody inner = new SimpleBody();
        SimpleBody distant = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        inner.setGeometry(new Sphere(1));
        distant.setGeometry(new Sphere(1));
        distant.setPosition(new Vector3Dd(10,0,0));
        CsgBodyOperand a = new CsgBodyOperand(outer);
        CsgBodyOperand b = new CsgBodyOperand(inner);
        CsgBodyOperand c = new CsgBodyOperand(distant);
        CsgTree united = new CsgTree(CsgOperation.UNION);
        CsgTree intersected = new CsgTree(CsgOperation.INTERSECTION);
        CsgTree difference = new CsgTree(CsgOperation.DIFFERENCE);
        boolean unitedAAdded = united.addOperand(a);
        boolean cAdded = united.addOperand(c);
        boolean intersectedAAdded = intersected.addOperand(a);
        boolean firstBAdded = intersected.addOperand(b);
        boolean differenceAAdded = difference.addOperand(a);
        boolean secondBAdded = difference.addOperand(b);
        CsgPointWitness witness = new CsgPointWitness();

        // Action
        GeometryContainment firstContainment =
            CsgPointClassification.classifyWithWitness(united,new Vector3Dd(2,0,0),0.01,witness);

        // Assert
        expectTrue(unitedAAdded);
        expectTrue(cAdded);
        expectTrue(intersectedAAdded);
        expectTrue(firstBAdded);
        expectTrue(differenceAAdded);
        expectTrue(secondBAdded);
        expectEq(GeometryContainment.Boundary, firstContainment);
        expectEq(1, witness.getLength());
        expectEq(a, witness.getOperand(0));
        expectFalse(witness.isReversed());

        // Action
        GeometryContainment secondContainment =
            CsgPointClassification.classifyWithWitness(intersected,new Vector3Dd(1,0,0),0.01,witness);

        // Assert
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(1, witness.getLength());
        expectEq(b, witness.getOperand(0));
        expectFalse(witness.isReversed());

        // Action
        GeometryContainment thirdContainment =
            CsgPointClassification.classifyWithWitness(difference,new Vector3Dd(1,0,0),0.01,witness);

        // Assert
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(1, witness.getLength());
        expectEq(b, witness.getOperand(0));
        expectTrue(witness.isReversed());

        // Action
        CsgBodyOperand repeatedInner = new CsgBodyOperand(inner);
        boolean repeatedInnerAdded = difference.addOperand(repeatedInner);
        GeometryContainment fourthContainment =
            CsgPointClassification.classifyWithWitness(difference,new Vector3Dd(1,0,0),0.01,witness);

        // Assert
        expectTrue(repeatedInnerAdded);
        expectEq(GeometryContainment.Boundary, fourthContainment);
        expectEq(1, witness.getLength());
        expectEq(b, witness.getOperand(0));
        expectTrue(witness.isReversed());

        // Action
        CsgTree coincident = new CsgTree(CsgOperation.DIFFERENCE);
        boolean thirdBAdded = coincident.addOperand(b);
        boolean fourthBAdded = coincident.addOperand(b);
        GeometryContainment fifthContainment =
            CsgPointClassification.classifyWithWitness(coincident,new Vector3Dd(1,0,0),0.01,witness);

        // Assert
        expectTrue(thirdBAdded);
        expectTrue(fourthBAdded);
        expectEq(GeometryContainment.Outside, fifthContainment);
        expectFalse(witness.isAvailable());
    }
}
