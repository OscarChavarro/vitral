#include <cstring>
#include <string>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/media/shapeDescriptor/FourierShapeDescriptor.h"
#include "vsdk/toolkit/media/shapeDescriptor/GeometryMetadata.h"
#include "vsdk/toolkit/media/shapeDescriptor/PrimitiveCountShapeDescriptor.h"
#include "vsdk/toolkit/media/shapeDescriptor/ShapeDescriptor.h"

/**
Reference: [BUST2005] Bustos et al., "Feature-Based Similarity Search in 3D
Databases", for the Minkowski distance.
*/

static const java::String COUNTS("counts");
static const java::String OTHERS("others");
static const java::String EMPTY("empty");
static const java::String FOURIER("fourier");
static const java::String FILENAME("cow.obj");

/// The metadata deletes its descriptors
static void addCounts(GeometryMetadata &metadata, const java::String &label, long first, long second)
{
    PrimitiveCountShapeDescriptor *descriptor = new PrimitiveCountShapeDescriptor(&label);
    descriptor->setFeature(0, first);
    descriptor->setFeature(1, second);
    metadata.addDescriptor(new PrimitiveCountShapeDescriptor(&EMPTY));
    metadata.addDescriptor(descriptor);
}

/// Features (1, 10) and (4, 6): differences 3 and 4
TEST(GeometryMetadataTest, given_comparableDescriptors_when_doMinskowskiDistance_then_factorIsTheNorm) {
    struct Case {
        double factor;
        double expected;
    };
    const Case cases[] = {
        {1, 7.0},
        {2, 5.0},
        {3, 4.497941445275415}};
    for ( const Case &testCase : cases ) {
        const double factor = testCase.factor;
        const double expected = testCase.expected;
        // 1. Arrange
        GeometryMetadata first;
    addCounts(first, COUNTS, 1, 10);
        GeometryMetadata second;
    addCounts(second, COUNTS, 4, 6);

        // Action
        const double distance = first.doMinskowskiDistance(&second, factor, &COUNTS);
        const double inverse = second.doMinskowskiDistance(&first, factor, &COUNTS);
        const double own = first.doMinskowskiDistance(&first, factor, &COUNTS);

        // Assert
        EXPECT_NEAR(distance, expected, 1.0e-12);
        EXPECT_EQ(inverse, distance);
        EXPECT_EQ(own, 0);
    }
}

TEST(GeometryMetadataTest, given_descriptorsThatAreNotComparable_when_doMinskowskiDistance_then_itIsInfinite) {
    // 1. Arrange
    GeometryMetadata counts;
    addCounts(counts, COUNTS, 1, 2);
    GeometryMetadata others;
    addCounts(others, OTHERS, 1, 2);
    GeometryMetadata fourier;
    fourier.addDescriptor(new FourierShapeDescriptor(&COUNTS));

    // Action / Assert
    EXPECT_EQ(counts.doMinskowskiDistance(&others, 2, &COUNTS), +java::Double::MAX_VALUE);
    EXPECT_EQ(counts.doMinskowskiDistance(&others, 2, &OTHERS), +java::Double::MAX_VALUE);
    // Same label, but another number of features
    EXPECT_EQ(counts.doMinskowskiDistance(&fourier, 2, &COUNTS), +java::Double::MAX_VALUE);
}

TEST(GeometryMetadataTest, given_explicitId_when_set_then_laterIdsAreGreater) {
    // 1. Arrange
    GeometryMetadata first;
    GeometryMetadata second;
    const long reserved = second.getId() + 50;

    // Action
    second.setId(reserved);
    GeometryMetadata third;
    second.setId(first.getId());
    GeometryMetadata fourth;

    // Assert
    EXPECT_EQ(second.getId(), first.getId());
    EXPECT_GT(third.getId(), reserved);
    EXPECT_GT(fourth.getId(), third.getId());
}

