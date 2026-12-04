// Port of cpp/base/src/test/vsdk/toolkit/environment/material/ScatteringFrameTest.cpp
import { describe, it } from "vitest";
import { ScatteringFrame, scatteringArithmetic } from "vsdk/toolkit/environment/material/ScatteringFrame.js";
import { expectFalse, expectGe, expectNear, expectTrue } from "../../GTestAssertions.js";
import { UP, radicalInverse, unit } from "./PhongTestSupport.js";

describe("ScatteringFrameTest", () => {
    it("IsOrthonormalAndSamplesTheUpperHemisphere", () => {
        // 1. Arrange
        const axis = unit(0.3, -0.5, 0.8);

        // Action
        const frame = new ScatteringFrame(axis);

        // Assert
        expectNear(0.0, scatteringArithmetic.dot(frame.getX(), frame.getZ()), 1e-6);
        expectNear(0.0, scatteringArithmetic.dot(frame.getY(), frame.getZ()), 1e-6);
        expectNear(0.0, scatteringArithmetic.dot(frame.getX(), frame.getY()), 1e-6);
        expectNear(1.0, scatteringArithmetic.dot(frame.getX(), frame.getX()), 1e-6);

        for (let i = 0; i < 256; i++) {
            // 1. Arrange
            const density = [0];

            // Action
            const d = frame.sampleCosine((i + 0.5) / 256.0, radicalInverse(i), density);

            // Assert
            const cosTheta = scatteringArithmetic.dot(d, axis);
            expectGe(cosTheta, -1e-6);
            expectNear(cosTheta / Math.PI, density[0]!, 1e-6);
        }
    });

    it("IdealDirections", () => {
        // 1. Arrange
        const inDirection = unit(1.0, 0.0, -1.0);
        const totalInternalReflection = [true];
        // Grazing ray from glass to air: total internal reflection
        const grazing = unit(1.0, 0.0, -0.2);

        // Action
        const mirror = ScatteringFrame.idealReflection(inDirection, UP);
        // Same index on both sides: the ray goes straight on
        const through = ScatteringFrame.idealRefraction(inDirection, UP, 1.5, 1.5, totalInternalReflection);

        // Assert
        expectNear(Math.sqrt(0.5), mirror.x(), 1e-6);
        expectNear(Math.sqrt(0.5), mirror.z(), 1e-6);
        expectFalse(totalInternalReflection[0]!);
        expectNear(inDirection.x(), through.x(), 1e-6);
        expectNear(inDirection.z(), through.z(), 1e-6);

        // Action
        ScatteringFrame.idealRefraction(grazing, UP, 1.5, 1.0, totalInternalReflection);

        // Assert
        expectTrue(totalInternalReflection[0]!);
    });
});
