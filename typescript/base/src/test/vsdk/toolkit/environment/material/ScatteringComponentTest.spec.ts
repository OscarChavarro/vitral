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

    it("ScatteringMasksCoverBothLobes", () => {
        // 1. Arrange
        const diffuse = ScatteringComponent.REFLECTION_DIFFUSE | ScatteringComponent.TRANSMISSION_DIFFUSE;
        const glossy = ScatteringComponent.REFLECTION_GLOSSY | ScatteringComponent.TRANSMISSION_GLOSSY;
        const specular = ScatteringComponent.REFLECTION_SPECULAR | ScatteringComponent.TRANSMISSION_SPECULAR;

        // Action
        const all = ScatteringComponent.SCATTERING_ALL;

        // Assert
        expectEq(diffuse, ScatteringComponent.SCATTERING_DIFFUSE);
        expectEq(glossy, ScatteringComponent.SCATTERING_GLOSSY);
        expectEq(specular, ScatteringComponent.SCATTERING_SPECULAR);
        expectEq((1 << ScatteringComponent.SCATTERING_COMPONENTS) - 1, all);
        expectEq(ScatteringComponent.ALL, ScatteringComponent.reflectionComponents(all));
        expectEq(ScatteringComponent.ALL, ScatteringComponent.transmissionComponents(all));
    });
});
