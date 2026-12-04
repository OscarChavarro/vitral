// Port of cpp/base/src/test/vsdk/toolkit/environment/material/ScatteringComponentTest.cpp
import { describe, it } from "vitest";
import { ScatteringComponent } from "vsdk/toolkit/environment/material/ScatteringComponent.js";
import { expectEq } from "../../GTestAssertions.js";

describe("ScatteringComponentTest", () => {
    it("SplitsReflectionAndTransmissionBits", () => {
        // 1. Arrange
        const both = ScatteringComponent.REFLECTION_GLOSSY | ScatteringComponent.TRANSMISSION_DIFFUSE;

        // Action
        const reflection = ScatteringComponent.reflectionComponents(both);

        // Assert
        expectEq(ScatteringComponent.GLOSSY, reflection);

        // Action
        const transmission = ScatteringComponent.transmissionComponents(both);

        // Assert
        expectEq(ScatteringComponent.DIFFUSE, transmission);
    });
});