TEST(GeometryMetadataTest, given_emptyFilename_when_set_then_thereIsNoFilename) {
    // 1. Arrange
    GeometryMetadata metadata;
    const java::String none("");

    // Action
    metadata.setFilename(&FILENAME);
    const std::string filename = take(metadata.getFilename()).c_str();
    metadata.setFilename(&none);
    const java::String *afterEmpty = metadata.getFilename();
    metadata.setFilename(&FILENAME);
    metadata.setFilename(nullptr);

    // Assert
    EXPECT_EQ(filename, "cow.obj");
    EXPECT_EQ(afterEmpty, nullptr);
    EXPECT_EQ(metadata.getFilename(), nullptr);
}

TEST(GeometryMetadataTest, given_descriptors_when_searchedOrReported_then_theyAreFoundByLabel) {
    // 1. Arrange
    GeometryMetadata metadata;
    addCounts(metadata, COUNTS, 1, 2);
    metadata.setFilename(&FILENAME);

    // Action
    const ShapeDescriptor *found = metadata.getDescriptorByName(&COUNTS);
    const ShapeDescriptor *missing = metadata.getDescriptorByName(&FOURIER);

    // Assert
    EXPECT_EQ(found, metadata.getDescriptors().get(1));
    EXPECT_EQ(missing, nullptr);
    const std::string report = text(metadata);
    EXPECT_EQ(report.find("cow.obj"), 0u);
    EXPECT_EQ(metadata.getDescriptorByName(nullptr), nullptr);
    EXPECT_NE(report.find("2 shape descriptors"), std::string::npos);
    EXPECT_NE(report.find("descriptor_1"), std::string::npos);
}

/// The whole vectors count, also after a feature that is zero in both
TEST(GeometryMetadataTest, given_zeroFeatures_when_doMinskowskiDistance_then_laterFeaturesCount) {
    // 1. Arrange
    GeometryMetadata first;
    GeometryMetadata second;
    PrimitiveCountShapeDescriptor *firstCounts = new PrimitiveCountShapeDescriptor(&COUNTS);
    PrimitiveCountShapeDescriptor *secondCounts = new PrimitiveCountShapeDescriptor(&COUNTS);
    firstCounts->setFeature(0, 7);
    firstCounts->setFeature(5, 2);
    firstCounts->setFeature(4, 1);
    secondCounts->setFeature(0, 7);
    secondCounts->setFeature(3, 4);
    first.addDescriptor(firstCounts);
    second.addDescriptor(secondCounts);

    // Action
    const double distance = first.doMinskowskiDistance(&second, 1, &COUNTS);

    // Assert
    EXPECT_NEAR(distance, 7.0, 1.0e-12);
}

TEST(GeometryMetadataTest, given_missingArguments_when_doMinskowskiDistance_then_itIsInfinite) {
    // 1. Arrange
    GeometryMetadata metadata;
    GeometryMetadata withoutFeatures;
    addCounts(metadata, COUNTS, 1, 2);
    withoutFeatures.addDescriptor(new ShapeDescriptor(&COUNTS));
    withoutFeatures.addDescriptor(nullptr);

    // Action / Assert
    EXPECT_EQ(metadata.doMinskowskiDistance(nullptr, 2, &COUNTS), +java::Double::MAX_VALUE);
    EXPECT_EQ(metadata.doMinskowskiDistance(&metadata, 2, nullptr), +java::Double::MAX_VALUE);
    EXPECT_EQ(metadata.doMinskowskiDistance(&withoutFeatures, 2, &COUNTS), +java::Double::MAX_VALUE);
    EXPECT_EQ(withoutFeatures.getDescriptors().size(), 1);
}

TEST(GeometryMetadataTest, given_descriptor_when_labelIsReplaced_then_itIsACopy) {
    // 1. Arrange
    ShapeDescriptor descriptor(&COUNTS);
    ShapeDescriptor unnamed(nullptr);
    java::String label("renamed");

    // Action
    descriptor.setLabel(&label);
    label = java::String("other");
    const std::string renamed = take(descriptor.getLabel()).c_str();
    descriptor.setLabel(nullptr);

    // Assert
    EXPECT_EQ(renamed, "renamed");
    EXPECT_EQ(descriptor.getLabel(), nullptr);
    EXPECT_EQ(unnamed.getLabel(), nullptr);
    EXPECT_EQ(descriptor.getFeatureVector(), nullptr);
    EXPECT_EQ(descriptor.getFeatureVectorSize(), 0);
}
