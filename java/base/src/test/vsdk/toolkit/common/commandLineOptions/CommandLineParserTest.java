package vsdk.toolkit.common.commandLineOptions;

import java.util.ArrayList;
import java.util.Arrays;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.gui.feedback.ConsoleCapture;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static org.assertj.core.api.Assertions.assertThat;

/**
The parsing rules of doc/commandLineOptions.md §1 and the diagnostics of
§4, on the sample program
*/
class CommandLineParserTest
{
    private static boolean hasMessageContaining(CommandLineParseResult result, String text)
    {
        final CommandLineDiagnostics diagnostics = result.getDiagnostics();
        for ( int i = 0; i < diagnostics.size(); i++ ) {
            if ( diagnostics.getMessage(i).contains(text) ) {
                return true;
            }
        }
        return false;
    }

    @Test
    void defaultsWhenNothingIsGiven()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);

        // Act
        CommandLineParseResult result = program.parse("scene.mgf");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectEq(1, result.getOperandCount());
        expectEq("scene.mgf", result.getOperand(0));
        expectEq(640, program.general.width.getValue());
        expectFalse(program.general.width.isGiven());
        expectTrue(program.general.culling.getValue());
        expectFalse(program.general.output.hasValue());
        expectEq(0, program.general.method.getValue());
    }

    @Test
    void valuesBySeparateArgumentsAndAfterEquals()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);

        // Act
        CommandLineParseResult result = program.parse("--width", "800", "--gamma=2.2", "--camera-position", "1",
            "-2.5", "3e2", "--white-point=0.31,0.33", "-o", "out.png", "--seed", "-7", "scene.mgf");

        // Assert: a negative number after an option that takes values is a value
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectEq(800, program.general.width.getValue());
        expectTrue(program.general.width.isGiven());
        expectEq(2.2, program.general.gamma.getValue());
        expectEq(1.0, program.general.cameraPosition.getValue().x());
        expectEq(-2.5, program.general.cameraPosition.getValue().y());
        expectEq(300.0, program.general.cameraPosition.getValue().z());
        expectEq(0.31, program.general.whitePoint.getValue().x());
        expectEq(0.33, program.general.whitePoint.getValue().y());
        expectEq("out.png", program.general.output.getValue());
        expectEq(-7L, program.general.seed.getValue());
        expectEq(1, result.getOperandCount());
    }

    @Test
    void flagsAndNegatedFlags()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);

        // Act
        CommandLineParseResult result = program.parse("--verbose", "--no-backface-culling", "scene.mgf");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectTrue(program.general.verbose.getValue());
        expectFalse(program.general.culling.getValue());
        expectTrue(program.general.culling.isGiven());
    }

    @Test
    void lastOccurrenceWins()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);

        // Act
        program.parse("--no-backface-culling", "--backface-culling", "--width", "10", "--width", "20",
            "scene.mgf");

        // Assert
        expectTrue(program.general.culling.getValue());
        expectEq(20, program.general.width.getValue());
    }

    @Test
    void choicesAreExactAndListed()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);
        SampleProgram other = new SampleProgram(false);

        // Act
        CommandLineParseResult goodResult = program.parse("--method", "gauss-seidel", "scene.mgf");
        CommandLineParseResult badResult = other.parse("--method", "gauss", "scene.mgf");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, goodResult.getStatus());
        expectEq(2, program.general.method.getValue());
        expectEq(CommandLineParseResult.ParseStatus.ERROR_FOUND, badResult.getStatus());
        expectTrue(hasMessageContaining(badResult,
            "option '--method': 'gauss' is not one of ray-casting, path-tracing, gauss-seidel"));
    }

    @Test
    void choiceListTakesCommaSeparatedNames()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);
        SampleProgram twice = new SampleProgram(false);

        // Act
        CommandLineParseResult result = program.parse("--with", "textures,lights", "scene.mgf");
        CommandLineParseResult repeatedResult = twice.parse("--with=lights,lights", "scene.mgf");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        assertThat(program.general.with.getValueListSize()).isEqualTo(2);
        expectEq(2, program.general.with.getValueAt(0));
        expectEq(0, program.general.with.getValueAt(1));
        expectFalse(program.general.with.containsValue(1));
        expectTrue(hasMessageContaining(repeatedResult, "'lights' is given twice"));
    }

    @Test
    void fileListAddsAFileEachTime()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);
        SampleProgram withoutFiles = new SampleProgram(false);
        SampleProgram withoutValue = new SampleProgram(false);

        // Act
        CommandLineParseResult result = program.parse("--overlay", "b.png", "--width", "800", "--overlay=a b.png",
            "--overlay", "b.png", "scene.mgf");
        CommandLineParseResult noneResult = withoutFiles.parse("scene.mgf");
        CommandLineParseResult missingResult = withoutValue.parse("scene.mgf", "--overlay");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectTrue(program.general.overlays.isGiven());
        assertThat(program.general.overlays.getValueListSize()).isEqualTo(3);
        expectEq("b.png", program.general.overlays.getValueAt(0));
        expectEq("a b.png", program.general.overlays.getValueAt(1));
        expectEq("b.png", program.general.overlays.getValueAt(2));
        expectEq(CommandLineParseResult.ParseStatus.OK, noneResult.getStatus());
        expectFalse(withoutFiles.general.overlays.hasValue());
        expectEq(0, withoutFiles.general.overlays.getValueListSize());
        expectTrue(hasMessageContaining(missingResult, "option '--overlay' needs 1 value (FILE)"));
    }

    @Test
    void badValuesAreErrors()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);

        // Act
        CommandLineParseResult result = program.parse("--width", "abc", "--gamma", "20", "--background-color",
            "0.5", "x", "0", "--seed", "1.5", "scene.mgf");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.ERROR_FOUND, result.getStatus());
        expectEq(4, result.getDiagnostics().getErrorCount());
        expectTrue(hasMessageContaining(result, "option '--width': 'abc' is not an integer"));
        expectTrue(hasMessageContaining(result, "option '--gamma': 20 is outside [0.1, 10.0]"));
        expectTrue(hasMessageContaining(result, "option '--background-color': 'x' is not a number"));
        expectTrue(hasMessageContaining(result, "option '--seed': '1.5' is not an integer"));
        expectEq(640, program.general.width.getValue());
    }

    @Test
    void missingValuesAreErrors()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);
        SampleProgram attached = new SampleProgram(false);

        // Act
        CommandLineParseResult result = program.parse("scene.mgf", "--camera-position", "1", "2");
        CommandLineParseResult attachedResult = attached.parse("--camera-position=1,2", "--verbose=yes",
            "scene.mgf");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.ERROR_FOUND, result.getStatus());
        expectTrue(hasMessageContaining(result, "option '--camera-position' needs 3 values (X Y Z)"));
        expectTrue(hasMessageContaining(attachedResult,
            "option '--camera-position' needs 3 values separated by commas (X Y Z)"));
        expectTrue(hasMessageContaining(attachedResult, "option '--verbose' takes no value"));
    }

    @Test
    void unknownOptionSuggestsTheNearestName()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);

        // Act
        CommandLineParseResult result = program.parse("--camera-postion", "1", "2", "3", "--colour", "scene.mgf");

        // Assert: the values of an unknown option become operands, also reported
        expectEq(CommandLineParseResult.ParseStatus.ERROR_FOUND, result.getStatus());
        expectTrue(hasMessageContaining(result,
            "unknown option '--camera-postion'; did you mean '--camera-position'?"));
        expectTrue(hasMessageContaining(result, "unknown option '--colour'"));
        expectFalse(hasMessageContaining(result, "unknown option '--colour';"));
    }

    @Test
    void noAbbreviations()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);

        // Act
        CommandLineParseResult result = program.parse("--wid", "10", "scene.mgf");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.ERROR_FOUND, result.getStatus());
        expectTrue(hasMessageContaining(result, "unknown option '--wid'"));
    }

    @Test
    void operandsCountAndDoubleDash()
    {
        // Arrange
        SampleProgram missing = new SampleProgram(false);
        SampleProgram extra = new SampleProgram(false);
        SampleProgram dashed = new SampleProgram(false);
        SampleProgram negative = new SampleProgram(false);

        // Act
        CommandLineParseResult missingResult = missing.parse();
        CommandLineParseResult extraResult = extra.parse("a.mgf", "b.mgf");
        CommandLineParseResult dashedResult = dashed.parse("--", "--width");
        CommandLineParseResult negativeResult = negative.parse("-5");

        // Assert
        expectTrue(hasMessageContaining(missingResult, "missing operand (usage: sample [options] SCENE)"));
        expectTrue(hasMessageContaining(extraResult, "unexpected operand 'b.mgf'"));
        expectEq(CommandLineParseResult.ParseStatus.OK, dashedResult.getStatus());
        expectEq("--width", dashedResult.getOperand(0));
        expectEq(CommandLineParseResult.ParseStatus.OK, negativeResult.getStatus());
        expectEq("-5", negativeResult.getOperand(0));
    }

    @Test
    void groupRequirementGivesAWarning()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);
        SampleProgram selected = new SampleProgram(false);

        // Act
        CommandLineParseResult result = program.parse("--path-tracing-samples-per-pixel", "4", "scene.mgf");
        CommandLineParseResult selectedResult = selected.parse("--method", "path-tracing",
            "--path-tracing-samples-per-pixel", "4", "scene.mgf");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectEq(1, result.getDiagnostics().getWarningCount());
        expectTrue(hasMessageContaining(result,
            "option '--path-tracing-samples-per-pixel' has no effect: it applies only with --method path-tracing"));
        expectFalse(program.pathTracing.isApplicable());
        expectTrue(selected.pathTracing.isApplicable());
        expectEq(0, selectedResult.getDiagnostics().size());
    }

    @Test
    void helpWinsOverErrors()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);

        // Act
        CommandLineParseResult result = program.parse("--width", "abc", "-h");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.HELP_REQUESTED, result.getStatus());
    }

    @Test
    void printConfigurationRequest()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);

        // Act
        CommandLineParseResult result = program.parse("--print-configuration", "scene.mgf");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.CONFIGURATION_REQUESTED, result.getStatus());
    }

    @Test
    void toolkitNativeOptions()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);

        // Act
        CommandLineParseResult result = program.parse("-display", ":1", "-iconic", "scene.mgf");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectEq(":1", program.window.display.getValue());
        expectTrue(program.window.iconic.getValue());
        expectEq(0, result.getKeptArgumentCount());
    }

    @Test
    void keepPolicyWritesTheToolkitArgumentsBack()
    {
        // Arrange: an Xt program takes no operands and lets Xt read the window options
        SampleWindowOptions window = new SampleWindowOptions(true);
        SampleGeneralOptions general = new SampleGeneralOptions();
        CommandLineParser parser = new CommandLineParser("xprogram", "[options]");
        parser.setUnknownOptionPolicy(CommandLineParser.UnknownOptionPolicy.KEEP_UNKNOWN_OPTIONS);
        parser.addGroup(general);
        parser.addGroup(window);
        String[] argv = {"xprogram", "-xrm", "*background: red", "--width", "12", "-display", ":2", "--verbose"};

        // Act
        CommandLineParseResult result = parser.parse(argv.length, argv);
        String[] remaining = result.writeRemainingArguments(argv.length, argv);

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectEq(12, general.width.getValue());
        expectTrue(general.verbose.getValue());
        expectEq(":2", window.display.getValue());
        expectEq(Arrays.asList("xprogram", "-xrm", "*background: red", "-display", ":2"),
            Arrays.asList(remaining));
    }

    @Test
    void systemPropertiesWhenEnabled()
    {
        // Arrange
        SampleGeneralOptions general = new SampleGeneralOptions();
        CommandLineParser parser = new CommandLineParser("properties", "");
        parser.enableSystemProperties();
        parser.addGroup(general);
        ArrayList<String> arguments = new ArrayList<String>();
        arguments.add("-Dvitral.commandLineTest=on");
        arguments.add("-Dvitral.commandLineFlag");

        // Act
        CommandLineParseResult result = parser.parse(arguments);

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectEq("on", System.getProperty("vitral.commandLineTest"));
        expectEq("true", System.getProperty("vitral.commandLineFlag"));
    }

    @Test
    void reportOutcomeExitCodes()
    {
        // Arrange
        SampleProgram bad = new SampleProgram(false);
        SampleProgram good = new SampleProgram(false);
        int[] badExit = {-1};
        int[] goodExit = {-1};

        // Act
        CommandLineParseResult badResult = bad.parse("--wrong", "scene.mgf");
        CommandLineParseResult goodResult = good.parse("scene.mgf");
        final boolean badStops = CommandLineParser.reportOutcome(bad.parser, badResult, badExit);
        final boolean goodStops = CommandLineParser.reportOutcome(good.parser, goodResult, goodExit);

        // Assert
        expectTrue(badStops);
        expectEq(2, badExit[0]);
        expectFalse(goodStops);
        expectEq(0, goodExit[0]);
    }

    /**
    Options bounded only below
    */
    private static class MinimumOptions extends CommandLineOptionGroup
    {
        private final IntegerOption count;
        private final DoubleOption length;

        MinimumOptions()
        {
            super("minimum", "Minimum options");
            count = new IntegerOption("count", "N", "A count.", 1);
            length = new DoubleOption("length", "LENGTH", "A length.", 0.0);
            count.setMinimum(1);
            length.setMinimum(0.0);
            addOption(count);
            addOption(length);
        }

        int getCount()
        {
            return count.getValue();
        }
    }

    @Test
    void minimumWithoutMaximum()
    {
        // Arrange
        MinimumOptions options = new MinimumOptions();
        CommandLineParser parser = new CommandLineParser("minimum", "");
        parser.addGroup(options);

        // Act
        CommandLineParseResult result = parser.parse(Arrays.asList("--count", "2000000000", "--length=-0.5"));

        // Assert
        expectEq(2000000000, options.getCount());
        expectEq(1, result.getDiagnostics().getErrorCount());
        expectTrue(hasMessageContaining(result, "option '--length': -0.5 is less than 0.0"));
    }

    /**
    A required choice and a color without a default value
    */
    private static class RequiredOptions extends CommandLineOptionGroup
    {
        private static final CommandLineChoice[] MODES = {
            new CommandLineChoice("first", 0, "First"),
            new CommandLineChoice("second", 1, "Second")
        };

        private final ChoiceOption mode;
        private final ColorRgbOption background;

        RequiredOptions()
        {
            super("required", "Required options");
            mode = new ChoiceOption("mode", "MODE", "Mode.", MODES, 0);
            background = new ColorRgbOption("background", "R G B", "Background; none by default.");
            mode.setRequired();
            background.setRange(0.0, 1.0);
            addOption(mode);
            addOption(background);
        }

        boolean hasBackground()
        {
            return background.hasValue();
        }
    }

    @Test
    void requiredOptionAndOptionalColor()
    {
        // Arrange
        RequiredOptions missing = new RequiredOptions();
        CommandLineParser missingParser = new CommandLineParser("required", "");
        missingParser.addGroup(missing);
        RequiredOptions given = new RequiredOptions();
        CommandLineParser givenParser = new CommandLineParser("required", "");
        givenParser.addGroup(given);

        // Act
        CommandLineParseResult missingResult = missingParser.parse(new ArrayList<String>());
        CommandLineParseResult givenResult = givenParser.parse(Arrays.asList("--mode=second",
            "--background=0,0.5,1"));

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.ERROR_FOUND, missingResult.getStatus());
        expectTrue(hasMessageContaining(missingResult, "missing required option '--mode'"));
        expectFalse(missing.hasBackground());
        expectEq(CommandLineParseResult.ParseStatus.OK, givenResult.getStatus());
        expectTrue(given.hasBackground());
    }

    @Test
    void requiredOptionWithBadValueIsNotMissing()
    {
        // Arrange
        RequiredOptions options = new RequiredOptions();
        CommandLineParser parser = new CommandLineParser("required", "");
        parser.addGroup(options);

        // Act
        CommandLineParseResult result = parser.parse(Arrays.asList("--mode", "third"));

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.ERROR_FOUND, result.getStatus());
        expectEq(1, result.getDiagnostics().getErrorCount());
        expectFalse(hasMessageContaining(result, "missing required option"));
    }

    @Test
    void mainArgumentsHaveNoProgramName()
    {
        // Arrange: the Java form of the arguments of main
        SampleProgram program = new SampleProgram(false);
        String[] arguments = {"--width", "33", "scene.mgf"};

        // Act
        CommandLineParseResult result = program.parser.parse(arguments);

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectEq(33, program.general.width.getValue());
        expectEq("scene.mgf", result.getOperand(0));
    }

    /**
    The options of a program written before this framework: a single dash,
    names that are numbers, optional values and lists of files
    */
    private static final class LegacyOptions extends CommandLineOptionGroup
    {
        private final FileOption wad = new FileOption("wad", "Main file.", null);
        private final FileListOption files = new FileListOption("file", "Files to add.");
        private final Vector2DdOption warp =
            new Vector2DdOption("warp", "EPISODE MAP", "Where to start.", new Vector2Dd(1.0, 1.0));
        private final IntegerOption turbo = new IntegerOption("turbo", "PERCENT", "Speed of the player.", 100);
        private final IntegerOption skill = new IntegerOption("skill", "N", "Skill.", 3);
        private final FlagOption quiet = new FlagOption("quiet", "Write nothing.", false, false);
        private final FlagOption doubleSize = new FlagOption("2", "Double size.", false, false);

        private LegacyOptions()
        {
            super("legacy", "Legacy options");
            files.takeFilesUntilNextOption();
            warp.setOptionalValues(1, "1");
            turbo.setOptionalValues(0, "200");
            CommandLineOption[] options = {wad, files, warp, turbo, skill, quiet, doubleSize};
            for ( CommandLineOption option : options ) {
                option.setToolkitNative(false);
                addOption(option);
            }
        }
    }

    /**
    One list of files, the last option that the configuration writes
    */
    private static final class OpenEndedOptions extends CommandLineOptionGroup
    {
        private OpenEndedOptions()
        {
            super("files", "Files");
            FileListOption files = new FileListOption("file", "Files to add.");
            files.setToolkitNative(false);
            files.takeFilesUntilNextOption();
            addOption(files);
        }
    }

    private static CommandLineParseResult parseLegacy(
        CommandLineParser parser,
        LegacyOptions options,
        String... arguments)
    {
        parser.setOperandCount(0, CommandLineParser.getUnlimitedOperands());
        parser.addGroup(options);
        return parser.parse(arguments);
    }

    @Test
    void optionalValuesEndAtTheNextOption()
    {
        // Arrange
        LegacyOptions oneValue = new LegacyOptions();
        LegacyOptions allValues = new LegacyOptions();
        LegacyOptions atTheEnd = new LegacyOptions();
        LegacyOptions missing = new LegacyOptions();

        // Act
        CommandLineParseResult oneResult = parseLegacy(new CommandLineParser("legacy", ""), oneValue,
            "-warp", "5", "-turbo", "-skill", "4");
        CommandLineParseResult allResult = parseLegacy(new CommandLineParser("legacy", ""), allValues,
            "-turbo", "-50", "-warp", "2", "-3", "rest");
        CommandLineParseResult endResult = parseLegacy(new CommandLineParser("legacy", ""), atTheEnd, "-turbo");
        CommandLineParseResult missingResult = parseLegacy(new CommandLineParser("legacy", ""), missing, "-warp");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, oneResult.getStatus());
        expectEq(5.0, oneValue.warp.getValue().x());
        expectEq(1.0, oneValue.warp.getValue().y());
        expectEq(200, oneValue.turbo.getValue());
        expectEq(4, oneValue.skill.getValue());
        expectEq(CommandLineParseResult.ParseStatus.OK, allResult.getStatus());
        expectEq(-50, allValues.turbo.getValue());
        expectEq(-3.0, allValues.warp.getValue().y());
        expectEq(1, allResult.getOperandCount());
        expectEq(CommandLineParseResult.ParseStatus.OK, endResult.getStatus());
        expectEq(200, atTheEnd.turbo.getValue());
        expectTrue(hasMessageContaining(missingResult, "option '-warp' needs at least 1 value (EPISODE MAP)"));
    }

    @Test
    void openEndedFileListTakesFilesUpToTheNextOption()
    {
        // Arrange
        LegacyOptions options = new LegacyOptions();

        // Act
        CommandLineParseResult result = parseLegacy(new CommandLineParser("legacy", ""), options,
            "-file", "a.wad", "b.wad", "-2", "c.wad", "-file", "d.wad", "--", "e.wad");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        assertThat(options.files.getValueListSize()).isEqualTo(3);
        expectEq("b.wad", options.files.getValueAt(1));
        expectEq("d.wad", options.files.getValueAt(2));
        expectTrue(options.doubleSize.getValue());
        expectEq(2, result.getOperandCount());
    }

    @Test
    void firstOccurrenceWins()
    {
        // Arrange
        LegacyOptions options = new LegacyOptions();
        LegacyOptions lastOptions = new LegacyOptions();
        CommandLineParser parser = new CommandLineParser("legacy", "");
        parser.setRepetitionPolicy(CommandLineParser.RepetitionPolicy.FIRST_OCCURRENCE_WINS);
        String[] arguments = {"-skill", "2", "-file", "a.wad", "b.wad", "-quiet", "-skill", "4", "-quiet", "-file",
            "c.wad", "d.wad"};

        // Act
        CommandLineParseResult result = parseLegacy(parser, options, arguments);
        CommandLineParseResult lastResult = parseLegacy(new CommandLineParser("legacy", ""), lastOptions, arguments);

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectEq(2, options.skill.getValue());
        expectEq(2, options.files.getValueListSize());
        expectEq(0, result.getOperandCount());
        expectEq(2, result.getDiagnostics().size());
        expectTrue(hasMessageContaining(result, "option '-skill' is given several times: only the first one counts"));
        expectEq(4, lastOptions.skill.getValue());
        expectEq(4, lastOptions.files.getValueListSize());
        expectEq(0, lastResult.getDiagnostics().size());
    }

    @Test
    void caseInsensitiveNamesOnlyWhenEnabled()
    {
        // Arrange
        LegacyOptions options = new LegacyOptions();
        CommandLineParser parser = new CommandLineParser("legacy", "");
        parser.enableCaseInsensitiveNames();
        String[] arguments = {"-WAD", "Doom.WAD", "-Skill", "5"};

        // Act
        CommandLineParseResult result = parseLegacy(parser, options, arguments);
        CommandLineParseResult exactResult =
            parseLegacy(new CommandLineParser("legacy", ""), new LegacyOptions(), arguments);

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectEq("Doom.WAD", options.wad.getValue());
        expectEq(5, options.skill.getValue());
        expectEq(CommandLineParseResult.ParseStatus.ERROR_FOUND, exactResult.getStatus());
    }

    @Test
    void unknownOptionsCanBeWarnings()
    {
        // Arrange
        LegacyOptions options = new LegacyOptions();
        CommandLineParser parser = new CommandLineParser("legacy", "");
        parser.setUnknownOptionPolicy(CommandLineParser.UnknownOptionPolicy.WARN_ABOUT_UNKNOWN_OPTIONS);

        // Act
        CommandLineParseResult result = parseLegacy(parser, options, "-quite", "-skill", "1", "-3");

        // Assert: a number that is not the name of an option is an operand
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectEq(0, result.getDiagnostics().getErrorCount());
        expectTrue(hasMessageContaining(result, "unknown option '-quite'; did you mean '-quiet'?"));
        expectEq(1, options.skill.getValue());
        expectEq(1, result.getOperandCount());
    }

    @Test
    void legacyOptionsInTheHelpAndTheConfiguration()
    {
        // Arrange
        CommandLineParser parser = new CommandLineParser("legacy", "");
        StringBuilder help = new StringBuilder();
        StringBuilder configuration = new StringBuilder();
        CommandLineParser filesParser = new CommandLineParser("files", "");
        filesParser.setOperandCount(0, 1);
        filesParser.addGroup(new OpenEndedOptions());
        String[] arguments = {"operand", "-file", "a b.wad", "c.wad"};

        // Act
        parseLegacy(parser, new LegacyOptions(), arguments);
        CommandLineHelpFormatter.appendHelp(parser, help);
        CommandLineParseResult result = filesParser.parse(arguments);
        CommandLineHelpFormatter.appendConfiguration(filesParser, result, configuration);

        // Assert
        assertThat(help.toString())
            .contains("  -file FILE...\n")
            .contains("Takes every file up to the next option.\n")
            .contains("  -warp EPISODE [MAP]\n")
            .contains("  -turbo [PERCENT]\n");
        expectEq("files \\\n    -file 'a b.wad' c.wad \\\n    -- \\\n    operand\n", configuration.toString());
    }

    @Test
    void reportOutcomeWritesTheHelpAndTheConfiguration()
    {
        // Arrange
        SampleProgram help = new SampleProgram(false);
        SampleProgram configuration = new SampleProgram(false);
        CommandLineParseResult helpResult = help.parse("--help");
        CommandLineParseResult configurationResult =
            configuration.parse("--print-configuration", "--title-text=it's", "scene.mgf");
        StringBuilder helpText = new StringBuilder();
        CommandLineHelpFormatter.appendHelp(help.parser, helpText);
        int[] helpExit = {-1};
        int[] configurationExit = {-1};
        boolean[] stops = {false, false};

        // Act
        final String helpOutput = ConsoleCapture.outputOf(
            () -> stops[0] = CommandLineParser.reportOutcome(help.parser, helpResult, helpExit));
        final String configurationOutput = ConsoleCapture.outputOf(
            () -> stops[1] = CommandLineParser.reportOutcome(
                configuration.parser, configurationResult, configurationExit));

        // Assert
        expectTrue(stops[0]);
        expectEq(0, helpExit[0]);
        expectEq(helpText.toString(), helpOutput);
        expectTrue(stops[1]);
        expectEq(0, configurationExit[0]);
        expectTrue(configurationOutput.startsWith("sample "));
        expectTrue(configurationOutput.contains("--title-text 'it'\\''s'"));
        expectTrue(configurationOutput.contains("scene.mgf"));
    }

    @Test
    void valuesWhereNoneIsTakenAndUnknownNamesWithValues()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);

        // Act
        CommandLineParseResult result = program.parse("--no-backface-culling=yes", "--widht=5", "scene.mgf");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.ERROR_FOUND, result.getStatus());
        expectTrue(hasMessageContaining(result, "option '--no-backface-culling' takes no value"));
        expectTrue(hasMessageContaining(result, "unknown option '--widht'; did you mean '--width'?"));
    }

    @Test
    void emptyTextIsQuotedInTheConfiguration()
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);
        CommandLineParseResult result = program.parse("--print-configuration", "--title-text=", "scene.mgf");
        StringBuilder text = new StringBuilder();

        // Act
        CommandLineHelpFormatter.appendConfiguration(program.parser, result, text);

        // Assert
        expectTrue(text.toString().contains("--title-text ''"));
        expectEq("general", program.general.getName());
    }
}
