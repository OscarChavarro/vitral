package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The configuration of the discontinuity meshing: defaults and resolved limits.
*/
class DiscontinuityMeshingConfigurationTest {
    @Test
    void theDefaultsAreTheDocumentedOnes() {
        // Act
        final DiscontinuityMeshingConfiguration configuration = new DiscontinuityMeshingConfiguration();

        // Assert
        expectEq(0, configuration.getNumberOfThreads());
        expectDoubleEq(1.0e-5, configuration.getLinkErrorThreshold());
        expectDoubleEq(1.0e-6, configuration.getMinimumElementArea());
        expectTrue(configuration.getDiscontinuities()
            == DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES);
        expectEq(1, configuration.getSourceLevels());
        expectTrue(configuration.getLocalPass() == DiscontinuityMeshingConfiguration.LocalPass.DELAUNAY_LOCAL_PASS);
        expectTrue(configuration.getShading() == DiscontinuityMeshingConfiguration.Shading.SHADING_D);
        expectEq(0, configuration.getSegmentsOutput().length());
        expectEq(0, configuration.getElementsOutput().length());
        expectDoubleEq(0.0, configuration.getMemoryLimit());
        expectGe(configuration.resolveNumberOfThreads(), 1);
        // Half of the physical memory
        expectEq(500, configuration.resolveMemoryLimitBytes(1000));
    }

    @Test
    void theGivenLimitsAreUsed() {
        // Act: no source level under the first one
        final DiscontinuityMeshingConfiguration configuration = new DiscontinuityMeshingConfiguration(
            3, 0.1, 0.2, DiscontinuityMeshingConfiguration.DiscontinuityMode.CONTACT_DISCONTINUITIES, 0,
            DiscontinuityMeshingConfiguration.LocalPass.NO_LOCAL_PASS, DiscontinuityMeshingConfiguration.Shading.SHADING_B,
            "segments.txt", "elements.txt", 0.5);

        // Assert
        expectEq(3, configuration.resolveNumberOfThreads());
        expectEq(1, configuration.getSourceLevels());
        expectEq(12, configuration.getSegmentsOutput().length());
        expectEq(12, configuration.getElementsOutput().length());
        expectEq(536870912, configuration.resolveMemoryLimitBytes(1000));
    }
}
