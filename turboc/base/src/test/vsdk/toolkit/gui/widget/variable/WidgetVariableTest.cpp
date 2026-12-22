#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/String.h"
#include "java/lang/UnsupportedOperationException.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetBooleanVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetColorRgbVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetDoubleVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetIntegerVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetStringVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetVector3DVariable.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

/**
Turbo C++ port of `java/base/src/test/vsdk/toolkit/gui/widget/variable/WidgetVariableTest.java`.
The variables of a dialog, with their types and their ranges of valid values.
Without exceptions, the range of the boolean variable, that Java rejects with
an exception, is not set.
*/

TEST(WidgetVariableTest, given_variablesOfEachType_when_created_then_haveTheirTypesAndDefaultRanges)
{
    // 1. Arrange
    WidgetBooleanVariable flag;
    WidgetIntegerVariable count;
    WidgetDoubleVariable radius;
    WidgetStringVariable label;
    WidgetColorRgbVariable color;
    WidgetVector3DVariable position;
    WidgetVariable* variables[6];
    variables[0] = &flag;
    variables[1] = &count;
    variables[2] = &radius;
    variables[3] = &label;
    variables[4] = &color;
    variables[5] = &position;
    static const char* const types[] = {"Boolean", "Integer", "Double",
                                        "String", "ColorRgb", "Vector3Dd"};
    static const char* const ranges[] = {"false, true", "(-INF, INF)",
        "(-INF, INF)", "", "<[0.0, 1.0], [0.0, 1.0], [0.0, 1.0]>",
        "<(-INF, INF), (-INF, INF), (-INF, INF)>"};
    int i;

    for ( i = 0; i < 6; i++ ) {
        // Action / Assert
        EXPECT_STREQ(variables[i]->getType().c_str(), types[i]);
        EXPECT_STREQ(variables[i]->getValidRange().c_str(), ranges[i]);
        EXPECT_TRUE(variables[i]->getName().isEmpty());
        EXPECT_TRUE(variables[i]->getInitialvalue().isEmpty());
    }
}

TEST(WidgetVariableTest, given_variablesOfEachType_when_settingTheirRanges_then_keepThemButTheBoolean)
{
    // 1. Arrange
    WidgetIntegerVariable count;
    WidgetDoubleVariable radius;
    WidgetStringVariable label;
    WidgetColorRgbVariable color;
    WidgetVector3DVariable position;
    WidgetVariable* variables[5];
    variables[0] = &count;
    variables[1] = &radius;
    variables[2] = &label;
    variables[3] = &color;
    variables[4] = &position;
    int i;

    for ( i = 0; i < 5; i++ ) {
        // Action
        variables[i]->setValidRange("[0, 10]");

        // Assert
        EXPECT_STREQ(variables[i]->getValidRange().c_str(), "[0, 10]");
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    // The range of a boolean is fixed
    WidgetBooleanVariable flag;
    EXPECT_THROW(flag.setValidRange("[0, 1]"), UnsupportedOperationException);
#endif
}

TEST(WidgetVariableTest, given_variable_when_printingIt_then_givesItsTypeNameValueAndRange)
{
    // 1. Arrange
    WidgetDoubleVariable radius;
    radius.setName("sphere.radius");
    radius.setInitialvalue("5.0");
    radius.setValidRange("[0, INF)");

    // Action
    String text = radius.toString();

    // Assert
    EXPECT_STREQ(text.c_str(), "VARIABLE:\n"
        "     TYPE: Double\n"
        "     NAME: sphere.radius\n"
        "     INITIAL_VALUE: 5.0\n"
        "     VALID_RANGE: [0, INF)\n");
}

TEST(WidgetVariableTest, given_booleanVariable_when_settingItsImages_then_keepsOneByState)
{
    // 1. Arrange
    WidgetBooleanVariable flag;
    RGBImageUncompressed on;
    RGBImageUncompressed off;

    // Action
    flag.setImageForTrueState(&on);
    flag.setImageForFalseState(&off);

    // Assert
    EXPECT_TRUE(flag.getImageForTrueState() == &on);
    EXPECT_TRUE(flag.getImageForFalseState() == &off);
}

VITRAL_TEST_MAIN()
