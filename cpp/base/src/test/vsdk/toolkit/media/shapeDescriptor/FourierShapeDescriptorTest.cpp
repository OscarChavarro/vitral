#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/media/shapeDescriptor/FourierShapeDescriptor.h"

/**
Amplitudes of 16 harmonics for each one of 32 spheres, as in [FUNK2003]
Funkhouser et al., "A Search Engine for 3D Models".
*/

const int FEATURES = 32 * 16;

/// The features, whose array was created for the caller
static std::vector<double> featuresOf(const FourierShapeDescriptor &descriptor)
{
    const std::unique_ptr<double[]> features(descriptor.getFeatureVector());
    return std::vector<double>(features.get(), features.get() + descriptor.getFeatureVectorSize());
}

static std::vector<std::string> linesOf(const std::string &text)
{
    std::istringstream input(text);
    std::vector<std::string> lines;
    std::string line;
    while ( std::getline(input, line) ) {
        lines.push_back(line);
    }
    return lines;
}

TEST(FourierShapeDescriptorTest, given_complexHarmonic_when_setFeature_then_itsAmplitudeIsStored) {
    // 1. Arrange
    const java::String label("fourier");
    FourierShapeDescriptor descriptor(&label);

    // Action
    descriptor.setFeature(0, 15, 3, -4);
    descriptor.setFeature(31, 0, 0, 2);

    // Assert
    double expected[FEATURES] = {};
    expected[15] = 5;
    expected[31 * 16] = 2;
    EXPECT_EQ(featuresOf(descriptor), std::vector<double>(expected, expected + FEATURES));
}

TEST(FourierShapeDescriptorTest, given_harmonicOutOfRange_when_setFeature_then_itIsIgnored) {
    // 1. Arrange
    const java::String label("fourier");
    FourierShapeDescriptor descriptor(&label);

    // Action
    descriptor.setFeature(-1, 0, 1, 1);
    descriptor.setFeature(32, 0, 1, 1);
    descriptor.setFeature(0, -1, 1, 1);
    descriptor.setFeature(0, 16, 1, 1);

    // Assert
    EXPECT_EQ(featuresOf(descriptor), std::vector<double>(FEATURES, 0.0));
}

TEST(FourierShapeDescriptorTest, given_featureVector_when_set_then_itIsCopied) {
    // 1. Arrange
    const java::String label("fourier");
    FourierShapeDescriptor descriptor(&label);
    double features[FEATURES] = {};
    features[7] = 7.5;

    // Action
    descriptor.setFeatureVector(features);
    features[7] = 0;
    descriptor.setFeatureVector(nullptr);

    // Assert
    EXPECT_EQ(descriptor.getFeatureVectorSize(), FEATURES);
    EXPECT_EQ(featuresOf(descriptor)[7], 7.5);
}

TEST(FourierShapeDescriptorTest, given_descriptor_when_convertedToText_then_thereIsOneLinePerAmplitude) {
    // 1. Arrange
    const java::String label("fourier");
    FourierShapeDescriptor descriptor(&label);
    descriptor.setFeature(0, 1, 2.5, 0);

    // Action
    const std::vector<std::string> lines = linesOf(text(descriptor));

    // Assert
    ASSERT_EQ(lines.size(), 1u + FEATURES);
    EXPECT_NE(lines[0].find("32 spheres"), std::string::npos);
    EXPECT_NE(lines[0].find("16 harmonics"), std::string::npos);
    EXPECT_EQ(lines[2], "  - 2.50");
}
