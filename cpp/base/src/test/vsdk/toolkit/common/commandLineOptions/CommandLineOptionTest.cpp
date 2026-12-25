#include <string>

#include <gtest/gtest.h>

#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceListOption.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/ColorRgbOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FileListOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/common/commandLineOptions/LongOption.h"
#include "vsdk/toolkit/common/commandLineOptions/Vector2DdOption.h"
#include "vsdk/toolkit/common/commandLineOptions/Vector3DdOption.h"
#include "vsdk/toolkit/common/logging/FatalErrorsAsExceptions.h"

// Each kind of option by itself: the limits of its values, what it reports
// and what it declares. The parser that joins them has its own tests.

namespace {

const CommandLineChoice MODES[] = {{"fast", 3, "Fast."}, {"good", 5, "Good."}};

/// @return the message of the error, or "" if the values were taken
std::string
parse(CommandLineOption &option, const java::String *values, int count) {
    CommandLineDiagnostics diagnostics;
    const bool valid = option.parse(values, count, diagnostics);
    EXPECT_EQ(valid, !diagnostics.hasErrors());
    return valid ? "" : diagnostics.getMessage(0).c_str();
}

std::string
parse(CommandLineOption &option, const char *value) {
    const java::String values[] = {value};
    return parse(option, values, 1);
}

std::string
detailsOf(const CommandLineOption &option) {
    java::StringBuilder out;
    option.appendHelpDetails(out, "  ", false);
    return out.toString().c_str();
}

std::string
currentValueOf(const CommandLineOption &option) {
    java::StringBuilder out;
    option.appendCurrentValue(out);
    return out.toString().c_str();
}

class OneOptionGroup : public CommandLineOptionGroup {
  public:
    explicit OneOptionGroup(CommandLineOption &option) : CommandLineOptionGroup("one", "One option") {
        addOption(option);
    }
};

/// @return the problem of the declaration of the options, "" if there is none
std::string
declare(CommandLineOption &first, CommandLineOption *second) {
    const FatalErrorsAsExceptions exceptions;
    CommandLineParser parser("program", "[options]");
    OneOptionGroup firstGroup(first);
    try {
        parser.addGroup(firstGroup);
        if ( second != nullptr ) {
            OneOptionGroup secondGroup(*second);
            parser.addGroup(secondGroup);
        }
    }
    catch ( const VSDKFatalException &e ) {
        return e.getMessage().c_str();
    }
    return "";
}

bool
endsWith(const std::string &text, const std::string &ending) {
    return text.size() >= ending.size() && text.compare(text.size() - ending.size(), ending.size(), ending) == 0;
}

}

TEST(CommandLineOptionTest, LongOptionLimits) {
    // Arrange
    LongOption free("count", "N", "Count.", 7L);
    LongOption atLeast("count", "N", "Count.", 7L);
    LongOption within("count", "N", "Count.", 7L);
    atLeast.setMinimum(5L);
    within.setRange(5L, 9L);

    // Act / Assert
    EXPECT_EQ("", parse(free, "-3000000000"));
    EXPECT_EQ(-3000000000L, free.getValue());
    EXPECT_EQ(7L, free.getDefaultValue());
    EXPECT_EQ("", detailsOf(free));
    EXPECT_EQ("option '--count': 'x' is not an integer", parse(free, "x"));
    EXPECT_EQ("option '--count': 4 is less than 5", parse(atLeast, "4"));
    EXPECT_EQ("", parse(atLeast, "3000000000"));
    EXPECT_EQ("  Minimum: 5.\n", detailsOf(atLeast));
    EXPECT_EQ("option '--count': 10 is outside [5, 9]", parse(within, "10"));
    EXPECT_EQ(7L, within.getValue());
    EXPECT_EQ("", parse(within, "9"));
    EXPECT_EQ(9L, within.getValue());
    EXPECT_EQ("  Range: 5 to 9.\n", detailsOf(within));
}

