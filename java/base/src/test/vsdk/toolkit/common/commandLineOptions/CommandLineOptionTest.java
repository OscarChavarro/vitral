package vsdk.toolkit.common.commandLineOptions;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Each kind of option by itself: the limits of its values, what it reports
and what it declares. The parser that joins them has its own tests.
*/
class CommandLineOptionTest
{
    private static final CommandLineChoice[] MODES = {
        new CommandLineChoice("fast", 3, "Fast."), new CommandLineChoice("good", 5, "Good.")};

    private static final class OneOptionGroup extends CommandLineOptionGroup
    {
        OneOptionGroup(CommandLineOption option)
        {
            super("one", "One option");
            addOption(option);
        }
    }

    /**
    @return the message of the error, or "" if the values were taken
    */
    private static String parse(CommandLineOption option, String[] values, int count)
    {
        final CommandLineDiagnostics diagnostics = new CommandLineDiagnostics();
        final boolean valid = option.parse(values, count, diagnostics);
        expectEq(valid, !diagnostics.hasErrors());
        return valid ? "" : diagnostics.getMessage(0);
    }

    private static String parse(CommandLineOption option, String value)
    {
        return parse(option, new String[] {value}, 1);
    }

    private static String detailsOf(CommandLineOption option)
    {
        final StringBuilder out = new StringBuilder();
        option.appendHelpDetails(out, "  ", false);
        return out.toString();
    }

    private static String currentValueOf(CommandLineOption option)
    {
        final StringBuilder out = new StringBuilder();
        option.appendCurrentValue(out);
        return out.toString();
    }

    /**
    @return the problem of the declaration of the options, "" if there is none
    */
    private static String declare(CommandLineOption first, CommandLineOption second)
    {
        final CommandLineParser parser = new CommandLineParser("program", "[options]");
        try {
            parser.addGroup(new OneOptionGroup(first));
            if ( second != null ) {
                parser.addGroup(new OneOptionGroup(second));
            }
        }
        catch ( VSDKFatalException e ) {
            return e.getMessage();
        }
        return "";
    }

    @Test
    void longOptionLimits()
    {
        // Arrange
        final LongOption free = new LongOption("count", "N", "Count.", 7L);
        final LongOption atLeast = new LongOption("count", "N", "Count.", 7L);
        final LongOption within = new LongOption("count", "N", "Count.", 7L);
        atLeast.setMinimum(5L);
        within.setRange(5L, 9L);

        // Act / Assert
        expectEq("", parse(free, "-3000000000"));
        expectEq(-3000000000L, free.getValue());
        expectEq(7L, free.getDefaultValue());
        expectEq("", detailsOf(free));
        expectEq("option '--count': 'x' is not an integer", parse(free, "x"));
        expectEq("option '--count': 4 is less than 5", parse(atLeast, "4"));
        expectEq("", parse(atLeast, "3000000000"));
        expectEq("  Minimum: 5.\n", detailsOf(atLeast));
        expectEq("option '--count': 10 is outside [5, 9]", parse(within, "10"));
        expectEq(7L, within.getValue());
        expectEq("", parse(within, "9"));
        expectEq(9L, within.getValue());
        expectEq("  Range: 5 to 9.\n", detailsOf(within));
    }

    @Test
    void integerOptionLimits()
    {
        // Arrange
        final IntegerOption atLeast = new IntegerOption("size", "N", "Size.", 7);
        final IntegerOption within = new IntegerOption("size", "N", "Size.", 7);
        atLeast.setMinimum(5);
        within.setRange(5, 9);

        // Act / Assert
        expectEq(7, atLeast.getDefaultValue());
        expectEq("option '--size': 4 is less than 5", parse(atLeast, "4"));
        expectEq("", parse(atLeast, "100000"));
        expectEq("  Minimum: 5.\n", detailsOf(atLeast));
        expectEq("option '--size': 4 is outside [5, 9]", parse(within, "4"));
        expectEq("", parse(within, "5"));
        expectEq(5, within.getValue());
    }

