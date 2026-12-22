package vsdk.toolkit.render.illumination;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.material.IndirectIlluminationModelUtil;
import vsdk.toolkit.environment.material.RendererConfiguration;

import static vsdk.toolkit.GTestAssertions.expectEq;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/render/illumination/IndirectIlluminationSelectorTest.cpp`;
each test method has the name of its cpp test.
*/
class IndirectIlluminationSelectorTest
{
    @Test
    void given_defaultConfiguration_when_selecting_then_constantAmbientAlone()
    {
        // 1. Arrange
        RendererConfiguration configuration = new RendererConfiguration();

        // Action
        IndirectIlluminationComposition composition = IndirectIlluminationSelector.select(configuration);
        IndirectIlluminationComposition withoutConfiguration =
            IndirectIlluminationSelector.select((RendererConfiguration)null);

        // Assert
        expectEq(1, composition.size());
        expectEq("constantAmbient", composition.get(0).getName());
        expectEq(1, withoutConfiguration.size());
        expectEq("constantAmbient", withoutConfiguration.get(0).getName());
    }

    @Test
    void given_noScheme_when_selecting_then_noIndirectIllumination()
    {
        // 1. Arrange
        RendererConfiguration configuration = new RendererConfiguration();
        configuration.setIndirectIlluminationModels(IndirectIlluminationModelUtil.NONE);

        // Action
        IndirectIlluminationComposition composition = IndirectIlluminationSelector.select(configuration);

        // Assert
        expectEq(1, composition.size());
        expectEq("noIndirectIllumination", composition.get(0).getName());
    }
}
