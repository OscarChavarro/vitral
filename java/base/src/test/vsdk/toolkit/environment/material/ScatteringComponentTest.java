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
}
