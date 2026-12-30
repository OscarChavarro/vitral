// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgPlacedExpressionTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../../GTestAssertions.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgPlacedExpression } from "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.js";
import { CsgPointClassification } from "vsdk/toolkit/environment/scene/csg/CsgPointClassification.js";
import { CsgPointWitness } from "vsdk/toolkit/environment/scene/csg/CsgPointWitness.js";
import { CsgTestOperand } from "./CsgTestOperand.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("CsgPlacedExpressionTest", () => {
    it("PreservesWorldToleranceUnderShearAndReflection", () => {
        // 1. Arrange
        const sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1));
        const leaf = new CsgBodyOperand(sphere);
        const child = new CsgTree(CsgOperation.UNION);
        const isLeafAdded = child.addOperand(leaf);
        const placed = new CsgPlacedExpression(child);
        const shear = Matrix4x4d.identityMatrix().withVal(0, 1, 0.5);
        const unshear = Matrix4x4d.identityMatrix().withVal(0, 1, -0.5);
        const forward = new Matrix4x4d()
            .translation(4, -1, 2)
            .multiply(shear)
            .multiply(new Matrix4x4d().scale(-2, 1, 0.5));
        const inverse = new Matrix4x4d()
            .scale(-0.5, 1, 2)
            .multiply(unshear)
            .multiply(new Matrix4x4d().translation(-4, 1, -2));
        const inversePlacementStatus = placed.setAffinePlacement(forward, inverse);
        const root = new CsgTree(CsgOperation.UNION);
        const isRootPlacedAdded = root.addOperand(placed);

        // Action
        const firstContainment = CsgPointClassification.classify(root, forward.multiply(new Vector3Dd()), 0.05);
        const secondContainment = CsgPointClassification.classify(root, forward.multiply(new Vector3Dd()), 0);
        const thirdContainment = CsgPointClassification.classify(root, forward.multiply(new Vector3Dd(2, 0, 0)), 0.05);
        const fourthContainment = CsgPointClassification.classify(root, forward.multiply(new Vector3Dd(2, 0, 0)), 0);
        const fifthContainment = CsgPointClassification.classify(root, forward.multiply(new Vector3Dd(1, 0, 0)), 0);
        const sixthContainment = CsgPointClassification.classify(
            root,
            forward.multiply(new Vector3Dd(1.01, 0, 0)),
            0.1,
        );
        const secondPlacementStatus = placed.setAffinePlacement(new Matrix4x4d().scale(0, 1, 1), new Matrix4x4d());
        const seventhContainment = CsgPointClassification.classify(root, forward.multiply(new Vector3Dd()), 0.05);
        const isChildPlacedAdded = child.addOperand(placed);

        // Assert
        expectTrue(isLeafAdded);
        expectEq(AffinePlacementStatus.Valid, inversePlacementStatus);
        expectTrue(isRootPlacedAdded);
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Inside, secondContainment);
        expectEq(GeometryContainment.Outside, thirdContainment);
        expectEq(GeometryContainment.Outside, fourthContainment);
        expectEq(GeometryContainment.Indeterminate, fifthContainment);
        expectEq(GeometryContainment.Boundary, sixthContainment);
        expectEq(AffinePlacementStatus.Invalid, secondPlacementStatus);
        expectEq(GeometryContainment.Inside, seventhContainment);
        expectFalse(isChildPlacedAdded);
    });

    it("NestedDifferenceUsesOrderedOrientation", () => {
        // 1. Arrange
        const big = new SimpleBody();
        const small = new SimpleBody();
        big.setGeometry(new Sphere(2));
        small.setGeometry(new Sphere(1));
        const a = new CsgBodyOperand(big);
        const b = new CsgBodyOperand(small);
        const difference = new CsgTree(CsgOperation.DIFFERENCE);
        const isAAdded = difference.addOperand(a);
        const isBAdded = difference.addOperand(b);
        const placed = new CsgPlacedExpression(difference);
        const forward = new Matrix4x4d().translation(10, 0, 0).multiply(new Matrix4x4d().scale(2, 1, 1));
        const inverse = new Matrix4x4d().scale(0.5, 1, 1).multiply(new Matrix4x4d().translation(-10, 0, 0));
        const placementStatus = placed.setAffinePlacement(forward, inverse);
        const root = new CsgTree(CsgOperation.INTERSECTION);
        const isPlacedAdded = root.addOperand(placed);

        // Action
        const firstContainment = CsgPointClassification.classify(root, new Vector3Dd(10, 0, 0), 0.05);
        const secondContainment = CsgPointClassification.classify(root, new Vector3Dd(13, 0, 0), 0.05);
        const thirdContainment = CsgPointClassification.classify(root, new Vector3Dd(15, 0, 0), 0.05);

        // Assert
        expectTrue(isAAdded);
        expectTrue(isBAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(isPlacedAdded);
        expectEq(GeometryContainment.Outside, firstContainment);
        expectEq(GeometryContainment.Inside, secondContainment);
        expectEq(GeometryContainment.Outside, thirdContainment);
    });

    it("TraversesMultiplePlacementsAndRetainsWitnessPath", () => {
        // 1. Arrange
        const sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1));
        const leaf = new CsgBodyOperand(sphere);
        const inner = new CsgTree(CsgOperation.UNION);
        const isLeafAdded = inner.addOperand(leaf);
        const first = new CsgPlacedExpression(inner);
        const firstPlacementStatus = first.setAffinePlacement(
            new Matrix4x4d().translation(2, 0, 0),
            new Matrix4x4d().translation(-2, 0, 0),
        );
        const middle = new CsgTree(CsgOperation.UNION);
        const isFirstAdded = middle.addOperand(first);
        const second = new CsgPlacedExpression(middle);
        const secondPlacementStatus = second.setAffinePlacement(
            new Matrix4x4d().scale(-2, 1, 1),
            new Matrix4x4d().scale(-0.5, 1, 1),
        );
        const root = new CsgTree(CsgOperation.UNION);
        const isSecondAdded = root.addOperand(second);
        const witness = new CsgPointWitness();

        // Action
        const witnessContainment = CsgPointClassification.classifyWithWitness(
            root,
            new Vector3Dd(-4, 0, 0),
            0.1,
            witness,
        );
        const secondContainment = CsgPointClassification.classify(root, new Vector3Dd(2, 0, 0), 0.1);
        const thirdContainment = CsgPointClassification.classify(root, new Vector3Dd(-6.01, 0, 0), 0.1);

        // Assert
        expectTrue(isLeafAdded);
        expectEq(AffinePlacementStatus.Valid, firstPlacementStatus);
        expectTrue(isFirstAdded);
        expectEq(AffinePlacementStatus.Valid, secondPlacementStatus);
        expectTrue(isSecondAdded);
        expectEq(GeometryContainment.Inside, witnessContainment);
        expectEq(3, witness.getLength());
        expectEq(second, witness.getOperand(0));
        expectEq(first, witness.getOperand(1));
        expectEq(leaf, witness.getOperand(2));
        expectEq(GeometryContainment.Outside, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
    });

    it("RotatedBoundaryKeepsItsWitness", () => {
        // 1. Arrange
        const sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1));
        const leaf = new CsgBodyOperand(sphere);
        const child = new CsgTree(CsgOperation.UNION);
        const isLeafAdded = child.addOperand(leaf);
        const placed = new CsgPlacedExpression(child);
        const rotation = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0)
            .withVal(0, 1, -1)
            .withVal(1, 0, 1)
            .withVal(1, 1, 0);
        const inverseRotation = rotation.transpose();
        const forward = new Matrix4x4d()
            .translation(2, 3, 0)
            .multiply(rotation)
            .multiply(new Matrix4x4d().scale(2, 1, 1));
        const inverse = new Matrix4x4d()
            .scale(0.5, 1, 1)
            .multiply(inverseRotation)
            .multiply(new Matrix4x4d().translation(-2, -3, 0));
        const placementStatus = placed.setAffinePlacement(forward, inverse);
        const root = new CsgTree(CsgOperation.UNION);
        const isPlacedAdded = root.addOperand(placed);
        const witness = new CsgPointWitness();

        // Action
        const containment = CsgPointClassification.classifyWithWitness(
            root,
            forward.multiply(new Vector3Dd(1, 0, 0)),
            0.1,
            witness,
        );

        // Assert
        expectTrue(isLeafAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(isPlacedAdded);
        expectEq(GeometryContainment.Boundary, containment);
        expectEq(2, witness.getLength());
        expectEq(placed, witness.getOperand(0));
        expectEq(leaf, witness.getOperand(1));
        expectFalse(witness.isReversed());
    });

    it("InnerProbeDoesNotHideErrors", () => {
        // 1. Arrange
        const invalid = new CsgTestOperand(GeometryContainment.Indeterminate, GeometryContainment.InvalidInput, 0.08);
        const unsupported = new CsgTestOperand(
            GeometryContainment.Indeterminate,
            GeometryContainment.Unsupported,
            0.08,
        );
        const invalidChild = new CsgTree(CsgOperation.UNION);
        const unsupportedChild = new CsgTree(CsgOperation.UNION);
        const isInvalidAdded = invalidChild.addOperand(invalid);
        const isUnsupportedAdded = unsupportedChild.addOperand(unsupported);
        const placedInvalid = new CsgPlacedExpression(invalidChild);
        const placedUnsupported = new CsgPlacedExpression(unsupportedChild);
        const forward = new Matrix4x4d().scale(2, 1, 1);
        const inverse = new Matrix4x4d().scale(0.5, 1, 1);
        const placedInvalidPlacementStatus = placedInvalid.setAffinePlacement(forward, inverse);
        const placedUnsupportedPlacementStatus = placedUnsupported.setAffinePlacement(forward, inverse);
        const rootInvalid = new CsgTree(CsgOperation.UNION);
        const rootUnsupported = new CsgTree(CsgOperation.UNION);
        const isPlacedInvalidAdded = rootInvalid.addOperand(placedInvalid);
        const isPlacedUnsupportedAdded = rootUnsupported.addOperand(placedUnsupported);

        // Action
        const rootInvalidContainment = CsgPointClassification.classify(rootInvalid, new Vector3Dd(), 0.1);
        const rootUnsupportedContainment = CsgPointClassification.classify(rootUnsupported, new Vector3Dd(), 0.1);

        // Assert
        expectTrue(isInvalidAdded);
        expectTrue(isUnsupportedAdded);
        expectEq(AffinePlacementStatus.Valid, placedInvalidPlacementStatus);
        expectEq(AffinePlacementStatus.Valid, placedUnsupportedPlacementStatus);
        expectTrue(isPlacedInvalidAdded);
        expectTrue(isPlacedUnsupportedAdded);
        expectEq(GeometryContainment.InvalidInput, rootInvalidContainment);
        expectEq(GeometryContainment.Unsupported, rootUnsupportedContainment);
    });
});
