// Port of cpp/base/src/test/vsdk/toolkit/environment/material/IndirectIlluminationModelTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectNe, expectTrue } from "../../GTestAssertions.js";
import { IndirectIlluminationModel } from "vsdk/toolkit/environment/material/IndirectIlluminationModel.js";
import { IndirectIlluminationModelUtil } from "vsdk/toolkit/environment/material/IndirectIlluminationModelUtil.js";
import { RendererConfiguration } from "vsdk/toolkit/environment/material/RendererConfiguration.js";

describe("IndirectIlluminationModelTest", () => {
    it("given_names_when_converting_then_roundTrip", () => {
        // 1. Arrange
        const model: IndirectIlluminationModel[] = [IndirectIlluminationModel.CONSTANT_AMBIENT];

        // Action
        const known: boolean = IndirectIlluminationModelUtil.fromName("constantAmbient", model);
        const unknown: boolean = IndirectIlluminationModelUtil.fromName("radiosity", model);

        // Assert
        expectTrue(known);
        expectFalse(unknown);
        expectEq(IndirectIlluminationModel.CONSTANT_AMBIENT, model[0]);
        expectEq("constantAmbient", IndirectIlluminationModelUtil.name(model[0]!));
        expectEq(1, IndirectIlluminationModelUtil.bit(model[0]!));
    });

    it("given_configuration_when_changingSchemes_then_cloneAndCompareFollow", () => {
        // 1. Arrange
        const configuration: RendererConfiguration = new RendererConfiguration();
        const other: RendererConfiguration = new RendererConfiguration();

        // Action
        const byDefault: boolean = configuration.isIndirectIlluminationModelSet(
            IndirectIlluminationModel.CONSTANT_AMBIENT,
        );
        configuration.setIndirectIlluminationModels(IndirectIlluminationModelUtil.NONE);
        const copy: RendererConfiguration = configuration.clone();

        // Assert
        expectTrue(byDefault);
        expectEq(IndirectIlluminationModelUtil.NONE, copy.getIndirectIlluminationModels());
        expectFalse(copy.isIndirectIlluminationModelSet(IndirectIlluminationModel.CONSTANT_AMBIENT));
        expectEq(0, copy.compareTo(configuration));
        expectNe(0, copy.compareTo(other));
        expectTrue(copy.toString().endsWith("  - Indirect illumination: none\n"));
        expectTrue(other.toString().endsWith("  - Indirect illumination: constantAmbient\n"));
    });
});
