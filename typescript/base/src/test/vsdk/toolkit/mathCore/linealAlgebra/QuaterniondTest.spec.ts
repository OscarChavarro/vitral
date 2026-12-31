// Translation of java/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/QuaterniondTest.java
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { NullPointerException } from "java/lang/NullPointerException.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Quaterniond } from "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

const EPS = 1.0e-9;
const TURN_EPS = 1.0e-14;

describe("QuaterniondTest", () => {
    it("given_copyFactory_when_copyingQuaternion_then_itKeepsValues", () => {
        // Action
        const source = new Quaterniond(new Vector3Dd(1.0, 2.0, 3.0), 4.0);

        const copy = Quaterniond.copyOf(source);

        // Assert
        expect(copy).not.toBe(source);
        expect(copy.direction().epsilonEquals(source.direction(), EPS)).toBe(true);
        expect(copy.magnitude()).toBe(source.magnitude());
    });

    const rotationCases = (): [Quaterniond, Vector3Dd, Vector3Dd][] => {
        const half90 = Math.PI / 4.0;
        const rotZ90 = new Quaterniond(new Vector3Dd(0.0, 0.0, Math.sin(half90)), Math.cos(half90));
        const identity = new Quaterniond(new Vector3Dd(0.0, 0.0, 0.0), 1.0);

        return [
            [rotZ90, new Vector3Dd(1.0, 0.0, 0.0), new Vector3Dd(0.0, 1.0, 0.0)],
            [identity, new Vector3Dd(2.0, -1.0, 0.5), new Vector3Dd(2.0, -1.0, 0.5)],
        ];
    };

    it.each(rotationCases())(
        "given_unitQuaternions_when_rotatingVector_then_matchesExpected %#",
        (q, input, expected) => {
            // Action
            const rotated = q.rotate(input);

            // Assert
            expect(rotated.epsilonEquals(expected, 1.0e-8)).toBe(true);
        },
    );

    it("given_nonZeroQuaternion_when_normalizingAndConjugating_then_normAndSignAreConsistent", () => {
        // 1. Arrange
        const q = new Quaterniond(new Vector3Dd(0.0, 3.0, 4.0), 12.0);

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
        const q = new Quaterniond(new Vector3Dd(0.0, 0.0, 0.0), 0.0);

        // Action
        const normalized = q.normalized();
        const isClose = normalized.epsilonEquals(q, 0.0);

        // Assert
        expect(isClose).toBe(true);
    });

    it("given_closeQuaternions_when_epsilonEquals_then_itDependsOnTolerance", () => {
        // 1. Arrange
        const a = new Quaterniond(new Vector3Dd(0.0, 0.5, 0.0), 0.86602540378);
        const b = new Quaterniond(new Vector3Dd(0.0, 0.5000001, 0.0), 0.86602540378);

        // Action
        const isFirstClose = a.epsilonEquals(b, 1.0e-6);
        const isSecondClose = a.epsilonEquals(b, 1.0e-9);

        // Assert
        expect(isFirstClose).toBe(true);
        expect(isSecondClose).toBe(false);

        // Action / Assert
        expect(() => a.epsilonEquals(b, -1.0)).toThrow(IllegalArgumentException);
    });

    it("given_axisOfAnyLength_when_rotatingAroundIt_then_itTurnsAsTheMatrix", () => {
        // 1. Arrange
        const vector = new Vector3Dd(0.3, -2.0, 1.5);
        const axes = [new Vector3Dd(0.0, 0.0, 1.0), new Vector3Dd(1.0, -2.0, 0.5), new Vector3Dd(0.01, 0.02, 0.0)];
        const angles = [0.0, 0.7, -2.5, 6.0];
        for (const axis of axes) {
            for (const angle of angles) {
                // Action
                const turn = Quaterniond.axisRotation(angle, axis);
                const expected = new Matrix4x4d().axisRotation(angle, axis).multiply(vector);

                // Assert
                expect(Math.abs(turn.length() - 1.0)).toBeLessThanOrEqual(TURN_EPS);
                expect(turn.rotate(vector).epsilonEquals(expected, TURN_EPS)).toBe(true);
            }
        }
    });

    it("given_axisWithoutLength_when_rotatingAroundIt_then_nothingTurns", () => {
        // Action
        const turn = Quaterniond.axisRotation(0.7, new Vector3Dd());

        // Assert
        expect(turn.direction().equals(new Vector3Dd())).toBe(true);
        expect(turn.magnitude()).toBe(1.0);
    });

    it("given_eulerAngles_when_rotating_then_itTurnsAsTheMatrix", () => {
        // 1. Arrange
        const angles = [-3.0, -1.2, 0.0, 0.4, 2.0];
        const vector = new Vector3Dd(0.3, -2.0, 1.5);
        for (const yaw of angles) {
            for (const pitch of angles) {
                for (const roll of angles) {
                    // Action
                    const turn = Quaterniond.eulerAnglesRotation(yaw, pitch, roll);
                    const expected = new Matrix4x4d().eulerAnglesRotation(yaw, pitch, roll).multiply(vector);

                    // Assert
                    expect(Math.abs(turn.length() - 1.0)).toBeLessThanOrEqual(TURN_EPS);
                    expect(turn.rotate(vector).epsilonEquals(expected, TURN_EPS)).toBe(true);
                }
            }
        }
    });

    it("given_turnsAroundTheAxes_when_multiplied_then_theyAreTheEulerAngles", () => {
        // 1. Arrange
        const yaw = Quaterniond.axisRotation(0.4, new Vector3Dd(0.0, 0.0, 1.0));
        const pitch = Quaterniond.axisRotation(-1.2, new Vector3Dd(0.0, -1.0, 0.0));
        const roll = Quaterniond.axisRotation(2.0, new Vector3Dd(1.0, 0.0, 0.0));

        // Action
        const product = yaw.multiply(pitch.multiply(roll));

        // Assert
        expect(product.epsilonEquals(Quaterniond.eulerAnglesRotation(0.4, -1.2, 2.0), TURN_EPS)).toBe(true);
    });

    it("given_twoTurns_when_multiplied_then_theSecondOneIsDoneFirst", () => {
        // 1. Arrange
        const first = Quaterniond.axisRotation(0.7, new Vector3Dd(1.0, 2.0, 3.0));
        const second = Quaterniond.axisRotation(-1.1, new Vector3Dd(-2.0, 0.5, 1.0));
        const vector = new Vector3Dd(0.3, -2.0, 1.5);
        const identity = new Quaterniond(new Vector3Dd(), 1.0);

        // Action
        const turned = second.multiply(first).rotate(vector);

        // Assert
        expect(turned.epsilonEquals(second.rotate(first.rotate(vector)), TURN_EPS)).toBe(true);
        expect(turned.epsilonEquals(first.multiply(second).rotate(vector), 0.1)).toBe(false);
        expect(first.multiply(first.conjugated()).epsilonEquals(identity, TURN_EPS)).toBe(true);
    });

    it("given_quaternion_when_partsAreReplaced_then_theOriginalIsKept", () => {
        // 1. Arrange
        const zero = new Quaterniond();

        // Action
        const identity = zero.withMagnitude(1.0);
        const pure = zero.withDirection(new Vector3Dd(1.0, 2.0, 3.0));

        // Assert
        expect(zero.length()).toBe(0.0);
        expect(identity.rotate(new Vector3Dd(4.0, 5.0, 6.0)).equals(new Vector3Dd(4.0, 5.0, 6.0))).toBe(true);
        expect(pure.direction().equals(new Vector3Dd(1.0, 2.0, 3.0))).toBe(true);
        expect(pure.magnitude()).toBe(0.0);
    });

    it("given_quaternion_when_epsilonEqualsWithoutTolerance_then_bothPartsCount", () => {
        // 1. Arrange
        const original = new Quaterniond(new Vector3Dd(1.0, 2.0, 3.0), 4.0);

        // Action
        const matchesItself = original.epsilonEquals(Quaterniond.copyOf(original));

        // Assert
        expect(matchesItself).toBe(true);
        expect(original.epsilonEquals(original.withMagnitude(4.1))).toBe(false);
        expect(original.epsilonEquals(original.withDirection(new Vector3Dd(1.0, 2.0, 3.1)))).toBe(false);
    });

    it("given_null_when_used_then_itIsRejected", () => {
        // 1. Arrange
        const noVector = null as unknown as Vector3Dd;
        const noQuaternion = null as unknown as Quaterniond;
        const quaternion = new Quaterniond();

        // Action
        const matchesNull = quaternion.epsilonEquals(null);

        // Assert
        expect(matchesNull).toBe(false);

        // Action / Assert
        expect(() => new Quaterniond(noVector, 1.0)).toThrow(NullPointerException);
        expect(() => Quaterniond.copyOf(noQuaternion)).toThrow(NullPointerException);
        expect(() => quaternion.rotate(noVector)).toThrow(NullPointerException);
    });

    it("given_quaternion_when_written_then_bothPartsAreShown", () => {
        // Action
        const text = new Quaterniond(new Vector3Dd(1.0, 2.5, -3.0), 4.0).toString();

        // Assert
        expect(text).toBe("<1.00, 2.50, -3.00> / 4.00");
    });
});
