#include <cstdio>
#include <stdlib.h>
#include <unistd.h>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/material/MicroFacetedMaterial.h"

TEST(MicroFacetedMaterialTest, ParsesNumericFieldsBeforeTemporaryStringsExpire) {
    // 1. Arrange
    char filename[] = "/tmp/vitral-microfacet-XXXXXX";
    const int fd = mkstemp(filename);
    ASSERT_GE(fd, 0);
    FILE* out = fdopen(fd, "w");
    ASSERT_NE(nullptr, out);
    fprintf(out, "material_name,roughness,alpha,kd,ks,f0_r,f0_g,f0_b,eta_r,eta_g,eta_b,kappa_r,kappa_g,kappa_b,fresnel_model,ndf_model,geometry_model\n");
    fprintf(out, "Copper, 0.25 ,0.0625,0.125,0.875,0.926255,0.719206,0.503129,0.27,0.68,1.32,3.61,2.62,2.29,1,1,1\n");
    fprintf(out, "Aluminium,0.4,0.16,0.2,0.7,0.9,0.8,0.7,1.35,0.97,0.62,7.47,6.4,5.3,0,0,0\n");
    fclose(out);
    MicroFacetedMaterial material(filename, "Copper");
    MicroFacetedMaterial aluminium(filename, "Aluminium");

    // Action
    unlink(filename);

    // Assert
    EXPECT_DOUBLE_EQ(0.25, material.getRoughness());
    EXPECT_DOUBLE_EQ(0.0625, material.getAlpha());
    EXPECT_DOUBLE_EQ(0.125, material.getKd());
    EXPECT_DOUBLE_EQ(0.875, material.getKs());
    EXPECT_DOUBLE_EQ(0.926255, material.getFresnelF0().r());
    EXPECT_DOUBLE_EQ(0.719206, material.getFresnelF0().g());
    EXPECT_DOUBLE_EQ(0.503129, material.getFresnelF0().b());
    EXPECT_DOUBLE_EQ(0.27, material.getEta().r());
    EXPECT_DOUBLE_EQ(2.62, material.getKappa().g());
    EXPECT_EQ(1, material.getFresnelModel());
    EXPECT_EQ(1, material.getNdfModel());
    EXPECT_EQ(1, material.getGeometryModel());
    EXPECT_DOUBLE_EQ(0.4, aluminium.getRoughness());
    EXPECT_DOUBLE_EQ(0.16, aluminium.getAlpha());
    EXPECT_DOUBLE_EQ(1.35, aluminium.getEta().r());
    EXPECT_DOUBLE_EQ(7.47, aluminium.getKappa().r());
    EXPECT_EQ(0, aluminium.getFresnelModel());
}

TEST(MicroFacetedMaterialTest, CopyKeepsTheMicrofacetParameters) {
    // 1. Arrange
    char filename[] = "/tmp/vitral-microfacet-XXXXXX";
    const int fd = mkstemp(filename);
    ASSERT_GE(fd, 0);
    FILE* out = fdopen(fd, "w");
    ASSERT_NE(nullptr, out);
    fprintf(out, "material_name,roughness,alpha,kd,ks,f0_g,eta_b,kappa_r,fresnel_model,ndf_model,geometry_model\n");
    fprintf(out, "Gold,0.25,0.5,0.125,0.875,0.7,1.3,3.6,1,1,1\n");
    fclose(out);
    const MicroFacetedMaterial material(filename, "Gold");
    unlink(filename);

    // Action
    Material *copied = material.copy();
    const MicroFacetedMaterial *copy = dynamic_cast<const MicroFacetedMaterial *>(copied);
    ASSERT_NE(nullptr, copy);

    // Assert
    EXPECT_STREQ("Gold", copy->getName().c_str());
    EXPECT_DOUBLE_EQ(0.25, copy->getRoughness());
    EXPECT_DOUBLE_EQ(0.5, copy->getAlpha());
    EXPECT_DOUBLE_EQ(0.125, copy->getKd());
    EXPECT_DOUBLE_EQ(0.875, copy->getKs());
    EXPECT_DOUBLE_EQ(0.7, copy->getFresnelF0().g());
    EXPECT_DOUBLE_EQ(1.3, copy->getEta().b());
    EXPECT_DOUBLE_EQ(3.6, copy->getKappa().r());
    EXPECT_EQ(1, copy->getFresnelModel());
    EXPECT_EQ(1, copy->getNdfModel());
    EXPECT_EQ(1, copy->getGeometryModel());
    delete copied;
}

