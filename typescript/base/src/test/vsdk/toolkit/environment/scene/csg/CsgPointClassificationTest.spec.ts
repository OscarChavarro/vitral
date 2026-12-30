// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgPointClassificationTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectTrue } from "../../../GTestAssertions.js";
import { CsgBodyOperand } from "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgPointClassification } from "vsdk/toolkit/environment/scene/csg/CsgPointClassification.js";
import { CsgTestOperand } from "./CsgTestOperand.js";
import { CsgTree } from "vsdk/toolkit/environment/scene/csg/CsgTree.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("CsgPointClassificationTest", () => {
    it("PlacedSpheresAndNestedBooleanOperations", () => {
        // 1. Arrange
        const a = new SimpleBody();
        const b = new SimpleBody();
        a.setGeometry(new Sphere(2));
        b.setGeometry(new Sphere(1));
        b.setPosition(new Vector3Dd(1, 0, 0));
        const aOperand = new CsgBodyOperand(a);
        const bOperand = new CsgBodyOperand(b);
        const united = new CsgTree(CsgOperation.UNION);
        const intersected = new CsgTree(CsgOperation.INTERSECTION);
        const difference = new CsgTree(CsgOperation.DIFFERENCE);
        const isUnitedAOperandAdded = united.addOperand(aOperand);
        const isUnitedBOperandAdded = united.addOperand(bOperand);
        const isIntersectedAOperandAdded = intersected.addOperand(aOperand);
        const isIntersectedBOperandAdded = intersected.addOperand(bOperand);
        const isDifferenceAOperandAdded = difference.addOperand(aOperand);
        const isDifferenceBOperandAdded = difference.addOperand(bOperand);
        const empty = new CsgTree(CsgOperation.UNION);

        // Action
        const firstContainment = CsgPointClassification.classify(united, new Vector3Dd(-1, 0, 0), 0.1);
        const secondContainment = CsgPointClassification.classify(united, new Vector3Dd(4, 0, 0), 0.1);
        const thirdContainment = CsgPointClassification.classify(intersected, new Vector3Dd(1, 0, 0), 0.1);
        const fourthContainment = CsgPointClassification.classify(intersected, new Vector3Dd(-1, 0, 0), 0.1);
        const fifthContainment = CsgPointClassification.classify(difference, new Vector3Dd(-1, 0, 0), 0.1);
        const sixthContainment = CsgPointClassification.classify(difference, new Vector3Dd(1, 0, 0), 0.1);
        const seventhContainment = CsgPointClassification.classify(difference, new Vector3Dd(0, 0, 0), 0.1);
        const nested = new CsgTree(CsgOperation.INTERSECTION);
        const isUnitedAdded = nested.addOperand(united);
        const isNestedAOperandAdded = nested.addOperand(aOperand);
        const eighthContainment = CsgPointClassification.classify(nested, new Vector3Dd(-1, 0, 0), 0.1);
        const ninthContainment = CsgPointClassification.classify(nested, new Vector3Dd(), -1);
        const emptyContainment = CsgPointClassification.classify(empty, new Vector3Dd(), 0);

        // Assert
        expectTrue(isUnitedAOperandAdded);
        expectTrue(isUnitedBOperandAdded);
        expectTrue(isIntersectedAOperandAdded);
        expectTrue(isIntersectedBOperandAdded);
        expectTrue(isDifferenceAOperandAdded);
        expectTrue(isDifferenceBOperandAdded);
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Outside, secondContainment);
        expectEq(GeometryContainment.Inside, thirdContainment);
        expectEq(GeometryContainment.Outside, fourthContainment);
        expectEq(GeometryContainment.Inside, fifthContainment);
        expectEq(GeometryContainment.Outside, sixthContainment);
        expectEq(GeometryContainment.Boundary, seventhContainment);
        expectTrue(isUnitedAdded);
        expectTrue(isNestedAOperandAdded);
        expectEq(GeometryContainment.Inside, eighthContainment);
        expectEq(GeometryContainment.InvalidInput, ninthContainment);
        expectEq(GeometryContainment.InvalidInput, emptyContainment);
    });

    it("PreservesUncertaintyAndProvesMaskedResults", () => {
        // 1. Arrange
        const inside = new CsgTestOperand(GeometryContainment.Inside);
        const outside = new CsgTestOperand(GeometryContainment.Outside);
        const boundary = new CsgTestOperand(GeometryContainment.Boundary);
        const unknown = new CsgTestOperand(GeometryContainment.Indeterminate);
        const unsupported = new CsgTestOperand(GeometryContainment.Unsupported);
        const invalid = new CsgTestOperand(GeometryContainment.InvalidInput);
        const hiddenBoundary = new CsgTree(CsgOperation.UNION);
        const exposedBoundary = new CsgTree(CsgOperation.UNION);
        const isHiddenBoundaryInsideAdded = hiddenBoundary.addOperand(inside);
        const isHiddenBoundaryAdded = hiddenBoundary.addOperand(boundary);
        const isExposedBoundaryOutsideAdded = exposedBoundary.addOperand(outside);
        const isExposedBoundaryAdded = exposedBoundary.addOperand(boundary);

        // Action
        const hiddenBoundaryContainment = CsgPointClassification.classify(hiddenBoundary, new Vector3Dd(), 0.1);
        const exposedBoundaryContainment = CsgPointClassification.classify(exposedBoundary, new Vector3Dd(), 0.1);
        const unknownUnion = new CsgTree(CsgOperation.UNION);
        const unknownIntersection = new CsgTree(CsgOperation.INTERSECTION);
        const isUnknownUnionOutsideAdded = unknownUnion.addOperand(outside);
        const isUnknownUnionUnknownAdded = unknownUnion.addOperand(unknown);
        const isUnknownIntersectionInsideAdded = unknownIntersection.addOperand(inside);
        const isUnsupportedAdded = unknownIntersection.addOperand(unsupported);
        const unknownUnionContainment = CsgPointClassification.classify(unknownUnion, new Vector3Dd(), 0.1);
        const unknownIntersectionContainment = CsgPointClassification.classify(
            unknownIntersection,
            new Vector3Dd(),
            0.1,
        );
        const decisive = new CsgTree(CsgOperation.INTERSECTION);
        const malformed = new CsgTree(CsgOperation.UNION);
        const isDecisiveOutsideAdded = decisive.addOperand(outside);
        const isDecisiveUnknownAdded = decisive.addOperand(unknown);
        const isMalformedInsideAdded = malformed.addOperand(inside);
        const isInvalidAdded = malformed.addOperand(invalid);
        const decisiveContainment = CsgPointClassification.classify(decisive, new Vector3Dd(), 0.1);
        const malformedContainment = CsgPointClassification.classify(malformed, new Vector3Dd(), 0.1);

        // Assert
        expectTrue(isHiddenBoundaryInsideAdded);
        expectTrue(isHiddenBoundaryAdded);
        expectTrue(isExposedBoundaryOutsideAdded);
        expectTrue(isExposedBoundaryAdded);
        expectEq(GeometryContainment.Inside, hiddenBoundaryContainment);
        expectEq(GeometryContainment.Boundary, exposedBoundaryContainment);
        expectTrue(isUnknownUnionOutsideAdded);
        expectTrue(isUnknownUnionUnknownAdded);
        expectTrue(isUnknownIntersectionInsideAdded);
        expectTrue(isUnsupportedAdded);
        expectEq(GeometryContainment.Indeterminate, unknownUnionContainment);
        expectEq(GeometryContainment.Unsupported, unknownIntersectionContainment);
        expectTrue(isDecisiveOutsideAdded);
        expectTrue(isDecisiveUnknownAdded);
        expectTrue(isMalformedInsideAdded);
        expectTrue(isInvalidAdded);
        expectEq(GeometryContainment.Outside, decisiveContainment);
        expectEq(GeometryContainment.InvalidInput, malformedContainment);
    });
});
