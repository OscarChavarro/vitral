package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgStructureTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgStructureTest
{
    @Test
    void OrderedBorrowedOperandsAndNestedTreesPreserveIdentity()
    {
        // 1. Arrange
        SimpleBody first = new SimpleBody();
        SimpleBody second = new SimpleBody();
        first.setGeometry(new Sphere(1));
        second.setGeometry(new Sphere(2));
        second.setPosition(new Vector3Dd(4,0,0));
        CsgBodyOperand firstOperand = new CsgBodyOperand(first);
        CsgBodyOperand secondOperand = new CsgBodyOperand(second);
        CsgTree difference = new CsgTree(CsgOperation.DIFFERENCE);
        boolean firstOperandAdded = difference.addOperand(firstOperand);
        boolean secondOperandAdded = difference.addOperand(secondOperand);
        Matrix4x4d[] forward = {new Matrix4x4d()};
        Matrix4x4d[] inverse = {new Matrix4x4d()};

        // Action
        AffinePlacementStatus placementStatus =
            difference.getOperand(1).queryAffinePlacement(forward,inverse);

        // Assert
        expectTrue(firstOperandAdded);
        expectTrue(secondOperandAdded);
        expectEq(CsgOperation.DIFFERENCE, difference.getOperation());
        expectEq(2, difference.getOperandCount());
        expectEq(first.getGeometry(), difference.getOperand(0).getGeometry());
        expectEq(second.getGeometry(), difference.getOperand(1).getGeometry());
        expectEq(null, difference.getOperand(0).getChildExpression());
        expectDoubleEq(4, difference.getOperand(1).getAffinePlacement().multiply(new Vector3Dd()).x());
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectDoubleEq(-4, inverse[0].multiply(new Vector3Dd()).x());

        // Action
        second.setPosition(new Vector3Dd(7,0,0));

        // Assert
        expectDoubleEq(7, difference.getOperand(1).getAffinePlacement().multiply(new Vector3Dd()).x());
        expectEq(null, difference.getOperand(-1));
        expectEq(null, difference.getOperand(2));

        // Action
        boolean differenceDifferenceAdded = difference.addOperand(difference);
        CsgTree root = new CsgTree(CsgOperation.UNION);
        boolean rootDifferenceAdded = root.addOperand(difference);

        // Assert
        expectFalse(differenceDifferenceAdded);
        expectTrue(rootDifferenceAdded);
        expectEq(difference, root.getOperand(0).getChildExpression());
        expectEq(null, root.getOperand(0).getGeometry());
        expectEq(CsgOperation.DIFFERENCE, root.getOperand(0).getChildExpression().getOperation());

        // Action
        boolean rootAdded = difference.addOperand(root);

        // Assert
        expectFalse(rootAdded);
        expectEq(2, difference.getOperandCount());
    }
}