// The last line has no new line character either
TEST(MicroFacetedMaterialTest, AlphaIsTheSquareOfTheRoughnessWhenItIsMissing) {
    // 1. Arrange
    char filename[] = "/tmp/vitral-microfacet-XXXXXX";
    const int fd = mkstemp(filename);
    ASSERT_GE(fd, 0);
    FILE* out = fdopen(fd, "w");
    ASSERT_NE(nullptr, out);
    fprintf(out, "material_name,roughness\nGold,0.75\nSilver,0.5");
    fclose(out);

    // Action
    const MicroFacetedMaterial material(filename, "Silver");
    unlink(filename);

    // Assert
    EXPECT_DOUBLE_EQ(0.5, material.getRoughness());
    EXPECT_DOUBLE_EQ(0.25, material.getAlpha());
}

namespace {

/// A file of materials of this process, removed at the end of its block
class MaterialsFile {
  private:
    char name[40];

  public:
    explicit MaterialsFile(const char *text) : name("/tmp/vitral-microfacet-XXXXXX")
    {
        const int fd = mkstemp(name);
        FILE *out = fd < 0 ? nullptr : fdopen(fd, "w");
        if ( out != nullptr ) {
            fputs(text, out);
            fclose(out);
        }
    }

    ~MaterialsFile() { unlink(name); }

    const char *getName() const { return name; }
};

void expectDefaults(const MicroFacetedMaterial &material)
{
    const MicroFacetedMaterial defaults;
    EXPECT_STREQ(defaults.getName().c_str(), material.getName().c_str());
    EXPECT_EQ(defaults.getRoughness(), material.getRoughness());
    EXPECT_EQ(defaults.getAlpha(), material.getAlpha());
    EXPECT_EQ(defaults.getKd(), material.getKd());
    EXPECT_EQ(defaults.getKs(), material.getKs());
    EXPECT_EQ(defaults.getDiffuse().g(), material.getDiffuse().g());
    EXPECT_EQ(defaults.getEta().b(), material.getEta().b());
    EXPECT_EQ(defaults.getNdfModel(), material.getNdfModel());
}

}

TEST(MicroFacetedMaterialTest, given_aFileWithoutALastNewLine_when_readingItsLastMaterial_then_itIsFound)
{
    // 1. Arrange
    const MaterialsFile file("material_name,roughness\nGold,0.5\nSilver,0.25");

    // Action
    const MicroFacetedMaterial material(file.getName(), "Silver");

    // Assert
    EXPECT_EQ(0.25, material.getRoughness());
}

TEST(MicroFacetedMaterialTest, given_fieldsThatAreMissingOrEmpty_when_readingAMaterial_then_theDefaultsAreUsed)
{
    // 1. Arrange
    const MicroFacetedMaterial defaults;
    // Blank lines, carriage returns, rows without all the columns and names in another case
    const MaterialsFile file("roughness, MATERIAL_NAME ,kd,ndf_model,eta_r\r\n\r\n0.9\r\n0.5, Gold ,,,\r\n");

    // Action
    const MicroFacetedMaterial material(file.getName(), " gOLD ");

    // Assert
    EXPECT_STREQ("Gold", material.getName().c_str());
    EXPECT_EQ(0.5, material.getRoughness());
    EXPECT_EQ(0.25, material.getAlpha());
    EXPECT_EQ(defaults.getKd(), material.getKd());
    EXPECT_EQ(defaults.getKs(), material.getKs());
    EXPECT_EQ(defaults.getEta().r(), material.getEta().r());
    EXPECT_EQ(defaults.getDiffuse().r(), material.getDiffuse().r());
    EXPECT_EQ(+MicroFacetedMaterial::NDF_MODEL_BECKMANN, material.getNdfModel());
}

TEST(MicroFacetedMaterialTest, given_valuesOutOfRange_when_readingAMaterial_then_theyAreClamped)
{
    // 1. Arrange
    const MaterialsFile file("material_name,roughness,alpha,kd,ks\nGold,1.5,-2,-0.1,7\n");

    // Action
    const MicroFacetedMaterial material(file.getName(), "Gold");

    // Assert
    EXPECT_EQ(1.0, material.getRoughness());
    EXPECT_EQ(0.0, material.getAlpha());
    EXPECT_EQ(0.0, material.getKd());
    EXPECT_EQ(1.0, material.getKs());
}

TEST(MicroFacetedMaterialTest, given_noFileOrNoName_when_creatingAMaterial_then_itIsTheDefaultOne)
{
    // Action / Assert
    expectDefaults(MicroFacetedMaterial("", "Gold"));
    expectDefaults(MicroFacetedMaterial("materials.csv", ""));
}
