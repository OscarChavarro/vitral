// Covers the operations added to cpp/base/src/main/vsdk/toolkit/common/color/ColorRgb.h
// (the C++ port has no unit test for them). Every operation returns a new
// color and leaves its operands untouched.
import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { VSDK } from "vsdk/toolkit/common/VSDK.js";

describe("ColorRgbTest", () => {
    function expectColor(c: ColorRgb, r: number, g: number, b: number): void {
        expect(c.getR()).toBe(r);
        expect(c.getG()).toBe(g);
        expect(c.getB()).toBe(b);
    }

    const a = new ColorRgb(0.5, -0.25, 2.0);
    const b = new ColorRgb(0.25, 0.5, -1.0);

    it("given_twoColors_when_combinedComponentWise_then_returnsNewColors", () => {
        // Action
        const sum = a.add(b);
        const difference = a.subtract(b);
        const scaledSum = a.addScaled(2.0, b);
        const firstProduct = a.multiply(2.0);
        const secondProduct = a.multiply(b);
        const minimum = a.minimum(b);
        const maximum = a.maximum(b);
        const absolute = a.absolute();

        // Assert
        expectColor(sum, 0.75, 0.25, 1.0);
        expectColor(difference, 0.25, -0.75, 3.0);
        expectColor(scaledSum, 1.0, 0.75, 0.0);
        expectColor(firstProduct, 1.0, -0.5, 4.0);
        expectColor(secondProduct, 0.125, -0.125, -2.0);
        expectColor(minimum, 0.25, -0.25, -1.0);
        expectColor(maximum, 0.5, 0.5, 2.0);
        expectColor(absolute, 0.5, 0.25, 2.0);
        // Operands are untouched
        expectColor(a, 0.5, -0.25, 2.0);
        expectColor(b, 0.25, 0.5, -1.0);
    });

    it("given_zeroDivisors_when_divided_then_thoseComponentsAreUnchanged", () => {
        // Action
        const quotient = a.divide(new ColorRgb(2.0, 0.0, 4.0));
        const firstScaled = a.scaleInverse(4.0);
        const secondScaled = a.scaleInverse(0.0);
        const thirdScaled = new ColorRgb(0.3, 0, 0).scaleInverse(7.0);
        const fourthScaled = new ColorRgb(0.3, 0, 0).scaleInverse(7.0);

        // Assert
        expectColor(quotient, 0.25, -0.25, 0.5);
        expectColor(firstScaled, 0.125, -0.0625, 0.5);
        expectColor(secondScaled, 0.5, -0.25, 2.0);
        // scaleInverse multiplies by the reciprocal: 0.3 * (1 / 7) differs
        // from 0.3 / 7 in the last bit
        expect(thirdScaled.getR()).toBe((1.0 / 7.0) * 0.3);
        expect(fourthScaled.getR()).not.toBe(0.3 / 7.0);
    });

    it("given_color_when_reduced_then_returnsScalars", () => {
        // Action
        const absoluteSum = a.sumAbsComponents();
        const firstMaximum = a.maximumComponent();
        const secondMaximum = b.maximumComponent();
        const thirdMaximum = new ColorRgb(3, 2, 1).maximumComponent();
        const average = a.average();
        const firstDistance = a.distance(b);
        const secondDistance = ColorRgb.distance(a, b);
        const thirdDistance = a.distance(b);

        // Assert
        expect(absoluteSum).toBe(2.75);
        expect(firstMaximum).toBe(2.0);
        expect(secondMaximum).toBe(0.5);
        expect(thirdMaximum).toBe(3);
        expect(average).toBe(2.25 / 3.0);
        expect(firstDistance).toBe(Math.sqrt(0.0625 + 0.5625 + 9.0));
        expect(secondDistance).toBe(thirdDistance);
    });

    it("given_nearlyBlackColor_when_tested_then_isBlackOnlyInsideEpsilon", () => {
        // Action
        const isFirstBlack = new ColorRgb().isBlack();
        const isSecondBlack = new ColorRgb(VSDK.EPSILON / 2, -VSDK.EPSILON / 2, 0).isBlack();
        const isThirdBlack = new ColorRgb(VSDK.EPSILON, 0, 0).isBlack();
        const isFourthBlack = new ColorRgb(0, 0, -VSDK.EPSILON).isBlack();

        // Assert
        expect(isFirstBlack).toBe(true);
        expect(isSecondBlack).toBe(true);
        expect(isThirdBlack).toBe(false);
        expect(isFourthBlack).toBe(false);
    });
});
