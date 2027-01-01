// Translation of java/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4fTest.java
import { describe, expect, it } from "vitest";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Matrix4x4f } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.js";
import { Quaterniond } from "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.js";
import { Quaternionf } from "vsdk/toolkit/mathCore/linealAlgebra/Quaternionf.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Vector3Df } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.js";
import { Vector4Df } from "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.js";
import { expectNear } from "../../GTestAssertions.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { NullPointerException } from "java/lang/NullPointerException.js";

const f = Math.fround;

const EPS = f(1.0e-5);

describe("Matrix4x4fTest", () => {
    const translationCases = (): [Matrix4x4f, Vector3Df, Vector3Df][] => [
        [new Matrix4x4f().translation(5.0, -2.0, 1.5), new Vector3Df(1.0, 2.0, 3.0), new Vector3Df(6.0, 0.0, 4.5)],
        [
            new Matrix4x4f().translation(0.0, 0.0, 0.0),
            new Vector3Df(f(1.0e-5), f(-1.0e-5), 0.0),
            new Vector3Df(f(1.0e-5), f(-1.0e-5), 0.0),
        ],
    ];

    it.each(translationCases())(
        "given_translationMatrix_when_multiplyingPoint_then_coordinatesAreTranslated %#",
        (translation, point, expected) => {
            // Action
            const moved = translation.multiply(point);
            const value = f(1.0e-4);

            // Assert
            expect(moved.epsilonEquals(expected, value)).toBe(true);
        },
    );

    const axisRotationCases = (): [number, Vector3Df, Vector3Df, Vector3Df][] => [
        [f(Math.PI / 2.0), new Vector3Df(0.0, 0.0, 1.0), new Vector3Df(1.0, 0.0, 0.0), new Vector3Df(0.0, 1.0, 0.0)],
        [f(Math.PI / 3.0), new Vector3Df(0.0, 0.0, 0.0), new Vector3Df(2.0, -1.0, 0.5), new Vector3Df(2.0, -1.0, 0.5)],
    ];

    it.each(axisRotationCases())(
        "given_axisRotation_when_axisIsDegenerateOrValid_then_itBehavesAsExpected %#",
        (angle, axis, input, expected) => {
            // 1. Arrange
            const rotation = new Matrix4x4f().axisRotation(angle, axis);

            // Action
            const result = rotation.multiply(input);
            const value = f(1.0e-4);

            // Assert
            expect(result.epsilonEquals(expected, value)).toBe(true);
        },
    );

    it("given_rotationMatrix_when_convertingToQuaternionAndBack_then_rotationStaysEquivalent", () => {
        // 1. Arrange
        const rotation = new Matrix4x4f().axisRotation(f(Math.PI / 3.0), 0.0, 0.0, 1.0);

        const ref = new Vector3Df(1.0, 0.0, 0.0);

        // Action
        const q = rotation.exportToQuaternion().normalized();
        const rebuilt = new Matrix4x4f().importFromQuaternion(q);
        const r1 = rotation.multiply(ref);
        const r2 = rebuilt.multiply(ref);
        const value = f(1.0e-4);

        // Assert
        expect(r2.epsilonEquals(r1, value)).toBe(true);
    });

    it("given_affineMatrix_when_inverting_then_productIsIdentity", () => {
        // Action
        const matrix = new Matrix4x4f().scale(2.0, 3.0, 4.0).multiply(new Matrix4x4f().translation(5.0, -1.0, 2.0));

        const inverse = matrix.invert();
        const identity = matrix.multiply(inverse);
        const isClose = identity.epsilonEquals(new Matrix4x4f(), f(1.0e-4));

        // Assert
        expect(isClose).toBe(true);
    });

    it("given_matrix_when_withoutTranslation_then_translationIsRemovedOnly", () => {
        // Action
        const matrix = new Matrix4x4f().translation(3.0, -2.0, 5.0).multiply(new Matrix4x4f().scale(2.0, 2.0, 2.0));

        const noTranslation = matrix.withoutTranslation();
        const translation = noTranslation.extractTranslation();

        // Assert
        expect(translation.epsilonEquals(new Vector3Df(0.0, 0.0, 0.0), EPS)).toBe(true);
    });

    it("given_closeMatrices_when_epsilonEquals_then_itDependsOnTolerance", () => {
        // 1. Arrange
        const a = new Matrix4x4f();

        // Action
        const b = a.withVal(0, 1, f(1.0e-4));
        const isFirstClose = a.epsilonEquals(b, f(1.0e-3));
        const isSecondClose = a.epsilonEquals(b, f(1.0e-6));

        // Assert
        expect(isFirstClose).toBe(true);
        expect(isSecondClose).toBe(false);

        // Action / Assert
        expect(() => a.epsilonEquals(b, -1.0)).toThrow(IllegalArgumentException);
    });

    it("given_identityMatrix_when_multiplied_then_itActsAsNeutralElement", () => {
        // Action
        const identity = Matrix4x4f.identityMatrix();
        const matrix = new Matrix4x4f().translation(2.0, -3.0, 1.0).multiply(new Matrix4x4f().scale(1.5, 2.0, 0.5));
        const isFirstClose = identity.multiply(matrix).epsilonEquals(matrix, EPS);
        const isSecondClose = matrix.multiply(identity).epsilonEquals(matrix, EPS);

        // Assert
        expect(isFirstClose).toBe(true);
        expect(isSecondClose).toBe(true);
    });

    it("given_identityAndScale_when_checkingDeterminant_then_valuesAreExpected", () => {
        // 1. Arrange
        const identity = Matrix4x4f.identityMatrix();
        const scale = new Matrix4x4f().scale(2.0, 3.0, 4.0);

        // Action
        const identityDeterminant = identity.determinant();
        const scaleDeterminant = scale.determinant();
        const value = f(1.0e-3);

        // Assert
        expect(Math.abs(identityDeterminant - 1.0)).toBeLessThanOrEqual(EPS);
        expect(Math.abs(scaleDeterminant - 24.0)).toBeLessThanOrEqual(value);
    });

    it("given_anyMatrix_when_transposedTwice_then_originalIsRecovered", () => {
        // Action
        const matrix = new Matrix4x4f().withVal(0, 1, 2.0).withVal(1, 2, -3.0).withVal(2, 3, 4.0).withVal(3, 0, -1.0);

        const rebuilt = matrix.transpose().transpose();
        const isClose = rebuilt.epsilonEquals(matrix, EPS);

        // Assert
        expect(isClose).toBe(true);
    });

    // Ports of the Matrix4x4fTest cases of `cpp/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4fTest.cpp`;
    // each test method is named `<cpp suite>_<cpp test>`.

    it("StoresFloatsExactly", () => {
        // 1. Arrange
        // 0.1f is not a double-rounded value: it must come back bit for bit
        const values = [
            [0.1, 0.2, 0.3, 0.4],
            [1.0 / 3.0, 2.0, 3.0, 4.0],
            [5.0, 6.0, 7.0, 8.0],
            [9.0, 10.0, 11.0, 12.0],
        ].map((row) => row.map(f));
        const m = new Matrix4x4f(values);

        // Action
        const changed = m.withVal(2, 1, 0.7);
        const value = f(0.7);

        // Assert
        for (let i = 0; i < 4; i++) {
            for (let j = 0; j < 4; j++) {
                expect(m.get(i, j)).toBe(values[i]![j]!);
            }
        }
        expect(changed.get(2, 1)).toBe(value);
    });
    it("ProductsComputeInFloatFromTheFirstTerm", () => {
        // 1. Arrange
        const a = [
            [0.1, 0.2, 0.3, 0.4],
            [0.5, 0.6, 0.7, 0.8],
            [0.9, 1.1, 1.2, 1.3],
            [1.4, 1.5, 1.6, 1.7],
        ].map((row) => row.map(f));
        const b = [
            [1.7, 0.3, 0.11, 2.0],
            [0.13, 1.9, 0.4, 0.5],
            [0.6, 0.23, 1.3, 0.7],
            [0.8, 0.9, 0.31, 1.0],
        ].map((row) => row.map(f));
        const p = new Matrix4x4f(a).multiply(new Matrix4x4f(b));

        // Action / Assert
        for (let i = 0; i < 4; i++) {
            for (let j = 0; j < 4; j++) {
                const expected = f(
                    f(f(f(a[i]![0]! * b[0]![j]!) + f(a[i]![1]! * b[1]![j]!)) + f(a[i]![2]! * b[2]![j]!)) +
                        f(a[i]![3]! * b[3]![j]!),
                );
                expect(p.get(i, j)).toBe(expected);
            }
        }

        // Action
        const v = new Matrix4x4f(a).multiply(new Vector4Df(0.3, -1.1, 2.5, 1.0));
        const firstValue = f(
            f(f(f(a[0]![0]! * f(0.3)) + f(a[0]![1]! * f(-1.1))) + f(a[0]![2]! * f(2.5))) + f(a[0]![3]! * f(1.0)),
        );
        const secondValue = f(
            f(f(f(a[3]![0]! * f(0.3)) + f(a[3]![1]! * f(-1.1))) + f(a[3]![2]! * f(2.5))) + f(a[3]![3]! * f(1.0)),
        );

        // Assert
        expect(v.x()).toBe(firstValue);
        expect(v.w()).toBe(secondValue);
    });
    it("RotationProjectionAndInverse", () => {
        // 1. Arrange
        const r = new Matrix4x4f().axisRotation(f(Math.PI / 2.0), 0, 0, 1);

        // Action
        const product = r.multiply(new Vector3Df(1, 0, 0));
        const isFirstClose = r.multiply(r.transpose()).epsilonEquals(new Matrix4x4f(), 1e-6);

        const o = new Matrix4x4f().orthogonalProjection(-2, 2, -1, 1, 1, 10);
        const od = new Matrix4x4d().orthogonalProjection(-2, 2, -1, 1, 1, 10);

        const m = new Matrix4x4f().axisRotation(0.3, 1, 2, 3).multiply(new Matrix4x4f().translation(1, -2, 0.5));
        const isSecondClose = m.multiply(m.invert()).epsilonEquals(new Matrix4x4f(), 1e-5);
        const determinant = m.determinant();
        const value = f(1e-5);
        const translation = m.withoutTranslation().extractTranslation();

        // Assert
        expect(product.epsilonEquals(new Vector3Df(0, 1, 0), 1e-6)).toBe(true);
        expect(isFirstClose).toBe(true);
        for (let i = 0; i < 4; i++) {
            for (let j = 0; j < 4; j++) {
                expectNear(o.get(i, j), od.get(i, j), 1e-6);
            }
        }
        expect(isSecondClose).toBe(true);
        expectNear(determinant, 1.0, value);
        expect(translation.equals(new Vector3Df(0, 0, 0))).toBe(true);
    });
    it("QuaternionRoundTrip", () => {
        // 1. Arrange
        const r = new Matrix4x4f().axisRotation(0.7, 0.0, 1.0, 0.0);

        // Action
        const isClose = r.importFromQuaternion(r.exportToQuaternion()).epsilonEquals(r, 1e-5);

        // Assert
        expect(isClose).toBe(true);
    });

    it.each([0.005, 0.001, 10000])("inverts a scale of factor %d", (factor) => {
        // Action
        const inverse = new Matrix4x4f().scale(factor, factor, factor).invert();

        // Assert
        for (let i = 0; i < 3; i++) expect(inverse.get(i, i) * factor).toBeCloseTo(1, 3);
        expect(inverse.get(3, 3)).toBeCloseTo(1, 3);
    });

    it("does not invert a singular matrix", () => {
        // 1. Arrange
        const flat = new Matrix4x4f().scale(1, 1, 0);

        // Action / Assert
        expect(() => flat.invert()).toThrow(VSDKFatalException);
    });

    /// This quaternion takes x to y, y to z and z to x
    it("given_quaternionAndTranslation_when_converted_then_itHasTheAxesOfTheTurnAndTheTranslation", () => {
        // 1. Arrange
        const turn = new Quaternionf(new Vector3Df(0.5, 0.5, 0.5), 0.5);

        // Action
        const matrix = Matrix4x4f.fromQuaternion(turn, new Vector3Df(5.0, -2.0, 1.5));

        // Assert
        expect(matrix.toArrayCopy()).toEqual([
            [0, 0, 1, 5],
            [1, 0, 0, -2],
            [0, 1, 0, 1.5],
            [0, 0, 0, 1],
        ]);
    });

    it.each([
        new Quaternionf(new Vector3Df(0.0, 0.0, 0.0), 1.0),
        Quaternionf.axisRotation(0.7, new Vector3Df(1.0, 0.0, 0.0)),
        Quaternionf.axisRotation(-2.1, new Vector3Df(1.0, -2.0, 3.0)),
        Quaternionf.eulerAnglesRotation(3.0, -0.4, 1.2),
    ])("given_unitQuaternions_when_converted_then_pointsTurnAndThenMove %#", (turn) => {
        // 1. Arrange
        const translation = new Vector3Df(10.0, -20.0, 0.25);
        const point = new Vector3Df(1.0, 2.0, -3.0);

        // Action
        const moved = Matrix4x4f.fromQuaternion(turn, translation).multiply(point);

        // Assert
        expect(moved.epsilonEquals(turn.rotate(point).add(translation), 1.0e-5)).toBe(true);
    });

    /// The second quaternion does not have length 1
    it.each([new Quaterniond(new Vector3Dd(0.1, -0.7, 0.5), 0.5), new Quaterniond(new Vector3Dd(1.0, 2.0, 3.0), 4.0)])(
        "given_quaternionAndTranslation_when_converted_then_itIsTheSameAsInTwoSteps %#",
        (quaternion) => {
            // 1. Arrange
            const translation = new Vector3Df(0.1, 0.2, 0.3);

            // Action
            const inOneStep = Matrix4x4f.fromQuaternion(new Quaternionf(quaternion), translation);
            const inTwoSteps = new Matrix4x4f().importFromQuaternion(quaternion).withTranslation(translation);

            // Assert
            expect(inOneStep.equals(inTwoSteps)).toBe(true);
            expect(inOneStep.extractTranslation().equals(translation)).toBe(true);
        },
    );

    it("given_nullQuaternionOrTranslation_when_converted_then_itIsRejected", () => {
        // 1. Arrange
        const turn = new Quaternionf(new Vector3Df(0.0, 0.0, 0.0), 1.0);
        const translation = new Vector3Df(1.0, 2.0, 3.0);

        // Action / Assert
        expect(() => Matrix4x4f.fromQuaternion(null as unknown as Quaternionf, translation)).toThrow(
            NullPointerException,
        );
        expect(() => Matrix4x4f.fromQuaternion(turn, null as unknown as Vector3Df)).toThrow(NullPointerException);
    });
});
