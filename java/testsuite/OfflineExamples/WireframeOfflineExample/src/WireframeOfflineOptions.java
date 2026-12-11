import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.FileOption;

/**
The options of the program: the image file it writes
*/
final class WireframeOfflineOptions extends CommandLineOptionGroup
{
    private static final String DEFAULT_OUTPUT_FILE = "output.png";

    private final FileOption output;

    WireframeOfflineOptions()
    {
        super("wireframeOffline", "Output options");
        output = new FileOption("output", "PNG image file to write.", DEFAULT_OUTPUT_FILE);
        output.setShortName('o');
        addOption(output);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser parser)
    {
        parser.setDescription("Draws the wireframe of etc/geometry/cow.obj and the visible lines of an arrow, "
            + "as seen by a fixed camera, and writes the 1024x768 image as PNG.");
        parser.addGroup(this);
    }

    String getOutputFile()
    {
        return output.getValue();
    }
}
