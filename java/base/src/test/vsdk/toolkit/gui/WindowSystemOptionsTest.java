package vsdk.toolkit.gui;

import java.util.ArrayList;
import java.util.Arrays;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static org.assertj.core.api.Assertions.assertThat;

/**
The group of the window system options (doc/commandLineOptions.md §5)
*/
class WindowSystemOptionsTest
{
    private static CommandLineParseResult parse(WindowSystemOptions window, String... arguments)
    {
        CommandLineParser parser = new CommandLineParser("example", "");
        parser.addGroup(window);
        return parser.parse(Arrays.asList(arguments));
    }

    @Test
    void defaultsComeFromTheProgram()
    {
        // Arrange
        WindowSystemOptions window = new WindowSystemOptions(800, 600, "Example", false);

        // Act
        CommandLineParseResult result = parse(window);

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectFalse(window.isGeometryGiven());
        expectEq(800, window.getGeometry().resolveWidth(1));
        expectEq(600, window.getGeometry().resolveHeight(1));
        expectFalse(window.getGeometry().isPositionGiven());
        expectEq("Example", window.getWindowTitle());
        expectEq("Window system options", window.getTitle());
        expectFalse(window.isIconic());
        expectFalse(window.isDisplayGiven());
        expectFalse(window.hasFontOption());
    }

    @Test
    void singleDashOptionsAreParsed()
    {
        // Arrange
        WindowSystemOptions window = new WindowSystemOptions(800, 600, "Example", true);

        // Act
        CommandLineParseResult result = parse(window, "-geometry", "400x300+50+60", "-title", "test", "-iconic",
            "-display", ":3", "-fn", "fixed");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectEq(400, window.getGeometry().getWidth());
        expectEq(60, window.getGeometry().getY());
        expectEq("test", window.getWindowTitle());
        expectEq("Window system options", window.getTitle());
        expectTrue(window.isTitleGiven());
        expectTrue(window.isIconic());
        expectEq(":3", window.getDisplayName());
        expectTrue(window.isFontGiven());
        expectEq("fixed", window.getFontName());
    }

    @Test
    void partialGeometryKeepsTheDefaultSize()
    {
        // Arrange
        WindowSystemOptions window = new WindowSystemOptions(800, 600, "Example", false);

        // Act
        parse(window, "-geometry", "x200-0+0");

        // Assert
        expectEq(800, window.getWindowWidth());
        expectEq(200, window.getWindowHeight());
        expectTrue(window.getGeometry().isXNegative());
    }

    @Test
    void noDefaultSize()
    {
        // Arrange: the program sizes its window itself
        WindowSystemOptions window = new WindowSystemOptions(0, 0, "Example", true);

        // Act
        parse(window);

        // Assert
        expectFalse(window.getGeometry().isWidthGiven());
        expectEq(0, window.getWindowWidth());
    }

    @Test
    void fontOnlyWhenOffered()
    {
        // Arrange
        WindowSystemOptions window = new WindowSystemOptions(800, 600, "Example", false);

        // Act
        CommandLineParseResult result = parse(window, "-fn", "fixed");

        // Assert
        expectEq(CommandLineParseResult.ParseStatus.ERROR_FOUND, result.getStatus());
    }

    @Test
    void badGeometryIsAnError()
    {
        // Arrange
        WindowSystemOptions window = new WindowSystemOptions(800, 600, "Example", false);

        // Act
        CommandLineParseResult result = parse(window, "-geometry", "big");

        // Assert
        assertThat(result.getStatus()).isEqualTo(CommandLineParseResult.ParseStatus.ERROR_FOUND);
        expectEq("option '-geometry': 'big' is not a geometry (WIDTHxHEIGHT+X+Y, any part may be missing)",
            result.getDiagnostics().getMessage(0));
    }

    @Test
    void passedToTheToolkitWhenItReadsThem()
    {
        // Arrange: an Xt program
        WindowSystemOptions window = new WindowSystemOptions(800, 600, "Example", true);
        window.setPassedToToolkit(true);
        CommandLineParser parser = new CommandLineParser("example", "");
        parser.setUnknownOptionPolicy(CommandLineParser.UnknownOptionPolicy.KEEP_UNKNOWN_OPTIONS);
        parser.addGroup(window);
        String[] argv = {"example", "-geometry", "400x300", "-iconic", "-bg", "red"};

        // Act
        CommandLineParseResult result = parser.parse(argv.length, argv);
        String[] remaining = result.writeRemainingArguments(argv.length, argv);

        // Assert: validated and recorded, and still there for Xt
        expectEq(CommandLineParseResult.ParseStatus.OK, result.getStatus());
        expectEq(400, window.getGeometry().getWidth());
        expectEq(new ArrayList<String>(Arrays.asList(argv)), new ArrayList<String>(Arrays.asList(remaining)));
    }
}
