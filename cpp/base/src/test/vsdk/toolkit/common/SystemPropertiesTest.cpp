#include <gtest/gtest.h>
#include "java/lang/System.h"
#include "vsdk/toolkit/common/SystemProperties.h"

/**
The `-D` options of the `java` launcher: `-Dkey=value`, and `-Dkey` alone. The
keys are only used here, as the properties are global to the process.
*/

static java::String property(const char *key) { return java::System::getProperty(key, "<unset>"); }

TEST(SystemPropertiesTest, given_definitions_when_setFromArguments_then_eachPropertyHasItsValue) {
    // 1. Arrange
    char program[] = "-Dvitral.sp.program=no";
    char withValue[] = "-Dvitral.sp.value=blue";
    char withEquals[] = "-Dvitral.sp.equals=a=b";
    char withoutValue[] = "-Dvitral.sp.flag";
    char empty[] = "-Dvitral.sp.empty=";
    char *arguments[] = {program, withValue, withEquals, withoutValue, empty};

    // Action
    SystemProperties::setFromArguments(5, arguments);

    // Assert: the first argument is the name of the program
    EXPECT_STREQ(property("vitral.sp.program").c_str(), "<unset>");
    EXPECT_STREQ(property("vitral.sp.value").c_str(), "blue");
    EXPECT_STREQ(property("vitral.sp.equals").c_str(), "a=b");
    EXPECT_STREQ(property("vitral.sp.flag").c_str(), "true");
    EXPECT_STREQ(property("vitral.sp.empty").c_str(), "");
}

TEST(SystemPropertiesTest, given_otherArguments_when_setFromArguments_then_theyAreIgnored) {
    // 1. Arrange
    char program[] = "program";
    char other[] = "vitral.sp.other=1";
    char last[] = "-Dvitral.sp.last=2";
    char *arguments[] = {program, other, nullptr, last};

    // Action
    SystemProperties::setFromArguments(4, arguments);

    // Assert
    EXPECT_STREQ(property("vitral.sp.other").c_str(), "<unset>");
    EXPECT_STREQ(property("vitral.sp.last").c_str(), "2");
}