TEST(CommandLineOptionTest, IntegerOptionLimits) {
    // Arrange
    IntegerOption atLeast("size", "N", "Size.", 7);
    IntegerOption within("size", "N", "Size.", 7);
    atLeast.setMinimum(5);
    within.setRange(5, 9);

    // Act / Assert
    EXPECT_EQ(7, atLeast.getDefaultValue());
    EXPECT_EQ("option '--size': 4 is less than 5", parse(atLeast, "4"));
    EXPECT_EQ("", parse(atLeast, "100000"));
    EXPECT_EQ("  Minimum: 5.\n", detailsOf(atLeast));
    EXPECT_EQ("option '--size': 4 is outside [5, 9]", parse(within, "4"));
    EXPECT_EQ("", parse(within, "5"));
    EXPECT_EQ(5, within.getValue());
}

TEST(CommandLineOptionTest, DoubleOptionLimits) {
    // Arrange
    DoubleOption atLeast("scale", "X", "Scale.", 1.0);
    atLeast.setMinimum(0.5);

    // Act / Assert
    EXPECT_EQ(1.0, atLeast.getDefaultValue());
    EXPECT_EQ("option '--scale': 'much' is not a number", parse(atLeast, "much"));
    EXPECT_EQ("option '--scale': '1e' is not a number", parse(atLeast, "1e"));
    EXPECT_EQ("option '--scale': '' is not a number", parse(atLeast, ""));
    EXPECT_EQ("", parse(atLeast, "250"));
    EXPECT_EQ(250.0, atLeast.getValue());
    EXPECT_EQ("  Minimum: 0.5.\n", detailsOf(atLeast));
}

TEST(CommandLineOptionTest, VectorOptionLimits) {
    // Arrange
    Vector2DdOption plane("vector", "X Y", "Vector.", Vector2Dd(0.25, 0.5));
    Vector3DdOption space("vector", "X Y Z", "Vector.", Vector3Dd(0.25, 0.5, 0.75));
    ColorRgbOption color("vector", "R G B", "Vector.", ColorRgb(0.25, 0.5, 0.75));
    plane.setRange(0.0, 1.0);
    space.setRange(0.0, 1.0);
    color.setRange(0.0, 1.0);
    const java::String good[] = {"1", "0.5", "0"};
    const java::String bad[] = {"1", "1.5", "0"};
    const java::String text[] = {"1", "one", "0"};

    // Act / Assert
    EXPECT_EQ("option '--vector': 1.5 is outside [0.0, 1.0]", parse(plane, bad, 2));
    EXPECT_EQ("option '--vector': 1.5 is outside [0.0, 1.0]", parse(space, bad, 3));
    EXPECT_EQ("option '--vector': 1.5 is outside [0.0, 1.0]", parse(color, bad, 3));
    EXPECT_EQ("option '--vector': 'one' is not a number", parse(plane, text, 2));
    EXPECT_EQ("option '--vector': 'one' is not a number", parse(space, text, 3));
    EXPECT_EQ("option '--vector': needs 3 values (X Y Z)", parse(space, good, 2));
    EXPECT_EQ(0.5, plane.getValue().y());
    EXPECT_EQ(0.5, space.getValue().y());
    EXPECT_EQ("", parse(plane, good, 2));
    EXPECT_EQ("", parse(space, good, 3));
    EXPECT_EQ("", parse(color, good, 3));
    EXPECT_EQ(1.0, plane.getValue().x());
    EXPECT_EQ(0.0, space.getValue().z());
    EXPECT_EQ(1.0, color.getValue().getR());
    EXPECT_EQ(0.0, color.getValue().getB());
    EXPECT_EQ(0.25, plane.getDefaultValue().x());
    EXPECT_EQ(0.75, space.getDefaultValue().z());
    EXPECT_EQ(0.75, color.getDefaultValue().getB());
    EXPECT_EQ("  Range of each value: 0.0 to 1.0.\n", detailsOf(plane));
    EXPECT_EQ("  Range of each value: 0.0 to 1.0.\n", detailsOf(space));
    EXPECT_EQ("  Range of each value: 0.0 to 1.0.\n", detailsOf(color));
}

