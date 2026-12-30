package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.environment.scene.csg.CsgTestRays.alongX;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgRayWorkspaceTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgRayWorkspaceTest
{
    @Test
    void ReusedStorageGivesFreshResults()
    {
        // 1. Arrange
        SimpleBody outer = new SimpleBody();
        SimpleBody hole = new SimpleBody();
        SimpleBody side = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        hole.setGeometry(new Sphere(1));
        side.setGeometry(new Box(1,1,1));
        side.setPosition(new Vector3Dd(1.5,0,0));
        CsgBodyOperand a = new CsgBodyOperand(outer);
        CsgBodyOperand b = new CsgBodyOperand(hole);
        CsgBodyOperand c = new CsgBodyOperand(side);
        CsgTree shell = new CsgTree(CsgOperation.DIFFERENCE);
        CsgTree small = new CsgTree(CsgOperation.UNION);
        CsgRayWorkspace workspace = new CsgRayWorkspace();
        CsgRayClassification reused = new CsgRayClassification();

        // Action
        final boolean shellAAdded = shell.addOperand(a);
        final boolean shellBAdded = shell.addOperand(b);
        final boolean cAdded = shell.addOperand(c);
        final boolean smallBAdded = small.addOperand(b);

        // Assert
        expectTrue(shellAAdded);
        expectTrue(shellBAdded);
        expectTrue(cAdded);
        expectTrue(smallBAdded);

        final CsgTree[] order = {shell,small,shell,small,shell};

        for (int i=0;i<5;++i) {
            // 1. Arrange
            CsgRayClassification fresh = new CsgRayClassification();
            final Ray ray=Ray.fromAffine(new Vector3Dd(-5,0.1*i,0),new Vector3Dd(1,0,0));

            // Action
            final RaySolidQueryStatus firstStatus =
                CsgRothRayClassifier.classify(order[i],ray,new RayCrossingQuery(0,20),fresh);
            final RaySolidQueryStatus secondStatus =
                CsgRothRayClassifier.classify(order[i],ray,new RayCrossingQuery(0,20),workspace,reused);

            // Assert
            expectEq(RaySolidQueryStatus.Supported, firstStatus);
            expectEq(RaySolidQueryStatus.Supported, secondStatus);
            expectEq(fresh.getSolid().getBoundaries().size(), reused.getSolid().getBoundaries().size());
            expectEq(fresh.getSolid().getInsideSegments().size(), reused.getSolid().getInsideSegments().size());
            expectEq(fresh.getLeaves().size(), reused.getLeaves().size());
            for (long k=0;k<fresh.getSolid().getBoundaries().size();++k) {
                expectEq(fresh.getSolid().getBoundaries().get((int)(k)).getT(), reused.getSolid().getBoundaries().get((int)(k)).getT());
                expectEq(fresh.getSolid().getBoundaries().get((int)(k)).isNormalReversed(), reused.getSolid().getBoundaries().get((int)(k)).isNormalReversed());
                expectEq(fresh.getSolid().getBoundaries().get((int)(k)).getInstanceCount(), reused.getSolid().getBoundaries().get((int)(k)).getInstanceCount());
                expectEq(fresh.getOwnerCount(k), reused.getOwnerCount(k));
                expectEq(fresh.getOwner(k,0).getLeafIndex(), reused.getOwner(k,0).getLeafIndex());
            }
            for (long k=0;k<fresh.getLeaves().size();++k)
                expectEq(fresh.getLeaves().get(k).getPath().getLength(), reused.getLeaves().get(k).getPath().getLength());
        }

        // Action
        CsgTestOperand uncertain = new CsgTestOperand(GeometryContainment.Indeterminate);
        CsgTree failing = new CsgTree(CsgOperation.UNION);
        final boolean failingAAdded = failing.addOperand(a);
        final boolean uncertainAdded = failing.addOperand(uncertain);
        final RaySolidQueryStatus thirdStatus =
            CsgRothRayClassifier.classify(failing,alongX,new RayCrossingQuery(0,20),workspace,reused);

        // Assert
        expectTrue(failingAAdded);
        expectTrue(uncertainAdded);
        expectEq(RaySolidQueryStatus.Unsupported, thirdStatus);
        expectEq(0, reused.getLeaves().size());
        expectEq(0, reused.getSolid().getInsideSegments().size());
        expectFalse(reused.getVersions().isCaptured());
    }
}
