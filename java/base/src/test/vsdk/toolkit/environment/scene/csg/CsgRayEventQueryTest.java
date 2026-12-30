package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgRayEventQueryTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgRayEventQueryTest
{
    @Test
    void GroupsExactTiesWithoutMergingNearbyEvents()
    {
        // 1. Arrange
        SimpleBody same = new SimpleBody();
        SimpleBody shifted = new SimpleBody();
        same.setGeometry(new Sphere(1));
        shifted.setGeometry(new Sphere(1));
        shifted.setPosition(new Vector3Dd(0.000001,0,0));
        CsgBodyOperand a = new CsgBodyOperand(same);
        CsgBodyOperand alias = new CsgBodyOperand(same);
        CsgBodyOperand b = new CsgBodyOperand(shifted);
        CsgTree root = new CsgTree(CsgOperation.UNION);
        boolean aAdded = root.addOperand(a);
        boolean aliasAdded = root.addOperand(alias);
        boolean bAdded = root.addOperand(b);
        CsgRayLeafBatch leaves = new CsgRayLeafBatch();
        CsgRayEventBatch groups = new CsgRayEventBatch();

        // Action
        RaySolidQueryStatus firstStatus = CsgRayLeafQuery.query(root,
            Ray.fromAffine(new Vector3Dd(-3,0,0),new Vector3Dd(1,0,0)),new RayCrossingQuery(0,10),leaves);
        RaySolidQueryStatus secondStatus = CsgRayEventQuery.group(leaves,groups);
        leaves.get(2).getClassification().getInsideSegments().clear();

        // Assert
        expectTrue(aAdded);
        expectTrue(aliasAdded);
        expectTrue(bAdded);
        expectEq(RaySolidQueryStatus.Supported, firstStatus);
        expectEq(RaySolidQueryStatus.Supported, secondStatus);
        expectEq(4, groups.size());
        expectDoubleEq(2, groups.get(0).getT());
        expectDoubleEq(4, groups.get(2).getT());
        expectEq(2, groups.get(0).size());
        expectEq(2, groups.get(2).size());
        expectEq(0, groups.get(0).get(0).getLeafIndex());
        expectEq(0, groups.get(0).get(0).getBoundaryIndex());
        expectEq(1, groups.get(0).get(1).getLeafIndex());
        expectEq(0, groups.get(0).get(1).getBoundaryIndex());
        expectEq(2, groups.get(1).get(0).getLeafIndex());
        expectGt(groups.get(1).getT(), groups.get(0).getT());
        expectGt(groups.get(3).getT(), groups.get(2).getT());

        // Action
        RaySolidQueryStatus thirdStatus = CsgRayEventQuery.group(leaves,groups);

        // Assert
        expectEq(RaySolidQueryStatus.Indeterminate, thirdStatus);
        expectEq(0, groups.size());
    }

    @Test
    void EmptyLeafBoundariesProduceEmptyEventBatch()
    {
        // 1. Arrange
        SimpleBody solid = new SimpleBody();
        solid.setGeometry(new Sphere(1));
        CsgBodyOperand operand = new CsgBodyOperand(solid);
        CsgTree root = new CsgTree(CsgOperation.UNION);
        boolean operandAdded = root.addOperand(operand);
        CsgRayLeafBatch leaves = new CsgRayLeafBatch();
        CsgRayEventBatch groups = new CsgRayEventBatch();

        // Action
        RaySolidQueryStatus rootStatus = CsgRayLeafQuery.query(root,
            Ray.fromAffine(new Vector3Dd(0,0,0),new Vector3Dd(1,0,0)),new RayCrossingQuery(0,0.5),leaves);

        // Assert
        expectTrue(operandAdded);
        expectEq(RaySolidQueryStatus.Supported, rootStatus);
        expectEq(1, leaves.size());
        expectTrue(leaves.get(0).getClassification().getInsideSegments().get(0));

        // Action
        RaySolidQueryStatus leavesStatus = CsgRayEventQuery.group(leaves,groups);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, leavesStatus);
        expectEq(0, groups.size());
    }
}
