// Port of java/base/src/test/vsdk/toolkit/render/stereo/AutoStereogramParametersTest.java
import { describe, expect, it } from "vitest";
import { AutoStereogramParameters } from "vsdk/toolkit/render/stereo/AutoStereogramParameters.js";

/**
Exercises the parameters of the autostereogram stereo strategy.
*/
describe("AutoStereogramParametersTest", () => {
    it("given_defaultParameters_when_read_then_commonSirdValues", () => {
        // 1. Arrange
        const p = new AutoStereogramParameters();

        // Action
        const observation = p.getObservationDistance();

        // Assert
        expect(observation).toBe(14.0);
        expect(p.getEyeSeparationDistance()).toBe(2.3228);
        expect(p.getMaxDistance()).toBe(12);
        expect(p.getMinDistance()).toBe(6);
        expect(p.getHorizontalPPI()).toBe(112);
        expect(p.getVerticalPPI()).toBe(112);
    });

    it("given_parameters_when_changed_then_newValuesKept", () => {
        // 1. Arrange
        const p = new AutoStereogramParameters(10, 2, 8, 4, 96, 72);

        // Action
        p.setMinDistance(5);
        p.setVerticalPPI(80);

        // Assert
        expect(p.getObservationDistance()).toBe(10);
        expect(p.getMinDistance()).toBe(5);
        expect(p.getVerticalPPI()).toBe(80);
        expect(p.getHorizontalPPI()).toBe(96);
    });
});
