#include <climits>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/material/ShadingType.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/environment/material/ShadingTypeTest.java`.
*/
static const ShadingType ALL_TYPES[] = {
    SHADING_NOLIGHT, SHADING_FLAT, SHADING_GOURAUD, SHADING_PHONG, SHADING_COOK_TERRANCE};

TEST(ShadingTypeTest, given_aType_when_convertingItsCode_then_theSameTypeIsObtained)
{
    for ( const ShadingType type : ALL_TYPES ) {
        // Action / Assert
        EXPECT_EQ(ShadingTypeUtil::fromCode((int)type), type);
    }
}

TEST(ShadingTypeTest, given_anUnknownCode_when_convertingIt_then_gouraudIsObtained)
{
    for ( const int code : {-1, 5, INT_MAX} ) {
        // Action / Assert
        EXPECT_EQ(ShadingTypeUtil::fromCode(code), SHADING_GOURAUD);
    }
}

TEST(ShadingTypeTest, given_theLastType_when_askingForTheNext_then_theFirstOneIsObtained)
{
    // Action
    const ShadingType afterFlat = ShadingTypeUtil::next(SHADING_FLAT);
    const ShadingType afterLast = ShadingTypeUtil::next(SHADING_COOK_TERRANCE);

    // Assert
    EXPECT_EQ(afterFlat, SHADING_GOURAUD);
    EXPECT_EQ(afterLast, SHADING_NOLIGHT);
}

/// The names of the constants of the Java enumeration, that Java gives by itself
TEST(ShadingTypeTest, given_aType_when_askingForItsName_then_itIsTheOneOfTheJavaConstant)
{
    // 1. Arrange
    const char *names[] = {"NOLIGHT", "FLAT", "GOURAUD", "PHONG", "COOK_TERRANCE"};

    for ( int i = 0; i < 5; i++ ) {
        // Action / Assert
        EXPECT_STREQ(ShadingTypeUtil::name(ALL_TYPES[i]), names[i]);
    }
}
