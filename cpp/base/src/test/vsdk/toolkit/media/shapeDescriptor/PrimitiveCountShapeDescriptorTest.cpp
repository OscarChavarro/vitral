#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/shapeDescriptor/PrimitiveCountShapeDescriptor.h"

const int FEATURES = 16;

/// A type of primitive: `VSDK::TRIANGLE` in Java
const int TRIANGLE = 4;

/// The features, whose array was created for the caller
static std::vector<double> featuresOf(const PrimitiveCountShapeDescriptor &descriptor)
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

TEST(PrimitiveCountShapeDescriptorTest, given_counts_when_setFeature_then_onlyKnownPrimitiveTypesAreStored) {
    // 1. Arrange
    const java::String label("counts");
    PrimitiveCountShapeDescriptor descriptor(&label);

    // Action
    descriptor.setFeature(TRIANGLE, 1200);
    descriptor.setFeature(-1, 5);
    descriptor.setFeature(FEATURES, 5);

    // Assert
    double expected[FEATURES] = {};
    expected[TRIANGLE] = 1200;
    EXPECT_EQ(featuresOf(descriptor), std::vector<double>(expected, expected + FEATURES));
    EXPECT_EQ(std::string(take(descriptor.getLabel()).c_str()), "counts");
}

TEST(PrimitiveCountShapeDescriptorTest, given_featureVector_when_set_then_itIsCopied) {
    // 1. Arrange
    const java::String label("counts");
    PrimitiveCountShapeDescriptor descriptor(&label);
    double features[FEATURES] = {};
    features[1] = 3;

    // Action
    descriptor.setFeatureVector(features);
    features[1] = 0;
    descriptor.setFeatureVector(nullptr);

    // Assert
    EXPECT_EQ(descriptor.getFeatureVectorSize(), FEATURES);
    EXPECT_EQ(featuresOf(descriptor)[1], 3.0);
}

TEST(PrimitiveCountShapeDescriptorTest, given_descriptor_when_convertedToText_then_thereIsOneLinePerType) {
    // 1. Arrange
    const java::String label("counts");
    PrimitiveCountShapeDescriptor descriptor(&label);
    descriptor.setFeature(0, 12);

    // Action
    const std::vector<std::string> lines = linesOf(text(descriptor));

    // Assert
    ASSERT_EQ(lines.size(), 1u + FEATURES);
    EXPECT_EQ(lines[1], "  - 12.00");
}
