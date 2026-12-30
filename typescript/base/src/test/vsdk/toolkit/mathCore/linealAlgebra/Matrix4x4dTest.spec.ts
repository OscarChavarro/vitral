// Translation of java/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4dTest.java
import { describe, expect, it } from "vitest";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

const EPS = 1.0e-9;

describe("Matrix4x4dTest", () => {
    const translationCases = (): [Matrix4x4d, Vector3Dd, Vector3Dd][] => [
        [new Matrix4x4d().translation(5.0, -2.0, 1.5), new Vector3Dd(1.0, 2.0, 3.0), new Vector3Dd(6.0, 0.0, 4.5)],
        [
            new Matrix4x4d().translation(0.0, 0.0, 0.0),
            new Vector3Dd(1.0e-12, -1.0e-12, 0.0),
            new Vector3Dd(1.0e-12, -1.0e-12, 0.0),
        ],
    ];

    it.each(translationCases())(
        "given_translationMatrix_when_multiplyingPoint_then_coordinatesAreTranslated %#",
        (translation, point, expected) => {
            // Action
            const moved = translation.multiply(point);

            // Assert
            expect(moved.epsilonEquals(expected, 1.0e-9)).toBe(true);
        },
    );

    const axisRotationCases = (): [number, Vector3Dd, Vector3Dd, Vector3Dd][] => [
        [Math.PI / 2.0, new Vector3Dd(0.0, 0.0, 1.0), new Vector3Dd(1.0, 0.0, 0.0), new Vector3Dd(0.0, 1.0, 0.0)],
        [Math.PI / 3.0, new Vector3Dd(0.0, 0.0, 0.0), new Vector3Dd(2.0, -1.0, 0.5), new Vector3Dd(2.0, -1.0, 0.5)],
    ];

    it.each(axisRotationCases())(
        "given_axisRotation_when_axisIsDegenerateOrValid_then_itBehavesAsExpected %#",
        (angle, axis, input, expected) => {
            // 1. Arrange
            const rotation = new Matrix4x4d().axisRotation(angle, axis);

            // Action
            const result = rotation.multiply(input);

            // Assert
            expect(result.epsilonEquals(expected, 1.0e-8)).toBe(true);
        },
    );

    it("given_rotationMatrix_when_convertingToQuaternionAndBack_then_rotationStaysEquivalent", () => {
        // 1. Arrange
        const rotation = new Matrix4x4d().axisRotation(Math.PI / 3.0, 0.0, 0.0, 1.0);

        const ref = new Vector3Dd(1.0, 0.0, 0.0);

        // Action
        const q = rotation.exportToQuaternion().normalized();
        const rebuilt = new Matrix4x4d().importFromQuaternion(q);
        const r1 = rotation.multiply(ref);
        const r2 = rebuilt.multiply(ref);

        // Assert
        expect(r2.epsilonEquals(r1, 1.0e-6)).toBe(true);
    });

    it("given_affineMatrix_when_inverting_then_productIsIdentity", () => {
        // Action
        const matrix = new Matrix4x4d().scale(2.0, 3.0, 4.0).multiply(new Matrix4x4d().translation(5.0, -1.0, 2.0));

        const inverse = matrix.invert();
        const identity = matrix.multiply(inverse);
        const isClose = identity.epsilonEquals(new Matrix4x4d(), 1.0e-6);

        // Assert
        expect(isClose).toBe(true);
    });

    it("given_matrix_when_withoutTranslation_then_translationIsRemovedOnly", () => {
        // Action
        const matrix = new Matrix4x4d().translation(3.0, -2.0, 5.0).multiply(new Matrix4x4d().scale(2.0, 2.0, 2.0));

        const noTranslation = matrix.withoutTranslation();
        const translation = noTranslation.extractTranslation();

        // Assert
        expect(translation.epsilonEquals(new Vector3Dd(0.0, 0.0, 0.0), EPS)).toBe(true);
    });

    it("given_closeMatrices_when_epsilonEquals_then_itDependsOnTolerance", () => {
        // 1. Arrange
        const a = new Matrix4x4d();

        // Action
        const b = a.withVal(0, 1, 1.0e-7);
        const isFirstClose = a.epsilonEquals(b, 1.0e-6);
        const isSecondClose = a.epsilonEquals(b, 1.0e-9);

        // Assert
        expect(isFirstClose).toBe(true);
        expect(isSecondClose).toBe(false);

        // Action / Assert
        expect(() => a.epsilonEquals(b, -1.0)).toThrow(IllegalArgumentException);
    });

    it("given_identityMatrix_when_multiplied_then_itActsAsNeutralElement", () => {
        // Action
        const identity = Matrix4x4d.identityMatrix();
        const matrix = new Matrix4x4d().translation(2.0, -3.0, 1.0).multiply(new Matrix4x4d().scale(1.5, 2.0, 0.5));
        const isFirstClose = identity.multiply(matrix).epsilonEquals(matrix, EPS);
        const isSecondClose = matrix.multiply(identity).epsilonEquals(matrix, EPS);

        // Assert
        expect(isFirstClose).toBe(true);
        expect(isSecondClose).toBe(true);
    });

    it("given_identityAndScale_when_checkingDeterminant_then_valuesAreExpected", () => {
        // 1. Arrange
        const identity = Matrix4x4d.identityMatrix();
        const scale = new Matrix4x4d().scale(2.0, 3.0, 4.0);

        // Action
        const identityDeterminant = identity.determinant();
        const scaleDeterminant = scale.determinant();

        // Assert
        expect(Math.abs(identityDeterminant - 1.0)).toBeLessThanOrEqual(EPS);
        expect(Math.abs(scaleDeterminant - 24.0)).toBeLessThanOrEqual(1.0e-9);
    });

    it("given_anyMatrix_when_transposedTwice_then_originalIsRecovered", () => {
        // Action
        const matrix = new Matrix4x4d().withVal(0, 1, 2.0).withVal(1, 2, -3.0).withVal(2, 3, 4.0).withVal(3, 0, -1.0);

        const rebuilt = matrix.transpose().transpose();
        const isClose = rebuilt.epsilonEquals(matrix, EPS);

        // Assert
        expect(isClose).toBe(true);
    });

    it.each([0.005, 0.001, 10000])("inverts a scale of factor %d", (factor) => {
        // Action
        const inverse = new Matrix4x4d().scale(factor, factor, factor).invert();

        // Assert
        for (let i = 0; i < 3; i++) expect(inverse.get(i, i) * factor).toBeCloseTo(1, 9);
        expect(inverse.get(3, 3)).toBeCloseTo(1, 9);
    });

    it("does not invert a singular matrix", () => {
        // 1. Arrange
        const flat = new Matrix4x4d().scale(1, 1, 0);

        // Action / Assert
        expect(() => flat.invert()).toThrow(VSDKFatalException);
    });
});
