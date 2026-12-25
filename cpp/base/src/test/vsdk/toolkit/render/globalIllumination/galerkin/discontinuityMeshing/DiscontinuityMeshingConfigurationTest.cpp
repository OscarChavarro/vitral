#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/DiscontinuityMeshingConfiguration.h"

/**
The configuration of the discontinuity meshing: defaults and resolved limits.
*/

TEST(DiscontinuityMeshingConfigurationTest, theDefaultsAreTheDocumentedOnes) {
    // Act
    const DiscontinuityMeshingConfiguration configuration;

    // Assert
    EXPECT_EQ(0, configuration.getNumberOfThreads());
    EXPECT_DOUBLE_EQ(1.0e-5, configuration.getLinkErrorThreshold());
    EXPECT_DOUBLE_EQ(1.0e-6, configuration.getMinimumElementArea());
    EXPECT_TRUE(configuration.getDiscontinuities()
        == DiscontinuityMeshingConfiguration::DiscontinuityMode::EVENT_DISCONTINUITIES);
    EXPECT_EQ(1, configuration.getSourceLevels());
    EXPECT_TRUE(configuration.getLocalPass() == DiscontinuityMeshingConfiguration::LocalPass::DELAUNAY_LOCAL_PASS);
    EXPECT_TRUE(configuration.getShading() == DiscontinuityMeshingConfiguration::Shading::SHADING_D);
    EXPECT_EQ(0, configuration.getSegmentsOutput().length());
    EXPECT_EQ(0, configuration.getElementsOutput().length());
    EXPECT_DOUBLE_EQ(0.0, configuration.getMemoryLimit());
    EXPECT_GE(configuration.resolveNumberOfThreads(), 1);
    // Half of the physical memory
    EXPECT_EQ(500, configuration.resolveMemoryLimitBytes(1000));
}

TEST(DiscontinuityMeshingConfigurationTest, theGivenLimitsAreUsed) {
    // Act: no source level under the first one
    const DiscontinuityMeshingConfiguration configuration(
        3, 0.1, 0.2, DiscontinuityMeshingConfiguration::DiscontinuityMode::CONTACT_DISCONTINUITIES, 0,
        DiscontinuityMeshingConfiguration::LocalPass::NO_LOCAL_PASS, DiscontinuityMeshingConfiguration::Shading::SHADING_B,
        "segments.txt", "elements.txt", 0.5);

    // Assert
    EXPECT_EQ(3, configuration.resolveNumberOfThreads());
    EXPECT_EQ(1, configuration.getSourceLevels());
    EXPECT_EQ(12, configuration.getSegmentsOutput().length());
    EXPECT_EQ(12, configuration.getElementsOutput().length());
    EXPECT_EQ(536870912, configuration.resolveMemoryLimitBytes(1000));
}
