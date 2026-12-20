package vsdk.toolkit.common.commandLineOptions;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

/**
The help, the Markdown reference and the configuration texts, against the
golden files that every port of VITRAL writes byte for byte
(doc/commandLineOptions.md)
*/
class CommandLineHelpFormatterTest
{
    private static String readGolden(String name) throws IOException
    {
        return new String(Files.readAllBytes(Paths.get(vitralRepositoryRoot(), "etc", "commandLineOptions", name)),
            StandardCharsets.UTF_8);
    }

    @Test
    void helpTextMatchesTheGolden() throws IOException
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);
        StringBuilder text = new StringBuilder();

        // Act
        CommandLineHelpFormatter.appendHelp(program.parser, text);

        // Assert
        expectEq(readGolden("sampleHelp.txt"), text.toString());
    }

    @Test
    void markdownReferenceMatchesTheGolden() throws IOException
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);
        StringBuilder text = new StringBuilder();

        // Act
        CommandLineHelpFormatter.appendMarkdown(program.parser, text);

        // Assert
        expectEq(readGolden("sampleReference.md"), text.toString());
    }

    @Test
    void configurationMatchesTheGolden() throws IOException
    {
        // Arrange
        SampleProgram program = new SampleProgram(false);
        StringBuilder text = new StringBuilder();

        // Act
        CommandLineParseResult result = program.parse("--method", "path-tracing", "--width", "800", "--gamma",
            "2.2", "-o", "out file.png", "--no-backface-culling", "--with", "shadows,lights", "--camera-position",
            "1", "-2.5", "1e-7", "--overlay", "logo.png", "--overlay=frame 2.png", "--path-tracing-russian-roulette",
            "-display", ":0", "my scene.mgf");
        CommandLineHelpFormatter.appendConfiguration(program.parser, result, text);

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectEq(readGolden("sampleConfiguration.txt"), text.toString());
    }

    @Test
    void configurationReadsBackToTheSameValues()
    {
        // Arrange: the printed configuration (with no quoted values), split at the spaces
        SampleProgram program = new SampleProgram(false);
        StringBuilder text = new StringBuilder();
        CommandLineParseResult result = program.parse("--method", "path-tracing", "--gamma", "0.30000000000000004",
            "--seed", "-3", "--white-point", "0.1", "0.2", "--title-text", "plain", "scene");
        CommandLineHelpFormatter.appendConfiguration(program.parser, result, text);
        ArrayList<String> words = new ArrayList<String>();
        final String printed = text.toString();
        int begin = 0;
        for ( int i = 0; i <= printed.length(); i++ ) {
            final char c = i < printed.length() ? printed.charAt(i) : ' ';
            if ( c == ' ' || c == '\n' || c == '\\' ) {
                if ( i > begin ) {
                    words.add(printed.substring(begin, i));
                }
                begin = i + 1;
            }
        }
        words.remove(0);
        SampleProgram again = new SampleProgram(false);

        // Act
        CommandLineParseResult againResult = again.parser.parse(words);

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, againResult.getStatus());
        expectEq(0.30000000000000004, again.general.gamma.getValue());
        expectEq(-3L, again.general.seed.getValue());
        expectEq(0.2, again.general.whitePoint.getValue().y());
        expectEq(1, again.general.method.getValue());
        expectEq(16, again.pathTracing.samplesPerPixel.getValue());
    }

    /**
    A choice option alone in its group, for the layouts of the choice table
    */
    private static class SingleChoiceOptions extends CommandLineOptionGroup
    {
        private final ChoiceOption mode;

        SingleChoiceOptions(CommandLineChoice[] choices, int defaultValue)
        {
            super("long", "Long options");
            mode = new ChoiceOption("mode", "MODE", "Mode.", choices, defaultValue);
            addOption(mode);
        }
    }

    private static String helpOf(CommandLineOptionGroup group, String program)
    {
        CommandLineParser parser = new CommandLineParser(program, "");
        parser.addGroup(group);
        StringBuilder text = new StringBuilder();
        CommandLineHelpFormatter.appendHelp(parser, text);
        return text.toString();
    }

    @Test
    void choiceDescriptionsAreWrapped()
    {
        // Arrange
        final CommandLineChoice[] choices = {
            new CommandLineChoice("short", 0,
                "A choice with a description that does not fit in the line of the help, so it is wrapped"),
            new CommandLineChoice("a-longer-name", 1, "Fits")
        };

        // Act
        final String help = helpOf(new SingleChoiceOptions(choices, 1), "long");

        // Assert
        final String expected =
            "  --mode MODE\n"
            + "      Mode. Default: a-longer-name.\n"
            + "        short          A choice with a description that does not fit in the\n"
            + "                       line of the help, so it is wrapped\n"
            + "        a-longer-name  Fits\n";
        expectTrue(help.endsWith(expected), help);
    }

    @Test
    void choiceDescriptionsGoUnderVeryLongNames()
    {
        // Arrange
        final CommandLineChoice[] choices = {
            new CommandLineChoice("a-name-so-long-that-its-description-would-not-fit", 0,
                "Described under its name, wrapped at the width of the help like any other text"),
            new CommandLineChoice("short", 1, "")
        };

        // Act
        final String help = helpOf(new SingleChoiceOptions(choices, 1), "long");

        // Assert
        final String expected =
            "  --mode MODE\n"
            + "      Mode. Default: short.\n"
            + "        a-name-so-long-that-its-description-would-not-fit\n"
            + "            Described under its name, wrapped at the width of the help like any\n"
            + "            other text\n"
            + "        short\n";
        expectTrue(help.endsWith(expected), help);
    }

    private static class RequiredHelpOptions extends CommandLineOptionGroup
    {
        private static final CommandLineChoice[] REQUIRED_CHOICES = {
            new CommandLineChoice("one", 0, ""),
            new CommandLineChoice("two", 1, "")
        };

        private final ChoiceOption method;
        private final ColorRgbOption background;

        RequiredHelpOptions()
        {
            super("required", "Required options");
            method = new ChoiceOption("method", "METHOD", "Method.", REQUIRED_CHOICES, 0);
            background = new ColorRgbOption("background", "R G B", "Background.");
            method.setRequired();
            addOption(method);
            addOption(background);
        }
    }

    @Test
    void requiredOptionsAndNoDefault()
    {
        // Act
        final String help = helpOf(new RequiredHelpOptions(), "required");

        // Assert
        final String expected =
            "  --method METHOD\n"
            + "      Method. Required.\n"
            + "        one\n"
            + "        two\n"
            + "  --background R G B\n"
            + "      Background.\n";
        expectTrue(help.endsWith(expected), help);
    }
}
