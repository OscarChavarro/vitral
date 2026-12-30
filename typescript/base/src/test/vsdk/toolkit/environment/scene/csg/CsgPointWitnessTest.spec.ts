// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgPointWitnessTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../../GTestAssertions.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgPlacedExpression } from "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.js";
import { CsgPointClassification } from "vsdk/toolkit/environment/scene/csg/CsgPointClassification.js";
import { CsgPointWitness } from "vsdk/toolkit/environment/scene/csg/CsgPointWitness.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("CsgPointWitnessTest", () => {
    it("RecordsDecisivePathAndDifferenceOrientation", () => {
        // 1. Arrange
        const outer = new SimpleBody();
        const inner = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        inner.setGeometry(new Sphere(1));
        const a = new CsgBodyOperand(outer);
        const b = new CsgBodyOperand(inner);
        const difference = new CsgTree(CsgOperation.DIFFERENCE);
        const isAAdded = difference.addOperand(a);
        const isBAdded = difference.addOperand(b);
        const placed = new CsgPlacedExpression(difference);
        const forward = new Matrix4x4d().translation(3, 0, 0);
        const placementStatus = placed.setAffinePlacement(forward, new Matrix4x4d().translation(-3, 0, 0));
        const root = new CsgTree(CsgOperation.UNION);
        const isPlacedAdded = root.addOperand(placed);
        const witness = new CsgPointWitness();

        // Action
        const firstContainment = CsgPointClassification.classifyWithWitness(root, new Vector3Dd(3, 0, 0), 0.1, witness);

        // Assert
        expectTrue(isAAdded);
        expectTrue(isBAdded);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(isPlacedAdded);
        expectEq(GeometryContainment.Outside, firstContainment);
        expectEq(2, witness.getLength());
        expectEq(placed, witness.getOperand(0));
        expectEq(b, witness.getOperand(1));
        expectTrue(witness.isReversed());
        expectEq(null, witness.getOperand(-1));
        expectEq(null, witness.getOperand(2));

        // Action
        const secondContainment = CsgPointClassification.classifyWithWitness(
            root,
            new Vector3Dd(4.5, 0, 0),
            0.05,
            witness,
        );

        // Assert
        // Inside a difference requires both operands, so a single-leaf proof is unavailable.
        expectEq(GeometryContainment.Inside, secondContainment);
        expectFalse(witness.isAvailable());
        expectFalse(witness.isReversed());

        // Action
        const thirdContainment = CsgPointClassification.classifyWithWitness(root, new Vector3Dd(), -1, witness);

        // Assert
        expectEq(GeometryContainment.InvalidInput, thirdContainment);
        expectFalse(witness.isAvailable());
    });

    it("CertifiesOnlyExposedBoundaries", () => {
        // 1. Arrange
        const outer = new SimpleBody();
        const inner = new SimpleBody();
        const distant = new SimpleBody();
        outer.setGeometry(new Sphere(2));
        inner.setGeometry(new Sphere(1));
        distant.setGeometry(new Sphere(1));
        distant.setPosition(new Vector3Dd(10, 0, 0));
        const a = new CsgBodyOperand(outer);
        const b = new CsgBodyOperand(inner);
        const c = new CsgBodyOperand(distant);
        const united = new CsgTree(CsgOperation.UNION);
        const intersected = new CsgTree(CsgOperation.INTERSECTION);
        const difference = new CsgTree(CsgOperation.DIFFERENCE);
        const isUnitedAAdded = united.addOperand(a);
        const isCAdded = united.addOperand(c);
        const isIntersectedAAdded = intersected.addOperand(a);
        const isIntersectedBAdded = intersected.addOperand(b);
        const isDifferenceAAdded = difference.addOperand(a);
        const isDifferenceBAdded = difference.addOperand(b);
        const witness = new CsgPointWitness();

        // Action
        const unitedContainment = CsgPointClassification.classifyWithWitness(
            united,
            new Vector3Dd(2, 0, 0),
            0.01,
            witness,
        );

        // Assert
        expectTrue(isUnitedAAdded);
        expectTrue(isCAdded);
        expectTrue(isIntersectedAAdded);
        expectTrue(isIntersectedBAdded);
        expectTrue(isDifferenceAAdded);
        expectTrue(isDifferenceBAdded);
        expectEq(GeometryContainment.Boundary, unitedContainment);
        expectEq(1, witness.getLength());
        expectEq(a, witness.getOperand(0));
        expectFalse(witness.isReversed());

        // Action
        const intersectedContainment = CsgPointClassification.classifyWithWitness(
            intersected,
            new Vector3Dd(1, 0, 0),
            0.01,
            witness,
        );

        // Assert
        expectEq(GeometryContainment.Boundary, intersectedContainment);
        expectEq(1, witness.getLength());
        expectEq(b, witness.getOperand(0));
        expectFalse(witness.isReversed());

        // Action
        const thirdContainment = CsgPointClassification.classifyWithWitness(
            difference,
            new Vector3Dd(1, 0, 0),
            0.01,
            witness,
        );
        const repeatedInner = new CsgBodyOperand(inner);
        const isRepeatedInnerAdded = difference.addOperand(repeatedInner);

        // Assert
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(1, witness.getLength());
        expectEq(b, witness.getOperand(0));
        expectTrue(witness.isReversed());
        expectTrue(isRepeatedInnerAdded);

        // Action
        const fourthContainment = CsgPointClassification.classifyWithWitness(
            difference,
            new Vector3Dd(1, 0, 0),
            0.01,
            witness,
        );
        const coincident = new CsgTree(CsgOperation.DIFFERENCE);
        const isThirdBAdded = coincident.addOperand(b);
        const isFourthBAdded = coincident.addOperand(b);

        // Assert
        expectEq(GeometryContainment.Boundary, fourthContainment);
        expectEq(1, witness.getLength());
        expectEq(b, witness.getOperand(0));
        expectTrue(witness.isReversed());
        expectTrue(isThirdBAdded);
        expectTrue(isFourthBAdded);

        // Action
        const coincidentContainment = CsgPointClassification.classifyWithWitness(
            coincident,
            new Vector3Dd(1, 0, 0),
            0.01,
            witness,
        );

        // Assert
        expectEq(GeometryContainment.Outside, coincidentContainment);
        expectFalse(witness.isAvailable());
    });
});
