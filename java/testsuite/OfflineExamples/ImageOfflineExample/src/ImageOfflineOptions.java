import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.FileOption;

/**
The options of the program: the image file it writes
*/
final class ImageOfflineOptions extends CommandLineOptionGroup
{
    private static final String DEFAULT_OUTPUT_FILE = "output.png";

    private final FileOption output;

    ImageOfflineOptions()
    {
        super("imageOffline", "Output options");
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
        parser.setDescription("Reads etc/images/render.jpg, paints its upper left quarter red and writes the "
            + "result as a PNG image.");
        parser.addGroup(this);
    }

    String getOutputFile()
    {
        return output.getValue();
    }
}
