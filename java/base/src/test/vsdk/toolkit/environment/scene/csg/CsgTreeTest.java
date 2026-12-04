package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgTreeTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgTreeTest
{
    @Test
    void OperationEditsAreStructureEdits()
    {
        // 1. Arrange
        CsgTree tree = new CsgTree(CsgOperation.UNION);
        long[] before = {0}, after = {0};

        // Action
        boolean beforeVersionAvailable = tree.queryStructureVersion(before);
        tree.setOperation(CsgOperation.INTERSECTION);
        boolean afterVersionAvailable = tree.queryStructureVersion(after);

        // Assert
        expectTrue(beforeVersionAvailable);
        expectTrue(afterVersionAvailable);
        expectEq(CsgOperation.INTERSECTION, tree.getOperation());
        expectNe(before[0], after[0]);
    }
}
