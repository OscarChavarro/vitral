import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.FileOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;

/**
The options of the program: the drawing, the image file and its size
*/
final class Rasterizer2DOptions extends CommandLineOptionGroup
{
    enum Mode {
        LINE,
        POLYGON,
        SMOOTH
    }

    private static final String DEFAULT_OUTPUT_FILE = "output1.png";
    private static final int DEFAULT_OUTPUT_WIDTH = 640;
    private static final int DEFAULT_OUTPUT_HEIGHT = 480;
    private static final CommandLineChoice[] MODES = {
        new CommandLineChoice("line", Mode.LINE.ordinal(), "A star of red lines from the point (320, 240)"),
        new CommandLineChoice("polygon", Mode.POLYGON.ordinal(),
            "A filled polygon with a hole, with a yellow border"),
        new CommandLineChoice("smooth", Mode.SMOOTH.ordinal(),
            "A polygon with a hole filled with interpolated vertex colors, over a test pattern")
    };

    private final ChoiceOption mode;
    private final FileOption output;
    private final IntegerOption width;
    private final IntegerOption height;

    Rasterizer2DOptions()
    {
        super("rasterizer2D", "Rasterizer options");
        mode = new ChoiceOption("mode", "MODE", "Drawing to make.", MODES, Mode.LINE.ordinal());
        output = new FileOption("output", "PNG image file to write.", DEFAULT_OUTPUT_FILE);
        width = new IntegerOption("width", "N", "Width of the image, in pixels.", DEFAULT_OUTPUT_WIDTH);
        height = new IntegerOption("height", "N", "Height of the image, in pixels.", DEFAULT_OUTPUT_HEIGHT);
        output.setShortName('o');
        width.setMinimum(1);
        height.setMinimum(1);
        addOption(mode);
        addOption(output);
        addOption(width);
        addOption(height);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser parser)
    {
        parser.setDescription("Draws lines or polygons with the VITRAL 2D rasterizer and writes the image as PNG.");
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    Mode getMode()
    {
        return Mode.values()[mode.getValue()];
    }

    String getOutputFile()
    {
        return output.getValue();
    }

    int getWidth()
    {
        return width.getValue();
    }

    int getHeight()
    {
        return height.getValue();
    }
}