    @Test
    void doubleOptionLimits()
    {
        // Arrange
        final DoubleOption atLeast = new DoubleOption("scale", "X", "Scale.", 1.0);
        atLeast.setMinimum(0.5);

        // Act / Assert
        expectEq(1.0, atLeast.getDefaultValue());
        expectEq("option '--scale': 'much' is not a number", parse(atLeast, "much"));
        expectEq("option '--scale': '1e' is not a number", parse(atLeast, "1e"));
        expectEq("option '--scale': '' is not a number", parse(atLeast, ""));
        expectEq("", parse(atLeast, "250"));
        expectEq(250.0, atLeast.getValue());
        expectEq("  Minimum: 0.5.\n", detailsOf(atLeast));
    }

    @Test
    void vectorOptionLimits()
    {
        // Arrange
        final Vector2DdOption plane = new Vector2DdOption("vector", "X Y", "Vector.", new Vector2Dd(0.25, 0.5));
        final Vector3DdOption space = new Vector3DdOption("vector", "X Y Z", "Vector.", new Vector3Dd(0.25, 0.5, 0.75));
        final ColorRgbOption color = new ColorRgbOption("vector", "R G B", "Vector.", new ColorRgb(0.25, 0.5, 0.75));
        plane.setRange(0.0, 1.0);
        space.setRange(0.0, 1.0);
        color.setRange(0.0, 1.0);
        final String[] good = {"1", "0.5", "0"};
        final String[] bad = {"1", "1.5", "0"};
        final String[] text = {"1", "one", "0"};

        // Act / Assert
        expectEq("option '--vector': 1.5 is outside [0.0, 1.0]", parse(plane, bad, 2));
        expectEq("option '--vector': 1.5 is outside [0.0, 1.0]", parse(space, bad, 3));
        expectEq("option '--vector': 1.5 is outside [0.0, 1.0]", parse(color, bad, 3));
        expectEq("option '--vector': 'one' is not a number", parse(plane, text, 2));
        expectEq("option '--vector': 'one' is not a number", parse(space, text, 3));
        expectEq("option '--vector': needs 3 values (X Y Z)", parse(space, good, 2));
        expectEq(0.5, plane.getValue().y());
        expectEq(0.5, space.getValue().y());
        expectEq("", parse(plane, good, 2));
        expectEq("", parse(space, good, 3));
        expectEq("", parse(color, good, 3));
        expectEq(1.0, plane.getValue().x());
        expectEq(0.0, space.getValue().z());
        expectEq(1.0, color.getValue().getR());
        expectEq(0.0, color.getValue().getB());
        expectEq(0.25, plane.getDefaultValue().x());
        expectEq(0.75, space.getDefaultValue().z());
        expectEq(0.75, color.getDefaultValue().getB());
        expectEq("  Range of each value: 0.0 to 1.0.\n", detailsOf(plane));
        expectEq("  Range of each value: 0.0 to 1.0.\n", detailsOf(space));
        expectEq("  Range of each value: 0.0 to 1.0.\n", detailsOf(color));
    }

    @Test
    void choiceOptions()
    {
        // Arrange
        final ChoiceOption mode = new ChoiceOption("mode", "MODE", "Mode.", MODES, 5);
        final ChoiceListOption modes = new ChoiceListOption("modes", "MODE,...", "Modes.", MODES);

        // Act / Assert
        expectEq(5, mode.getDefaultValue());
        expectEq(2, mode.getChoiceCount());
        expectEq(3, mode.getChoice(0).getValue());
        expectTrue(mode.getChoiceName(4) == null);
        expectEq("option '--modes': 'slow' is not one of fast, good", parse(modes, "fast,slow"));
        expectEq(0, modes.getValueListSize());
        expectEq("", parse(modes, "good,fast"));
        expectEq("good,fast", currentValueOf(modes));
    }

