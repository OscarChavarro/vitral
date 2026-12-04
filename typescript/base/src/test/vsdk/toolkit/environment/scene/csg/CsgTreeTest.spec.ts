// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgTreeTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectNe, expectTrue } from "../../../GTestAssertions.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";

describe("CsgTreeTest", () => {
    it("OperationEditsAreStructureEdits", () => {
        // 1. Arrange
        const tree = new CsgTree(CsgOperation.UNION);
        const before: number[] = [0];
        const after: number[] = [0];

        // Action
        const hasBeforeVersion = tree.queryStructureVersion(before);
        tree.setOperation(CsgOperation.INTERSECTION);
        const hasAfterVersion = tree.queryStructureVersion(after);

        // Assert
        expectTrue(hasBeforeVersion);
        expectTrue(hasAfterVersion);
        expectEq(CsgOperation.INTERSECTION, tree.getOperation());
        expectNe(before[0], after[0]);
    });
});
