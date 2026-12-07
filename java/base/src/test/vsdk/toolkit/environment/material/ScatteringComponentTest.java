package vsdk.toolkit.environment.material;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/material/ScatteringComponentTest.cpp`;
each test method has the name of its cpp test.
*/
class ScatteringComponentTest
{
    @Test
    void SplitsReflectionAndTransmissionBits()
    {
        // 1. Arrange
        final int both = ScatteringComponent.REFLECTION_GLOSSY | ScatteringComponent.TRANSMISSION_DIFFUSE;

        // Action
        final int reflectionComponents = ScatteringComponent.reflectionComponents(both);
        final int transmissionComponents = ScatteringComponent.transmissionComponents(both);

        // Assert
        expectEq(ScatteringComponent.GLOSSY, reflectionComponents);
        expectEq(ScatteringComponent.DIFFUSE, transmissionComponents);
    }

    @Test
    void ScatteringMasksCoverBothLobes()
    {
        // 1. Arrange
        final int diffuse = ScatteringComponent.REFLECTION_DIFFUSE | ScatteringComponent.TRANSMISSION_DIFFUSE;
        final int glossy = ScatteringComponent.REFLECTION_GLOSSY | ScatteringComponent.TRANSMISSION_GLOSSY;
        final int specular = ScatteringComponent.REFLECTION_SPECULAR | ScatteringComponent.TRANSMISSION_SPECULAR;

        // Action
        final int all = ScatteringComponent.SCATTERING_ALL;

        // Assert
        expectEq(diffuse, ScatteringComponent.SCATTERING_DIFFUSE);
        expectEq(glossy, ScatteringComponent.SCATTERING_GLOSSY);
        expectEq(specular, ScatteringComponent.SCATTERING_SPECULAR);
        expectEq((1 << ScatteringComponent.SCATTERING_COMPONENTS) - 1, all);
        expectEq(ScatteringComponent.ALL, ScatteringComponent.reflectionComponents(all));
        expectEq(ScatteringComponent.ALL, ScatteringComponent.transmissionComponents(all));
    }
}
