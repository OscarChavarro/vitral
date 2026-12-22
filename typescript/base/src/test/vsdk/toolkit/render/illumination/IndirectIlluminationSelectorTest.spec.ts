// Port of cpp/base/src/test/vsdk/toolkit/render/illumination/IndirectIlluminationSelectorTest.cpp
import { describe, expect, it } from "vitest";
import { expectEq } from "../../GTestAssertions.js";
import { IndirectIlluminationModelUtil } from "vsdk/toolkit/environment/material/IndirectIlluminationModelUtil.js";
import { RendererConfiguration } from "vsdk/toolkit/environment/material/RendererConfiguration.js";
import type { IndirectIlluminationComposition } from "vsdk/toolkit/render/illumination/IndirectIlluminationComposition.js";
import { IndirectIlluminationSelector } from "vsdk/toolkit/render/illumination/IndirectIlluminationSelector.js";

describe("IndirectIlluminationSelectorTest", () => {
    it("given_defaultConfiguration_when_selecting_then_constantAmbientAlone", () => {
        // 1. Arrange
        const configuration: RendererConfiguration = new RendererConfiguration();

        // Action
        const composition: IndirectIlluminationComposition = IndirectIlluminationSelector.select(configuration);
        const withoutConfiguration: IndirectIlluminationComposition = IndirectIlluminationSelector.select(null);

        // Assert
        expect(composition.size()).toBe(1);
        expectEq("constantAmbient", composition.get(0).getName());
        expect(withoutConfiguration.size()).toBe(1);
        expectEq("constantAmbient", withoutConfiguration.get(0).getName());
    });

    it("given_noScheme_when_selecting_then_noIndirectIllumination", () => {
        // 1. Arrange
        const configuration: RendererConfiguration = new RendererConfiguration();
        configuration.setIndirectIlluminationModels(IndirectIlluminationModelUtil.NONE);

        // Action
        const composition: IndirectIlluminationComposition = IndirectIlluminationSelector.select(configuration);

        // Assert
        expect(composition.size()).toBe(1);
        expectEq("noIndirectIllumination", composition.get(0).getName());
    });
});
