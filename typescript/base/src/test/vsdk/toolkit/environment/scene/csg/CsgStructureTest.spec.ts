// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgStructureTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse, expectTrue } from "../../../GTestAssertions.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("CsgStructureTest", () => {
    it("OrderedBorrowedOperandsAndNestedTreesPreserveIdentity", () => {
        // 1. Arrange
        const first = new SimpleBody();
        const second = new SimpleBody();
        first.setGeometry(new Sphere(1));
        second.setGeometry(new Sphere(2));
        second.setPosition(new Vector3Dd(4, 0, 0));
        const firstOperand = new CsgBodyOperand(first);
        const secondOperand = new CsgBodyOperand(second);
        const difference = new CsgTree(CsgOperation.DIFFERENCE);
        const forward = [new Matrix4x4d()];
        const inverse = [new Matrix4x4d()];

        // Action
        const isFirstOperandAdded = difference.addOperand(firstOperand);
        const isSecondOperandAdded = difference.addOperand(secondOperand);

        // Assert
        expectTrue(isFirstOperandAdded);
        expectTrue(isSecondOperandAdded);
        expectEq(CsgOperation.DIFFERENCE, difference.getOperation());
        expectEq(2, difference.getOperandCount());
        expectEq(first.getGeometry(), difference.getOperand(0)!.getGeometry());
        expectEq(second.getGeometry(), difference.getOperand(1)!.getGeometry());
        expectEq(null, difference.getOperand(0)!.getChildExpression());
        expectDoubleEq(4, difference.getOperand(1)!.getAffinePlacement().multiply(new Vector3Dd()).x());

        // Action
        const placementStatus = difference.getOperand(1)!.queryAffinePlacement(forward, inverse);
        second.setPosition(new Vector3Dd(7, 0, 0));

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectDoubleEq(-4, inverse[0]!.multiply(new Vector3Dd()).x());
        expectDoubleEq(7, difference.getOperand(1)!.getAffinePlacement().multiply(new Vector3Dd()).x());
        expectEq(null, difference.getOperand(-1));
        expectEq(null, difference.getOperand(2));

        // Action
        const isFirstDifferenceAdded = difference.addOperand(difference);
        const root = new CsgTree(CsgOperation.UNION);
        const isRootDifferenceAdded = root.addOperand(difference);

        // Assert
        expectFalse(isFirstDifferenceAdded);
        expectTrue(isRootDifferenceAdded);
        expectEq(difference, root.getOperand(0)!.getChildExpression());
        expectEq(null, root.getOperand(0)!.getGeometry());
        expectEq(CsgOperation.DIFFERENCE, root.getOperand(0)!.getChildExpression()!.getOperation());

        // Action
        const isRootAdded = difference.addOperand(root);

        // Assert
        expectFalse(isRootAdded);
        expectEq(2, difference.getOperandCount());
    });
});
