// Translation of java/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/QuaternionfTest.java
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { NullPointerException } from "java/lang/NullPointerException.js";
import { Matrix4x4f } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.js";
import { Quaterniond } from "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.js";
import { Quaternionf } from "vsdk/toolkit/mathCore/linealAlgebra/Quaternionf.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Vector3Df } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.js";

const f = Math.fround;

const EPS = f(1.0e-5);

describe("QuaternionfTest", () => {
    it("given_copyFactory_when_copyingQuaternion_then_itKeepsValues", () => {
        // Action
        const source = new Quaternionf(new Vector3Df(1.0, 2.0, 3.0), 4.0);

        const copy = Quaternionf.copyOf(source);

        // Assert
        expect(copy).not.toBe(source);
        expect(copy.direction().epsilonEquals(source.direction(), EPS)).toBe(true);
        expect(copy.magnitude()).toBe(source.magnitude());
    });

    const rotationCases = (): [Quaternionf, Vector3Df, Vector3Df][] => {
        const half90 = f(Math.PI / 4.0);
        const rotZ90 = new Quaternionf(new Vector3Df(0.0, 0.0, f(Math.sin(half90))), f(Math.cos(half90)));
        const identity = new Quaternionf(new Vector3Df(0.0, 0.0, 0.0), 1.0);

        return [
            [rotZ90, new Vector3Df(1.0, 0.0, 0.0), new Vector3Df(0.0, 1.0, 0.0)],
            [identity, new Vector3Df(2.0, -1.0, 0.5), new Vector3Df(2.0, -1.0, 0.5)],
        ];
    };

    it.each(rotationCases())(
        "given_unitQuaternions_when_rotatingVector_then_matchesExpected %#",
        (q, input, expected) => {
            // Action
            const rotated = q.rotate(input);
            const value = f(1.0e-4);

            // Assert
            expect(rotated.epsilonEquals(expected, value)).toBe(true);
        },
    );

    it("given_nonZeroQuaternion_when_normalizingAndConjugating_then_normAndSignAreConsistent", () => {
        // 1. Arrange
        const q = new Quaternionf(new Vector3Df(0.0, 3.0, 4.0), 12.0);

        // Action
        const normalized = q.normalized();
        const conjugated = q.conjugated();

        // Assert
        expect(Math.abs(normalized.length() - 1.0)).toBeLessThanOrEqual(EPS);
        expect(conjugated.direction().epsilonEquals(q.direction().multiply(-1.0), EPS)).toBe(true);
        expect(conjugated.magnitude()).toBe(q.magnitude());
    });

    it("given_zeroQuaternion_when_normalized_then_itReturnsSameInstanceState", () => {
        // 1. Arrange
        const q = new Quaternionf(new Vector3Df(0.0, 0.0, 0.0), 0.0);

        // Action
        const normalized = q.normalized();
        const isClose = normalized.epsilonEquals(q, 0.0);

        // Assert
        expect(isClose).toBe(true);
    });

    it("given_closeQuaternions_when_epsilonEquals_then_itDependsOnTolerance", () => {
        // 1. Arrange
        const a = new Quaternionf(new Vector3Df(0.0, 0.5, 0.0), f(0.8660254));
        const b = new Quaternionf(new Vector3Df(0.0, f(0.5001), 0.0), f(0.8660254));

        // Action
        const isFirstClose = a.epsilonEquals(b, f(1.0e-3));
        const isSecondClose = a.epsilonEquals(b, f(1.0e-6));

        // Assert
        expect(isFirstClose).toBe(true);
        expect(isSecondClose).toBe(false);

        // Action / Assert
        expect(() => a.epsilonEquals(b, -1.0)).toThrow(IllegalArgumentException);
    });

    it("given_axisOfAnyLength_when_rotatingAroundIt_then_itTurnsAsTheMatrix", () => {
        // 1. Arrange
        const vector = new Vector3Df(f(0.3), -2.0, 1.5);
        const axes = [
            new Vector3Df(0.0, 0.0, 1.0),
            new Vector3Df(1.0, -2.0, 0.5),
            new Vector3Df(f(0.01), f(0.02), 0.0),
        ];
        const angles = [0.0, f(0.7), -2.5, 6.0];
        for (const axis of axes) {
            for (const angle of angles) {
                // Action
                const turn = Quaternionf.axisRotation(angle, axis);
                const expected = new Matrix4x4f().axisRotation(angle, axis).multiply(vector);

                // Assert
                expect(Math.abs(turn.length() - 1.0)).toBeLessThanOrEqual(EPS);
                expect(turn.rotate(vector).epsilonEquals(expected, EPS)).toBe(true);
            }
        }
    });

    it("given_axisWithoutLength_when_rotatingAroundIt_then_nothingTurns", () => {
        // Action
        const turn = Quaternionf.axisRotation(f(0.7), new Vector3Df());

        // Assert
        expect(turn.direction().equals(new Vector3Df())).toBe(true);
        expect(turn.magnitude()).toBe(1.0);
    });

    it("given_eulerAngles_when_rotating_then_itTurnsAsTheMatrix", () => {
        // 1. Arrange
        const angles = [-3.0, f(-1.2), 0.0, f(0.4), 2.0];
        const vector = new Vector3Df(f(0.3), -2.0, 1.5);
        for (const yaw of angles) {
            for (const pitch of angles) {
                for (const roll of angles) {
                    // Action
                    const turn = Quaternionf.eulerAnglesRotation(yaw, pitch, roll);
                    const expected = new Matrix4x4f().eulerAnglesRotation(yaw, pitch, roll).multiply(vector);

                    // Assert
                    expect(Math.abs(turn.length() - 1.0)).toBeLessThanOrEqual(EPS);
                    expect(turn.rotate(vector).epsilonEquals(expected, EPS)).toBe(true);
                }
            }
        }
    });

    it("given_turnsAroundTheAxes_when_multiplied_then_theyAreTheEulerAngles", () => {
        // 1. Arrange
        const yaw = Quaternionf.axisRotation(f(0.4), new Vector3Df(0.0, 0.0, 1.0));
        const pitch = Quaternionf.axisRotation(f(-1.2), new Vector3Df(0.0, -1.0, 0.0));
        const roll = Quaternionf.axisRotation(2.0, new Vector3Df(1.0, 0.0, 0.0));

        // Action
        const product = yaw.multiply(pitch.multiply(roll));

        // Assert
        expect(product.epsilonEquals(Quaternionf.eulerAnglesRotation(f(0.4), f(-1.2), 2.0), EPS)).toBe(true);
    });

    it("given_twoTurns_when_multiplied_then_theSecondOneIsDoneFirst", () => {
        // 1. Arrange
        const first = Quaternionf.axisRotation(f(0.7), new Vector3Df(1.0, 2.0, 3.0));
        const second = Quaternionf.axisRotation(f(-1.1), new Vector3Df(-2.0, 0.5, 1.0));
        const vector = new Vector3Df(f(0.3), -2.0, 1.5);
        const identity = new Quaternionf(new Vector3Df(), 1.0);

        // Action
        const turned = second.multiply(first).rotate(vector);

        // Assert
        expect(turned.epsilonEquals(second.rotate(first.rotate(vector)), EPS)).toBe(true);
        expect(turned.epsilonEquals(first.multiply(second).rotate(vector), f(0.1))).toBe(false);
        expect(first.multiply(first.conjugated()).epsilonEquals(identity, EPS)).toBe(true);
    });

    it("given_quaternion_when_partsAreReplaced_then_theOriginalIsKept", () => {
        // 1. Arrange
        const zero = new Quaternionf();

        // Action
        const identity = zero.withMagnitude(1.0);
        const pure = zero.withDirection(new Vector3Df(1.0, 2.0, 3.0));

        // Assert
        expect(zero.length()).toBe(0.0);
        expect(identity.rotate(new Vector3Df(4.0, 5.0, 6.0)).equals(new Vector3Df(4.0, 5.0, 6.0))).toBe(true);
        expect(pure.direction().equals(new Vector3Df(1.0, 2.0, 3.0))).toBe(true);
        expect(pure.magnitude()).toBe(0.0);
    });

    it("given_doubleQuaternion_when_narrowed_then_bothPartsAreRoundedToFloat", () => {
        // Action
        const narrowed = new Quaternionf(new Quaterniond(new Vector3Dd(0.1, 0.2, 0.3), 0.4));

        // Assert
        expect(narrowed.direction().equals(new Vector3Df(f(0.1), f(0.2), f(0.3)))).toBe(true);
        expect(narrowed.magnitude()).toBe(f(0.4));
    });

    it("given_quaternion_when_epsilonEqualsWithoutTolerance_then_bothPartsCount", () => {
        // 1. Arrange
        const original = new Quaternionf(new Vector3Df(1.0, 2.0, 3.0), 4.0);

        // Action
        const matchesItself = original.epsilonEquals(Quaternionf.copyOf(original));

        // Assert
        expect(matchesItself).toBe(true);
        expect(original.epsilonEquals(original.withMagnitude(f(4.1)))).toBe(false);
        expect(original.epsilonEquals(original.withDirection(new Vector3Df(1.0, 2.0, f(3.1))))).toBe(false);
    });

    it("given_null_when_used_then_itIsRejected", () => {
        // 1. Arrange
        const noVector = null as unknown as Vector3Df;
        const noQuaternion = null as unknown as Quaternionf;
        const quaternion = new Quaternionf();

        // Action
        const matchesNull = quaternion.epsilonEquals(null);

        // Assert
        expect(matchesNull).toBe(false);

        // Action / Assert
        expect(() => new Quaternionf(noVector, 1.0)).toThrow(NullPointerException);
        expect(() => Quaternionf.copyOf(noQuaternion)).toThrow(NullPointerException);
        expect(() => quaternion.rotate(noVector)).toThrow(NullPointerException);
    });

    it("given_quaternion_when_written_then_bothPartsAreShown", () => {
        // Action
        const text = new Quaternionf(new Vector3Df(1.0, 2.5, -3.0), 4.0).toString();

        // Assert
        // The direction is written with the text of Vector3Df, which is not its components
        expect(text).toBe("vsdk.toolkit.mathCore.linealAlgebra.Vector3Df@e3a00000 / 4.00");
    });
});
