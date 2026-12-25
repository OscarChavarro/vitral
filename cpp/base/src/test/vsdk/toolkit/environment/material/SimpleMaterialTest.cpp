#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/environment/material/SimpleMaterialTest.java`.
*/
namespace {

const ColorRgb NEW_COLOR(0.91, 0.92, 0.93);

/// Every attribute has a different value, so that none can be taken for another
SimpleMaterial createMaterial()
{
    return SimpleMaterial(
        "glass",
        ColorRgb(0.01, 0.02, 0.03),
        ColorRgb(0.11, 0.12, 0.13),
        ColorRgb(0.21, 0.22, 0.23),
        ColorRgb(0.31, 0.32, 0.33),
        ColorRgb(0.41, 0.42, 0.43),
        true,
        0.5,
        0.6,
        1.7,
        0.8,
        90.0);
}

std::string text(double value)
{
    return std::to_string(value);
}

std::string text(const ColorRgb &color)
{
    return text(color.r()) + " " + text(color.g()) + " " + text(color.b());
}

/// The attributes as texts, in the order of the constructor
std::vector<std::string> attributesOf(const SimpleMaterial &material)
{
    return {
        material.getName().c_str(),
        text(material.getAmbient()),
        text(material.getDiffuse()),
        text(material.getSpecular()),
        text(material.getEmission()),
        text(material.getTransmittance()),
        material.isDoubleSided() ? "true" : "false",
        text(material.getReflectionCoefficient()),
        text(material.getRefractionCoefficient()),
        text(material.getIndexOfRefraction()),
        text(material.getOpacity()),
        text(material.getPhongExponent())};
}

}

TEST(SimpleMaterialTest, given_aMaterial_when_changingAnAttribute_then_onlyThatOneIsDifferentInTheNewMaterial)
{
    // 1. Arrange
    const SimpleMaterial material = createMaterial();
    const std::vector<std::string> original = attributesOf(material);
    const std::string color = text(NEW_COLOR);
    const std::string values[] = {
        "wood", color, color, color, color, color, "false",
        text(0.15), text(0.16), text(1.33), text(0.18), text(7.0)};

    // Action
    const SimpleMaterial changed[] = {
        material.withName("wood"),
        material.withAmbient(NEW_COLOR),
        material.withDiffuse(NEW_COLOR),
        material.withSpecular(NEW_COLOR),
        material.withEmission(NEW_COLOR),
        material.withTransmittance(NEW_COLOR),
        material.withDoubleSided(false),
        material.withReflectionCoefficient(0.15),
        material.withRefractionCoefficient(0.16),
        material.withIndexOfRefraction(1.33),
        material.withOpacity(0.18),
        material.withPhongExponent(7.0)};

    // Assert
    EXPECT_EQ(attributesOf(material), original);
    for ( int position = 0; position < 12; position++ ) {
        std::vector<std::string> expected = original;
        expected[position] = values[position];
        EXPECT_EQ(attributesOf(changed[position]), expected) << "attribute " << position;
    }
}

TEST(SimpleMaterialTest, given_aMaterial_when_copyingIt_then_anEqualMaterialIsObtained)
{
    // 1. Arrange
    const SimpleMaterial material = createMaterial();

    // Action
    Material *copy = material.copy();

    // Assert
    const SimpleMaterial *simpleCopy = dynamic_cast<const SimpleMaterial *>(copy);
    ASSERT_NE(simpleCopy, nullptr);
    EXPECT_NE(simpleCopy, &material);
    EXPECT_EQ(attributesOf(*simpleCopy), attributesOf(material));
    delete copy;
}

TEST(SimpleMaterialTest, given_theShortConstructor_when_creatingAMaterial_then_itNeitherEmitsNorRefracts)
{
    // 1. Arrange
    const std::string black = text(ColorRgb(0, 0, 0));
    const std::string color = text(NEW_COLOR);

    // Action
    const SimpleMaterial material(
        "plain", NEW_COLOR, NEW_COLOR, NEW_COLOR, false, 0.1, 0.2, 0.3, 4.0);

    // Assert
    const std::vector<std::string> expected = {
        "plain", color, color, color, black, black, "false",
        text(0.1), text(0.2), text(1.0), text(0.3), text(4.0)};
    EXPECT_EQ(attributesOf(material), expected);
}

TEST(SimpleMaterialTest, given_aMaterial_when_readingItsColorsByReference_then_theyAreThoseOfTheCopies)
{
    // 1. Arrange
    const SimpleMaterial material = createMaterial();

    // Action / Assert
    EXPECT_EQ(text(material.getAmbientReference()), text(material.getAmbient()));
    EXPECT_EQ(text(material.getDiffuseReference()), text(material.getDiffuse()));
    EXPECT_EQ(text(material.getSpecularReference()), text(material.getSpecular()));
    EXPECT_EQ(text(material.getEmissionReference()), text(material.getEmission()));
    EXPECT_EQ(text(material.getTransmittanceReference()), text(material.getTransmittance()));
}

TEST(SimpleMaterialTest, given_aMaterial_when_transformingTheSpace_then_itDoesNotChange)
{
    // 1. Arrange
    SimpleMaterial material = createMaterial();
    Vector3Dd vector(1, 2, 3);
    const std::vector<std::string> original = attributesOf(material);

    // Action / Assert
    EXPECT_EQ(material.translate(&vector), &material);
    EXPECT_EQ(material.rotate(&vector), &material);
    EXPECT_EQ(material.scale(&vector), &material);
    EXPECT_EQ(attributesOf(material), original);
}

TEST(SimpleMaterialTest, given_materials_when_describingThem_then_theNameAndTheSidesAreTold)
{
    // 1. Arrange
    const SimpleMaterial material = createMaterial();

    // Action
    const std::string doubleSided = material.toString().c_str();
    const std::string singleSided = material.withDoubleSided(false).toString().c_str();

    // Assert
    EXPECT_EQ(doubleSided.find("SimpleMaterial [glass]:"), 0u);
    EXPECT_NE(doubleSided.find("Phong exponent: 90"), std::string::npos);
    EXPECT_NE(doubleSided.find("Double sided"), std::string::npos);
    EXPECT_NE(singleSided.find("Single sided"), std::string::npos);
    EXPECT_EQ(singleSided.find("Double sided"), std::string::npos);
}
