// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgPointAttributionTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../../GTestAssertions.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgPlacedExpression } from "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.js";
import { CsgPointAttribution } from "vsdk/toolkit/environment/scene/csg/CsgPointAttribution.js";
import { CsgPointClassification } from "vsdk/toolkit/environment/scene/csg/CsgPointClassification.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("CsgPointAttributionTest", () => {
    it("ReportsAllCoincidentOwnersAndDifferenceOrientation", () => {
        // 1. Arrange
        const outer = new SimpleBody();
        const inner = new SimpleBody();
        const equalInner = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        inner.setGeometry(new Sphere(1));
        equalInner.setGeometry(new Sphere(1));
        const a = new CsgBodyOperand(outer);
        const b = new CsgBodyOperand(inner);
        const c = new CsgBodyOperand(equalInner);
        const united = new CsgTree(CsgOperation.UNION);
        const difference = new CsgTree(CsgOperation.DIFFERENCE);
        const isUnitedBAdded = united.addOperand(b);
        const isUnitedCAdded = united.addOperand(c);
        const isAAdded = difference.addOperand(a);
        const isDifferenceBAdded = difference.addOperand(b);
        const isDifferenceCAdded = difference.addOperand(c);
        const owners = new CsgPointAttribution();

        // Action
        const unitedContainment = CsgPointClassification.classifyWithAttribution(
            united,
            new Vector3Dd(1, 0, 0),
            0.01,
            owners,
        );

        // Assert
        expectTrue(isUnitedBAdded);
        expectTrue(isUnitedCAdded);
        expectTrue(isAAdded);
        expectTrue(isDifferenceBAdded);
        expectTrue(isDifferenceCAdded);
        expectEq(GeometryContainment.Boundary, unitedContainment);
        expectTrue(owners.isComplete());
        expectEq(2, owners.getCount());
        expectEq(b, owners.getOwner(0)!.getOperand(0));
        expectEq(c, owners.getOwner(1)!.getOperand(0));
        expectFalse(owners.getOwner(0)!.isReversed());
        expectFalse(owners.getOwner(1)!.isReversed());

        // Action
        const differenceContainment = CsgPointClassification.classifyWithAttribution(
            difference,
            new Vector3Dd(1, 0, 0),
            0.01,
            owners,
        );

        // Assert
        expectEq(GeometryContainment.Boundary, differenceContainment);
        expectEq(2, owners.getCount());
        expectTrue(owners.getOwner(0)!.isReversed());
        expectTrue(owners.getOwner(1)!.isReversed());
        expectEq(null, owners.getOwner(2));
    });

    it("ExcludesHiddenCancellationAndRejectsAmbiguity", () => {
        // 1. Arrange
        const hidden = new SimpleBody();
        const visible = new SimpleBody();
        const nearby = new SimpleBody();
        hidden.setGeometry(new Sphere(1));
        visible.setGeometry(new Sphere(1));
        nearby.setGeometry(new Sphere(1));
        nearby.setPosition(new Vector3Dd(0.0001, 0, 0));
        const a = new CsgBodyOperand(hidden);
        const b = new CsgBodyOperand(visible);
        const c = new CsgBodyOperand(nearby);
        const cancelled = new CsgTree(CsgOperation.DIFFERENCE);
        const isFirstAAdded = cancelled.addOperand(a);
        const isSecondAAdded = cancelled.addOperand(a);
        const root = new CsgTree(CsgOperation.UNION);
        const isCancelledAdded = root.addOperand(cancelled);
        const isRootBAdded = root.addOperand(b);
        const owners = new CsgPointAttribution();

        // Action
        const rootContainment = CsgPointClassification.classifyWithAttribution(
            root,
            new Vector3Dd(1, 0, 0),
            0.01,
            owners,
        );
        const ambiguous = new CsgTree(CsgOperation.UNION);
        const isAmbiguousBAdded = ambiguous.addOperand(b);
        const isCAdded = ambiguous.addOperand(c);

        // Assert
        expectTrue(isFirstAAdded);
        expectTrue(isSecondAAdded);
        expectTrue(isCancelledAdded);
        expectTrue(isRootBAdded);
        expectEq(GeometryContainment.Boundary, rootContainment);
        expectEq(1, owners.getCount());
        expectEq(b, owners.getOwner(0)!.getOperand(0));
        expectTrue(isAmbiguousBAdded);
        expectTrue(isCAdded);

        // Action
        const ambiguousContainment = CsgPointClassification.classifyWithAttribution(
            ambiguous,
            new Vector3Dd(1, 0, 0),
            0.01,
            owners,
        );

        // Assert
        expectEq(GeometryContainment.Indeterminate, ambiguousContainment);
        expectFalse(owners.isComplete());
        expectEq(0, owners.getCount());
    });

    it("RetainsPlacedNestedDifferenceOwners", () => {
        // 1. Arrange
        const outer = new SimpleBody();
        const inner = new SimpleBody();
        const duplicate = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        inner.setGeometry(new Sphere(1));
        duplicate.setGeometry(new Sphere(1));
        const a = new CsgBodyOperand(outer);
        const b = new CsgBodyOperand(inner);
        const c = new CsgBodyOperand(duplicate);
        const child = new CsgTree(CsgOperation.DIFFERENCE);
        const isAAdded = child.addOperand(a);
        const isBAdded = child.addOperand(b);
        const isCAdded = child.addOperand(c);
        const placed = new CsgPlacedExpression(child);
        const placementStatus = placed.setAffinePlacement(
            new Matrix4x4d().translation(3, 0, 0).multiply(new Matrix4x4d().scale(2, 1, 1)),
            new Matrix4x4d().scale(0.5, 1, 1).multiply(new Matrix4x4d().translation(-3, 0, 0)),
        );
        const root = new CsgTree(CsgOperation.UNION);
        const isPlacedAdded = root.addOperand(placed);
        const owners = new CsgPointAttribution();

        // Action
        const containment = CsgPointClassification.classifyWithAttribution(root, new Vector3Dd(5, 0, 0), 0.1, owners);

        // Assert
        expectTrue(isAAdded);
        expectTrue(isBAdded);
        expectTrue(isCAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(isPlacedAdded);
        expectEq(GeometryContainment.Boundary, containment);
        expectEq(2, owners.getCount());
        expectEq(placed, owners.getOwner(0)!.getOperand(0));
        expectEq(b, owners.getOwner(0)!.getOperand(1));
        expectEq(placed, owners.getOwner(1)!.getOperand(0));
        expectEq(c, owners.getOwner(1)!.getOperand(1));
        expectTrue(owners.getOwner(0)!.isReversed());
        expectTrue(owners.getOwner(1)!.isReversed());
    });
});
