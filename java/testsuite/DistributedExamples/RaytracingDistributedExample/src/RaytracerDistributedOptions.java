import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.FlagOption;

/**
The options of the client of the distributed raytracer, and its operand, the
scene file
*/
final class RaytracerDistributedOptions extends CommandLineOptionGroup
{
    // Relative to the directory of this program, where it is meant to be run
    private static final String DEFAULT_SCENE_FILE = "../../../../etc/geometry/mitscenes/object.ray";

    private final FlagOption save;
    private String sceneFile;

    RaytracerDistributedOptions()
    {
        super("client", "Client options");
        save = new FlagOption("save", "Write the image to output.bmp.", true, true);
        sceneFile = DEFAULT_SCENE_FILE;
        addOption(save);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser parser)
    {
        parser.setDescription("Renders the MIT scene SCENE.ray (by default etc/geometry/mitscenes/object.ray) "
            + "with the servers of etc/localhost4cpus.txt (RaytracerDistributedServer), each one a part of the "
            + "image.");
        parser.setOperandCount(0, 1);
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    /**
    Takes the scene file from the operand of a parse that succeeded, if any
    */
    void takeOperands(CommandLineParseResult result)
    {
        if ( result.getOperandCount() > 0 ) {
            sceneFile = result.getOperand(0);
        }
    }

    String getSceneFile()
    {
        return sceneFile;
    }

    boolean isSaveRequested()
    {
        return save.getValue();
    }
}
