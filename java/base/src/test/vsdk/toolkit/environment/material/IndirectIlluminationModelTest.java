package vsdk.toolkit.environment.material;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/material/IndirectIlluminationModelTest.cpp`;
each test method has the name of its cpp test.
*/
class IndirectIlluminationModelTest
{
    @Test
    void given_names_when_converting_then_roundTrip()
    {
        // 1. Arrange
        IndirectIlluminationModel[] model = {IndirectIlluminationModel.CONSTANT_AMBIENT};

        // Action
        boolean known = IndirectIlluminationModelUtil.fromName("constantAmbient", model);
        boolean unknown = IndirectIlluminationModelUtil.fromName("radiosity", model);

        // Assert
        expectTrue(known);
        expectFalse(unknown);
        expectEq(IndirectIlluminationModel.CONSTANT_AMBIENT, model[0]);
        expectEq("constantAmbient", IndirectIlluminationModelUtil.name(model[0]));
        expectEq(1, IndirectIlluminationModelUtil.bit(model[0]));
    }

    @Test
    void given_configuration_when_changingSchemes_then_cloneAndCompareFollow()
        throws CloneNotSupportedException
    {
        // 1. Arrange
        RendererConfiguration configuration = new RendererConfiguration();
        RendererConfiguration other = new RendererConfiguration();

        // Action
        boolean byDefault = configuration.isIndirectIlluminationModelSet(IndirectIlluminationModel.CONSTANT_AMBIENT);
        configuration.setIndirectIlluminationModels(IndirectIlluminationModelUtil.NONE);
        RendererConfiguration copy = configuration.clone();

        // Assert
        expectTrue(byDefault);
        expectEq(IndirectIlluminationModelUtil.NONE, copy.getIndirectIlluminationModels());
        expectFalse(copy.isIndirectIlluminationModelSet(IndirectIlluminationModel.CONSTANT_AMBIENT));
        expectEq(0, copy.compareTo(configuration));
        expectNe(0, copy.compareTo(other));
        expectTrue(copy.toString().endsWith("  - Indirect illumination: none\n"));
        expectTrue(other.toString().endsWith("  - Indirect illumination: constantAmbient\n"));
    }
}
