#include <cmath>
#include <string>
#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/environment/acoustics/AcousticMaterial.h"

static java::ArrayList<double> bands(double first, double second) {
    java::ArrayList<double> values;
    values.add(first);
    values.add(second);
    return values;
}

static std::string problemOf(const java::ArrayList<double> &absorptions, const java::ArrayList<double> &scatterings,
    const java::ArrayList<double> &transmissions) {
    try {
        AcousticMaterial("cork", absorptions, scatterings, transmissions);
    }
    catch ( java::IllegalArgumentException &e ) {
        return e.getMessage().c_str();
    }
    return "";
}

TEST(AcousticMaterialTest, given_itsCoefficients_when_made_then_reflectsTheEnergyThatIsLeft) {
    const AcousticMaterial material("cork", bands(0.36, 1), bands(0, 0), bands(0, 0));
    const AcousticMaterial thin("paper", bands(0.1, 0), bands(0.05, 0), bands(0.6, 1));

    EXPECT_NEAR(material.getReflection(0), 0.8, 1e-15);
    EXPECT_EQ(material.getReflection(1), 0);
    EXPECT_NEAR(thin.getReflection(0), 0.7, 1e-15);
    EXPECT_EQ(thin.getReflection(1), 0);
}

TEST(AcousticMaterialTest, given_coefficientsThatAreNotPossible_when_made_then_areRefusedByName) {
    EXPECT_NE(problemOf(bands(0.5, 0.5), bands(0, 0.3), bands(0, 0.5)).find("'cork'"), std::string::npos);
    EXPECT_NE(problemOf(bands(-0.1, 0), bands(0, 0), bands(0, 0)).find("'cork'"), std::string::npos);
    EXPECT_NE(problemOf(bands(std::nan(""), 0), bands(0, 0), bands(0, 0)).find("'cork'"), std::string::npos);
    EXPECT_NE(problemOf(bands(0, 0), java::ArrayList<double>(), bands(0, 0)).find("bands"), std::string::npos);
}
