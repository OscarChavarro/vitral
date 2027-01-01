import { describe, expect, it } from "vitest";
import { UnitWeights } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/UnitWeights.js";

describe("UnitWeightsTest", () => {
    it("Curve_SmallSize_ReturnsNonOwning", () => {
        const numberOfPoles = 10;
        const weights = UnitWeights.forCurve(numberOfPoles);

        expect(weights.getLower()).toBe(1);
        expect(weights.getUpper()).toBe(numberOfPoles);
        expect(weights.getLength()).toBe(numberOfPoles);
        expect(weights.isDeletable()).toBe(false);

        for (let poleIndex = 1; poleIndex <= numberOfPoles; poleIndex++) {
            expect(weights.getValue(poleIndex)).toBe(1.0);
        }
    });

    it("Curve_MaxSize_ReturnsNonOwning", () => {
        const numberOfPoles = UnitWeights.getMaximumSize();
        const weights = UnitWeights.forCurve(numberOfPoles);

        expect(weights.getLength()).toBe(numberOfPoles);
        expect(weights.isDeletable()).toBe(false);

        expect(weights.getValue(1)).toBe(1.0);
        expect(weights.getValue(numberOfPoles)).toBe(1.0);
    });

    it("Curve_OverMaxSize_ReturnsOwning", () => {
        const numberOfPoles = UnitWeights.getMaximumSize() + 1;
        const weights = UnitWeights.forCurve(numberOfPoles);

        expect(weights.getLower()).toBe(1);
        expect(weights.getUpper()).toBe(numberOfPoles);
        expect(weights.getLength()).toBe(numberOfPoles);
        expect(weights.isDeletable()).toBe(true);

        for (let poleIndex = 1; poleIndex <= numberOfPoles; poleIndex++) {
            expect(weights.getValue(poleIndex)).toBe(1.0);
        }
    });

    it("Curve_SingleElement", () => {
        const weights = UnitWeights.forCurve(1);

        expect(weights.getLength()).toBe(1);
        expect(weights.isDeletable()).toBe(false);
        expect(weights.getValue(1)).toBe(1.0);
    });

    it("MaxSize_IsPositive", () => {
        expect(UnitWeights.getMaximumSize()).toBeGreaterThan(0);
        expect(UnitWeights.getMaximumSize()).toBe(2049);
    });

    it("Surface_SmallSurface_ReturnsNonOwning", () => {
        const numberOfUPoles = 4;
        const numberOfVPoles = 5;
        const weights = UnitWeights.forSurface(numberOfUPoles, numberOfVPoles);

        expect(weights.getColLength()).toBe(numberOfUPoles);
        expect(weights.getRowLength()).toBe(numberOfVPoles);
        expect(weights.size()).toBe(numberOfUPoles * numberOfVPoles);
        expect(weights.isDeletable()).toBe(false);

        for (let row = 1; row <= numberOfUPoles; row++) {
            for (let column = 1; column <= numberOfVPoles; column++) {
                expect(weights.getValue(row, column)).toBe(1.0);
            }
        }
    });

    it("Surface_MaxBezierSize_ReturnsNonOwning", () => {
        // Max Bezier: 26x26 = 676 poles, well within limit
        const numberOfUPoles = 26;
        const numberOfVPoles = 26;
        const weights = UnitWeights.forSurface(numberOfUPoles, numberOfVPoles);

        expect(weights.size()).toBe(numberOfUPoles * numberOfVPoles);
        expect(weights.isDeletable()).toBe(false);
        expect(weights.getValue(1, 1)).toBe(1.0);
        expect(weights.getValue(numberOfUPoles, numberOfVPoles)).toBe(1.0);
    });

    it("Surface_AtMaxLimit_ReturnsNonOwning", () => {
        // Exactly at the limit: 2049 total poles
        const numberOfUPoles = 3;
        const numberOfVPoles = 683;
        const weights = UnitWeights.forSurface(numberOfUPoles, numberOfVPoles);

        expect(weights.size()).toBe(numberOfUPoles * numberOfVPoles);
        expect(weights.isDeletable()).toBe(false);
        expect(weights.getValue(1, 1)).toBe(1.0);
        expect(weights.getValue(numberOfUPoles, numberOfVPoles)).toBe(1.0);
    });

    it("Surface_OverMaxLimit_ReturnsOwning", () => {
        // Over the limit: needs allocation
        const numberOfUPoles = 50;
        const numberOfVPoles = 50;
        const weights = UnitWeights.forSurface(numberOfUPoles, numberOfVPoles);

        expect(weights.getColLength()).toBe(numberOfUPoles);
        expect(weights.getRowLength()).toBe(numberOfVPoles);
        expect(weights.size()).toBe(numberOfUPoles * numberOfVPoles);
        expect(weights.isDeletable()).toBe(true);

        for (let row = 1; row <= numberOfUPoles; row++) {
            for (let column = 1; column <= numberOfVPoles; column++) {
                expect(weights.getValue(row, column)).toBe(1.0);
            }
        }
    });

    it("Surface_SingleElement", () => {
        const weights = UnitWeights.forSurface(1, 1);

        expect(weights.size()).toBe(1);
        expect(weights.isDeletable()).toBe(false);
        expect(weights.getValue(1, 1)).toBe(1.0);
    });
});