    @Test
    void fileListAndFlagValues()
    {
        // Arrange
        final FileListOption files = new FileListOption("file", "Files.");
        final FlagOption flag = new FlagOption("flag", "Flag.", true, true);
        final IntegerOption number = new IntegerOption("number", "N", "Number.", 4);

        // Act
        parse(files, "a.png");
        parse(files, "b.png");
        flag.negate();
        number.negate();

        // Assert
        expectEq("a.png b.png", currentValueOf(files));
        expectFalse(flag.getValue());
        expectTrue(flag.getDefaultValue());
        expectEq(4, number.getValue());
    }

    @Test
    void defaultValuesHaveToBeInTheirRange()
    {
        // Arrange
        final LongOption longOption = new LongOption("x", "N", "X.", 1L);
        final IntegerOption integerOption = new IntegerOption("x", "N", "X.", 1);
        final DoubleOption doubleOption = new DoubleOption("x", "N", "X.", 1.0);
        final Vector2DdOption plane = new Vector2DdOption("x", "X Y", "X.", new Vector2Dd(3.0, 1.0));
        final Vector3DdOption space = new Vector3DdOption("x", "X Y Z", "X.", new Vector3Dd(3.0, 3.0, 1.0));
        final ColorRgbOption color = new ColorRgbOption("x", "R G B", "X.", new ColorRgb(3.0, 3.0, 1.0));
        final ChoiceOption choice = new ChoiceOption("x", "MODE", "X.", MODES, 4);
        longOption.setRange(2L, 9L);
        integerOption.setMinimum(2);
        doubleOption.setRange(2.0, 9.0);
        plane.setRange(2.0, 9.0);
        space.setRange(2.0, 9.0);
        color.setRange(2.0, 9.0);

        // Act / Assert
        expectEq("default value outside its range", longOption.checkDeclaration());
        expectEq("default value outside its range", integerOption.checkDeclaration());
        expectEq("default value outside its range", doubleOption.checkDeclaration());
        expectEq("default value outside its range", plane.checkDeclaration());
        expectEq("default value outside its range", space.checkDeclaration());
        expectEq("default value outside its range", color.checkDeclaration());
        expectEq("default value is not one of the choices", choice.checkDeclaration());
        expectTrue(declare(longOption, null).endsWith("option '--x': default value outside its range"));
    }

    @Test
    void wrongDeclarationsAreFatal()
    {
        // Arrange
        final IntegerOption first = new IntegerOption("width", "N", "Width.", 1);
        final IntegerOption same = new IntegerOption("width", "N", "Width.", 1);
        final IntegerOption other = new IntegerOption("height", "N", "Height.", 1);
        final IntegerOption shortName = new IntegerOption("wide", "N", "Wide.", 1);
        final IntegerOption sameShortName = new IntegerOption("weight", "N", "Weight.", 1);
        final ColorRgbOption optional = new ColorRgbOption("color", "R G B", "Color.", new ColorRgb(0.0, 0.0, 0.0));
        final CommandLineChoice[] repeated = {
            new CommandLineChoice("a", 1, "A."), new CommandLineChoice("a", 2, "B.")};
        final ChoiceOption twice = new ChoiceOption("mode", "MODE", "Mode.", repeated, 1);
        shortName.setShortName('w');
        sameShortName.setShortName('w');
        optional.setOptionalValues(4, "");

        // Act / Assert
        expectEq("", declare(first, other));
        expectTrue(declare(first, same).endsWith("option '--width' declared twice"));
        expectTrue(declare(shortName, sameShortName).endsWith("option '--weight' declared twice"));
        expectTrue(declare(optional, null).endsWith("option '--color' has a wrong number of optional values"));
        expectTrue(declare(twice, null).endsWith("option '--mode': choice 'a' declared twice"));
    }
}