TEST(CommandLineOptionTest, ChoiceOptions) {
    // Arrange
    ChoiceOption mode("mode", "MODE", "Mode.", MODES, 2, 5);
    ChoiceListOption modes("modes", "MODE,...", "Modes.", MODES, 2);

    // Act / Assert
    EXPECT_EQ(5, mode.getDefaultValue());
    EXPECT_EQ(2, mode.getChoiceCount());
    EXPECT_EQ(3, mode.getChoice(0).getValue());
    EXPECT_EQ(nullptr, mode.getChoiceName(4));
    EXPECT_EQ("option '--modes': 'slow' is not one of fast, good", parse(modes, "fast,slow"));
    EXPECT_EQ(0, modes.getValueListSize());
    EXPECT_EQ("", parse(modes, "good,fast"));
    EXPECT_EQ("good,fast", currentValueOf(modes));
}

TEST(CommandLineOptionTest, FileListAndFlagValues) {
    // Arrange
    FileListOption files("file", "Files.");
    FlagOption flag("flag", "Flag.", true, true);
    IntegerOption number("number", "N", "Number.", 4);

    // Act
    parse(files, "a.png");
    parse(files, "b.png");
    flag.negate();
    number.negate();

    // Assert
    EXPECT_EQ("a.png b.png", currentValueOf(files));
    EXPECT_FALSE(flag.getValue());
    EXPECT_TRUE(flag.getDefaultValue());
    EXPECT_EQ(4, number.getValue());
}

TEST(CommandLineOptionTest, DefaultValuesHaveToBeInTheirRange) {
    // Arrange
    LongOption longOption("x", "N", "X.", 1L);
    IntegerOption integerOption("x", "N", "X.", 1);
    DoubleOption doubleOption("x", "N", "X.", 1.0);
    Vector2DdOption plane("x", "X Y", "X.", Vector2Dd(3.0, 1.0));
    Vector3DdOption space("x", "X Y Z", "X.", Vector3Dd(3.0, 3.0, 1.0));
    ColorRgbOption color("x", "R G B", "X.", ColorRgb(3.0, 3.0, 1.0));
    ChoiceOption choice("x", "MODE", "X.", MODES, 2, 4);
    longOption.setRange(2L, 9L);
    integerOption.setMinimum(2);
    doubleOption.setRange(2.0, 9.0);
    plane.setRange(2.0, 9.0);
    space.setRange(2.0, 9.0);
    color.setRange(2.0, 9.0);

    // Act / Assert
    EXPECT_STREQ("default value outside its range", longOption.checkDeclaration().c_str());
    EXPECT_STREQ("default value outside its range", integerOption.checkDeclaration().c_str());
    EXPECT_STREQ("default value outside its range", doubleOption.checkDeclaration().c_str());
    EXPECT_STREQ("default value outside its range", plane.checkDeclaration().c_str());
    EXPECT_STREQ("default value outside its range", space.checkDeclaration().c_str());
    EXPECT_STREQ("default value outside its range", color.checkDeclaration().c_str());
    EXPECT_STREQ("default value is not one of the choices", choice.checkDeclaration().c_str());
    EXPECT_TRUE(endsWith(declare(longOption, nullptr), "option '--x': default value outside its range"));
}

TEST(CommandLineOptionTest, WrongDeclarationsAreFatal) {
    // Arrange
    IntegerOption first("width", "N", "Width.", 1);
    IntegerOption same("width", "N", "Width.", 1);
    IntegerOption other("height", "N", "Height.", 1);
    IntegerOption shortName("wide", "N", "Wide.", 1);
    IntegerOption sameShortName("weight", "N", "Weight.", 1);
    ColorRgbOption optional("color", "R G B", "Color.", ColorRgb(0.0, 0.0, 0.0));
    const CommandLineChoice repeated[] = {{"a", 1, "A."}, {"a", 2, "B."}};
    ChoiceOption twice("mode", "MODE", "Mode.", repeated, 2, 1);
    shortName.setShortName('w');
    sameShortName.setShortName('w');
    optional.setOptionalValues(4, "");

    // Act / Assert
    EXPECT_EQ("", declare(first, &other));
    EXPECT_TRUE(endsWith(declare(first, &same), "option '--width' declared twice"));
    EXPECT_TRUE(endsWith(declare(shortName, &sameShortName), "option '--weight' declared twice"));
    EXPECT_TRUE(endsWith(declare(optional, nullptr), "option '--color' has a wrong number of optional values"));
    EXPECT_TRUE(endsWith(declare(twice, nullptr), "option '--mode': choice 'a' declared twice"));
}
